#!/usr/bin/env python3
"""
piano.py - La table qui écoute : une note par zone tapée (démo, fenêtre tkinter).

Lit les lignes « TAPE zone3 95%  (…) » que la carte envoie en mode reconnaissance (APP_MODE_NANOEDGE) et :
  - allume la touche de la zone tapée (une case par zone, placées comme les gommettes sur la table) ;
  - joue sa note : do, ré, mi, fa, sol, la, si, do' (zone1 = do…) ;
  - affiche la probabilité, l'historique des tapes et les messages de la carte.
Les lignes « TAPE - … » (classe autre) et « TAPE ? … » (zone pas reconnue) ne jouent rien.

Utilisation (depuis le dossier de votre projet) :
    python tools/piano.py                        # carte réelle, touches en rangée : 1 2 3 4
    python tools/piano.py --grille "4 1, 3 2"    # touches placées comme les gommettes (2 rangées)
    python tools/piano.py --demo                 # sans carte : des tapes au hasard
    python tools/piano.py --console              # sans fenêtre : une ligne par tape dans le terminal
    python tools/piano.py --sons mes_sons        # vos propres sons (défaut : tools/sons)

Vos propres sons : mettez dans tools/sons/ un fichier par zone, nommé zoneN[_nom].ext, par exemple
    zone1.wav   zone2_kick.wav   zone3_snare.mp3   zone4_miaou.ogg
Le « nom » (après zoneN_) s'affiche sur la touche. Une zone sans fichier joue sa note (do, ré…).
WAV : marche tel quel (winsound). MP3/OGG/FLAC et sons qui se superposent : pip install pygame-ce

Fermer d'abord PuTTY ou l'outil de collecte : un seul programme à la fois sur le port.
Son : winsound (Windows) ; sous Linux, aplay ou paplay s'ils sont installés ; sinon, la note est affichée.
Dépendance : pip install pyserial  (tkinter est fourni avec Python sous Windows)
"""
import argparse
import io
import math
import os
import queue
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import time
import wave

try:
    import serial
    import serial.tools.list_ports
except ImportError:          # le mode --demo fonctionne sans pyserial
    serial = None

# Une note par zone, dans l'ordre (zone1 = do…), en Hz. Les classes sont repérées par leur nom.
NOTES = [("do", 523), ("ré", 587), ("mi", 659), ("fa", 698), ("sol", 784), ("la", 880), ("si", 988),
         ("do'", 1047)]

# Force typique d'une tape normale par zone (médiane des enregistrements, en mg)
ZONE_TYPICAL_MG = {"zone1": 1696, "zone2": 1000, "zone3": 1200, "zone4": 1040,
                   "zone5": 1424, "zone6": 1176, "zone7": 928, "zone8": 1344}
VOL_MIN, VOL_MAX = 1.0, 1.0

# Rattrapage : jouer quand même la zone la plus probable si la carte répond « autre » ou « pas reconnue ».
# 1 % = dès qu'une zone a un pourcentage. Monter ces seuils (ex. 25 % et 250 mg) si une tasse ou un coude
# se met à jouer des notes.
RESCUE_MIN_PCT = 1      # pourcentage minimal de la meilleure zone
RESCUE_MIN_MG = 0       # force minimale de la tape (mg) ; 0 = pas de condition


def rescue_tap(tap):
    """« autre » / « pas reconnue » -> tape de la zone la plus probable si elle passe les seuils."""
    if tap["kind"] not in ("autre", "doute"):
        return tap
    zones = {n: p for n, p in tap["probs"].items() if n.startswith("zone")}
    if not zones:
        return tap
    best = max(zones, key=zones.get)
    if zones[best] >= RESCUE_MIN_PCT and (tap.get("force") or 0) >= RESCUE_MIN_MG:
        return dict(tap, kind="zone", zone=best, pct=zones[best], rescued=True)
    return tap


def volume_for(zone, force_mg):
    """Force de la tape -> volume 0.2..1.0 ; tape normale pour cette zone -> environ 0.7."""
    if force_mg is None:
        return 1.0
    ratio = force_mg / ZONE_TYPICAL_MG.get(zone, 1000)    # 1.0 = tape normale sur cette zone
    x = (math.log2(max(ratio, 1e-3)) + 2) / 3             # 1/4 de la normale -> 0 ; 2x -> 1
    return VOL_MIN + (VOL_MAX - VOL_MIN) * min(1.0, max(0.0, x))

DUREE_MS = 220
BAUDS = ["115200", "230400", "460800", "921600"]
HISTORY = 24                 # tapes gardées dans l'historique

LINE = re.compile(r"^TAPE\s+(\S+)\s+(\d+)%")
ALL = re.compile(r"\(([^()]*\d+%[^()]*)\)\s*$")

BG_CELL = "#1e2127"
BG = "#2b2f36"
FG = "#e6e6e6"
MUTED = "#9aa0a6"
ACCENT = "#4fc3f7"
REC = "#ef5350"
WARN = "#ffb74d"
OKC = "#81c784"
IDLE = "#3a3f47"
KEYS = ["#e53935", "#fb8c00", "#fdd835", "#43a047", "#1e88e5", "#8e24aa", "#ec407a", "#26a69a"]   # une couleur par note


# --------------------------------------------------------------------------- #
# Lecture des lignes de la carte                                              #
# --------------------------------------------------------------------------- #
def parse_line(line):
    """« TAPE zone3 95% (…) » -> ("zone3", 95) ; None pour tout le reste (autre, pas reconnue, messages)."""
    m = LINE.match(line.strip())
    if not m or m.group(1) in ("-", "?"):
        return None
    return m.group(1), int(m.group(2))


def parse_tap(line):
    """Toute ligne « TAPE … » -> dict(kind = 'zone' | 'autre' | 'doute', zone, pct, probs) ; sinon None."""
    line = line.strip()
    if not line.startswith("TAPE"):
        return None
    probs = {}
    m = ALL.search(line)
    if m:
        for name, pct in re.findall(r"(\S+)\s+(\d+)%", m.group(1)):
            probs[name] = int(pct)

    fm = re.search(r"\bF=(\d+)", line)
    force = int(fm.group(1)) if fm else None
    
    hit = parse_line(line)
    if hit:
        return {"kind": "zone", "zone": hit[0], "pct": hit[1], "probs": probs, "force": force}
    if line.startswith("TAPE -"):
        return {"kind": "autre", "zone": None, "pct": probs.get("autre"), "probs": probs, "force": force}
    m = re.match(r"^TAPE \? pas reconnue \((\S+) (\d+)%\)", line)
    return {"kind": "doute", "zone": m.group(1) if m else None, "pct": int(m.group(2)) if m else None,
            "probs": probs, "force": force}


def zone_index(zone):
    """« zone3 » -> 2 ; None si le nom ne se termine pas par un numéro de zone connu."""
    m = re.search(r"(\d+)$", zone or "")
    if not m or not 1 <= int(m.group(1)) <= len(NOTES):
        return None
    return int(m.group(1)) - 1


def note_for(zone):
    """« zone3 » -> ("mi", 659) ; None si le nom ne se termine pas par un numéro de zone connu."""
    k = zone_index(zone)
    return None if k is None else NOTES[k]


# --------------------------------------------------------------------------- #
# Son                                                                         #
# --------------------------------------------------------------------------- #
_wav_cache = {}


def _wav_file(freq):
    if freq not in _wav_cache:
        rate, n = 22050, int(22050 * DUREE_MS / 1000)
        buf = io.BytesIO()
        with wave.open(buf, "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(rate)
            fade = rate // 100
            frames = b"".join(
                struct.pack("<h", int(9000 * math.sin(2 * math.pi * freq * i / rate)
                                      * min(1.0, i / fade, (n - i) / fade)))
                for i in range(n))
            w.writeframes(frames)
        path = os.path.join(tempfile.gettempdir(), f"piano_{freq}.wav")
        with open(path, "wb") as f:
            f.write(buf.getvalue())
        _wav_cache[freq] = path
    return _wav_cache[freq]


def play(freq, wait=False):
    """Joue la note sans bloquer l'interface (wait=True : bloque, pour la console)."""
    try:
        import winsound
        if wait:
            winsound.Beep(freq, DUREE_MS)
        else:
            threading.Thread(target=winsound.Beep, args=(freq, DUREE_MS), daemon=True).start()
        return
    except ImportError:
        pass
    player = shutil.which("paplay") or shutil.which("aplay")
    if player:
        try:
            p = subprocess.Popen([player, _wav_file(freq)], stdout=subprocess.DEVNULL,
                                 stderr=subprocess.DEVNULL)
            if wait:
                p.wait()
            return
        except OSError:
            pass
    if wait:
        time.sleep(DUREE_MS / 1000)


# --------------------------------------------------------------------------- #
# Vos propres sons : un fichier par zone (tools/sons/zone1.wav, zone2_kick.mp3…)                      #
# --------------------------------------------------------------------------- #
SOUND_EXT = (".wav", ".mp3", ".ogg", ".flac")
SOUNDS = {}                  # index de zone (0 = zone1) -> (chemin, nom affiché)
_mixer = None                # pygame.mixer si disponible (tous formats, sons superposés)
_sound_cache = {}


def load_sounds(folder):
    """Remplit SOUNDS à partir des fichiers zoneN[_nom].ext du dossier ; renvoie un message d'état."""
    global _mixer
    SOUNDS.clear()
    if not folder or not os.path.isdir(folder):
        return f"Pas de dossier de sons ({folder}) : notes do, ré, mi…"
    for f in sorted(os.listdir(folder)):
        m = re.match(r"^zone(\d+)(?:[ _-](.+?))?(\.[A-Za-z0-9]+)$", f, re.IGNORECASE)
        if not m or m.group(3).lower() not in SOUND_EXT:
            continue
        k = int(m.group(1)) - 1
        if 0 <= k < len(NOTES):
            SOUNDS[k] = (os.path.join(folder, f), m.group(2) or f"zone{k + 1}")
    if not SOUNDS:
        return f"Aucun fichier zoneN.wav/.mp3 dans {folder} : notes do, ré, mi…"
    try:
        import pygame
        pygame.mixer.pre_init(44100, -16, 2, 256)      # petit tampon = peu de latence
        pygame.mixer.init()
        pygame.mixer.set_num_channels(16)
        _mixer = pygame.mixer
    except Exception:  # noqa: BLE001 - pygame absent ou pas de sortie audio
        _mixer = None
        bad = [os.path.basename(pth) for pth, _ in SOUNDS.values() if not pth.lower().endswith(".wav")]
        if bad:
            return ("Sons chargés, mais sans pygame seuls les .wav sont joués "
                    f"(pip install pygame-ce) ; ignorés : {', '.join(bad)}")
    names = ", ".join(f"zone{k + 1}={os.path.basename(p)}" for k, (p, _) in sorted(SOUNDS.items()))
    return f"Sons chargés ({'pygame' if _mixer else 'winsound'}) : {names}"


def label_for(k):
    """Nom affiché pour la zone d'index k : le nom du fichier son, sinon la note."""
    return SOUNDS[k][1] if k in SOUNDS else NOTES[k][0]


def play_zone(k, wait=False, volume=1.0):
    """Joue le son de la zone d'index k (votre fichier s'il existe, sinon sa note)."""
    if k in SOUNDS:
        path = SOUNDS[k][0]
        if _mixer is not None:
            try:
                snd = _sound_cache.get(path) or _sound_cache.setdefault(path, _mixer.Sound(path))
                ch = snd.play()                         # plusieurs sons peuvent se superposer
                if ch is not None:
                    ch.set_volume(volume)               # volume de CETTE note seulement                        # plusieurs sons peuvent se superposer
                if wait:
                    time.sleep(snd.get_length())
                return
            except Exception:  # noqa: BLE001
                pass
        if path.lower().endswith(".wav"):
            try:
                import winsound
                flags = winsound.SND_FILENAME | winsound.SND_NODEFAULT
                winsound.PlaySound(path, flags if wait else flags | winsound.SND_ASYNC)
                return
            except ImportError:
                player = shutil.which("paplay") or shutil.which("aplay")
                if player:
                    p = subprocess.Popen([player, path], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                    if wait:
                        p.wait()
                    return
    play(NOTES[k][1], wait)


# --------------------------------------------------------------------------- #
# Sources de données                                                          #
# --------------------------------------------------------------------------- #
class SerialSource(threading.Thread):
    def __init__(self, port, baud, out_q):
        super().__init__(daemon=True)
        self.port, self.baud, self.q = port, baud, out_q
        self.stop_evt = threading.Event()

    def run(self):
        ser = None
        for attempt in range(10):     # Windows : "Accès refusé" tant qu'un autre programme tient le port
            try:
                ser = serial.Serial(self.port, self.baud, timeout=0.2)
                break
            except serial.SerialException as e:
                busy = any(s in str(e) for s in ("PermissionError", "Acc", "denied", "busy"))
                if not busy or attempt == 9 or self.stop_evt.is_set():
                    msg = f"Ouverture de {self.port} impossible : {e}"
                    if busy:
                        msg += ("\n→ Le port est déjà utilisé par un autre programme : ferme PuTTY, "
                                "l'outil de collecte ou la console série de STM32CubeIDE.")
                    self.q.put(("error", msg))
                    return
                time.sleep(0.2)
        self.q.put(("connected", f"{self.port} @ {self.baud} bauds"))
        try:
            while not self.stop_evt.is_set():
                raw = ser.readline()
                if raw:
                    self.q.put(("line", raw.decode("ascii", errors="ignore")))
        except Exception as e:  # noqa: BLE001
            self.q.put(("error", f"Liaison série perdue : {e}"))
        finally:
            ser.close()

    def stop(self):
        self.stop_evt.set()


class DemoSource(threading.Thread):
    """Simule la carte : des tapes au hasard, parfois « autre » ou une zone pas reconnue."""

    def __init__(self, out_q):
        super().__init__(daemon=True)
        self.q = out_q
        self.stop_evt = threading.Event()

    def run(self):
        self.q.put(("connected", "DÉMO (tapes simulées)"))
        self.q.put(("line", "# Piano : mode DEMO (tapes simulees)\n"))
        names = ["zone1", "zone2", "zone3", "zone4", "autre"]
        while not self.stop_evt.is_set():
            k = random.randint(0, 4)
            p = [random.randint(0, 5) for _ in names]
            p[k] = 0
            p[k] = max(0, 100 - sum(p))
            detail = " ".join(f"{n} {v}%" for n, v in zip(names, p))
            if names[k] == "autre":
                line = f"TAPE - (autre chose)   ({detail})"
            elif p[k] < 60:
                line = f"TAPE ? pas reconnue ({names[k]} {p[k]}%)   ({detail})"
            else:
                line = f"TAPE {names[k]} {p[k]}%   ({detail})"
            self.q.put(("line", line + "\n"))
            for _ in range(random.randint(6, 14)):
                if self.stop_evt.is_set():
                    return
                time.sleep(0.1)

    def stop(self):
        self.stop_evt.set()


# --------------------------------------------------------------------------- #
# Interface                                                                   #
# --------------------------------------------------------------------------- #
def parse_grid(text):
    """« 4 1, 3 2 » -> [[4, 1], [3, 2]] (numéros de zones, rangées séparées par des virgules)."""
    rows = [[int(t) for t in r.split()] for r in text.split(",") if r.strip()]
    if not rows or any(not 1 <= z <= len(NOTES) for r in rows for z in r):
        raise argparse.ArgumentTypeError(f"--grille : des numéros de zones de 1 à {len(NOTES)}, "
                                         "rangées séparées par des virgules, par exemple \"4 1, 3 2\"")
    return rows


def run_gui(demo=False, grid=None, sound_msg=""):
    import tkinter as tk
    from tkinter import messagebox, ttk

    grid = grid or [[1, 2, 3, 4]]

    class App(tk.Tk):
        PAD = 150                 # côté d'une touche (px)

        def __init__(self):
            super().__init__()
            self.title("La table qui écoute · piano NanoEdge AI")
            self.configure(bg=BG)
            self.minsize(900, 560)
            self.q = queue.Queue()
            self.source = None
            self.flash = {}           # zone -> instant où la touche s'éteint
            self.history = []
            self.counts = {"zone": 0, "autre": 0, "doute": 0}
            self._style()
            self._build()
            self.refresh_ports()
            if sound_msg:
                self.add_log(sound_msg, "info")
            self._poll_id = self.after(10, self.poll)
            self.protocol("WM_DELETE_WINDOW", self.on_close)
            if demo:
                self.connect()

        def _style(self):
            s = ttk.Style(self)
            s.theme_use("clam")
            s.configure(".", background=BG, foreground=FG, fieldbackground="#3a3f47")
            s.configure("TLabelframe", background=BG, foreground=MUTED, bordercolor="#444a53")
            s.configure("TLabelframe.Label", background=BG, foreground=MUTED)
            s.configure("TButton", background="#3a3f47", foreground=FG, bordercolor="#444a53", padding=6)
            s.map("TButton", background=[("active", "#4a505a"), ("disabled", "#30343b")],
                  foreground=[("disabled", "#6b7078")])
            s.configure("Accent.TButton", background="#1f6f8b")
            s.map("Accent.TButton", background=[("active", "#2a87a8")])
            s.map("TCombobox", fieldbackground=[("readonly", "#3a3f47")], foreground=[("readonly", FG)],
                  selectbackground=[("readonly", "#3a3f47")], selectforeground=[("readonly", FG)])
            self.option_add("*TCombobox*Listbox.background", "#3a3f47")
            self.option_add("*TCombobox*Listbox.foreground", FG)
            s.configure("Muted.TLabel", foreground=MUTED)

        def _build(self):
            top = ttk.Frame(self, padding=(12, 10))
            top.pack(fill="x")
            ttk.Label(top, text="Port").pack(side="left")
            self.port_cb = ttk.Combobox(top, width=28, state="readonly")
            self.port_cb.pack(side="left", padx=(6, 4))
            ttk.Button(top, text="↻", width=3, command=self.refresh_ports).pack(side="left")
            ttk.Label(top, text="Bauds").pack(side="left", padx=(14, 0))
            self.baud_cb = ttk.Combobox(top, width=8, values=BAUDS, state="readonly")
            self.baud_cb.set(BAUDS[0])
            self.baud_cb.pack(side="left", padx=6)
            self.conn_btn = ttk.Button(top, text="Connecter", style="Accent.TButton",
                                       command=self.toggle_connect)
            self.conn_btn.pack(side="left", padx=10)
            self.conn_lbl = ttk.Label(top, text="● déconnecté", style="Muted.TLabel")
            self.conn_lbl.pack(side="left")

            body = ttk.Frame(self, padding=(12, 0, 12, 8))
            body.pack(fill="both", expand=True)

            # ---- gauche : les touches, placées comme les gommettes
            left = ttk.Frame(body)
            left.pack(side="left", fill="y")
            ncol = max(len(r) for r in grid)
            p, gap = self.PAD, 12
            self.keys = tk.Canvas(left, width=ncol * (p + gap), height=len(grid) * (p + gap), bg=BG,
                                  highlightthickness=0)
            self.keys.pack()
            self.pads = {}
            for r, row in enumerate(grid):
                for c, z in enumerate(row):
                    x, y = c * (p + gap) + 4, r * (p + gap) + 4
                    rect = self.keys.create_rectangle(x, y, x + p, y + p, fill=IDLE, outline="#555b64",
                                                      width=2)
                    name = label_for(z - 1)
                    size = 30 if len(name) <= 4 else max(12, int(30 * 5 / len(name)))
                    t1 = self.keys.create_text(x + p / 2, y + p / 2 - 14, text=name, fill=FG,
                                               font=("Segoe UI", size, "bold"), width=p - 10)
                    t2 = self.keys.create_text(x + p / 2, y + p / 2 + 30, text=f"zone{z}", fill=MUTED,
                                               font=("Segoe UI", 12))
                    self.pads[f"zone{z}"] = (rect, t1, t2, z - 1)
            ttk.Label(left, text="Les touches sont placées comme les gommettes (option --grille).",
                      style="Muted.TLabel").pack(anchor="w", pady=(6, 0))
            self.last_lbl = ttk.Label(left, text="Tapez sur la table…", font=("Segoe UI", 16, "bold"))
            self.last_lbl.pack(anchor="w", pady=(14, 2))
            self.detail_lbl = ttk.Label(left, text="", style="Muted.TLabel", font=("Consolas", 10))
            self.detail_lbl.pack(anchor="w")

            # ---- droite : historique, compteurs, messages
            right = ttk.Frame(body, padding=(16, 0, 0, 0))
            right.pack(side="left", fill="both", expand=True)
            f = ttk.LabelFrame(right, text=" Les dernières tapes ", padding=10)
            f.pack(fill="x")
            ttk.Label(f, text="Carte en mode NANOEDGE (APP_MODE=1), avec votre librairie zone1… / autre.",
                      style="Muted.TLabel").pack(anchor="w")
            self.strip = tk.Canvas(f, width=HISTORY * 18, height=40, bg=BG_CELL, highlightthickness=0)
            self.strip.pack(anchor="w", pady=(8, 2))
            ttk.Label(f, text="couleur = note jouée · gris = autre · orange = pas reconnue",
                      style="Muted.TLabel").pack(anchor="w")
            self.count_lbl = ttk.Label(f, text="", font=("Segoe UI", 12))
            self.count_lbl.pack(anchor="w", pady=(8, 0))
            self.update_counts()

            msgs = ttk.LabelFrame(right, text=" Messages de la carte ", padding=8)
            msgs.pack(fill="both", expand=True, pady=(10, 0))
            self.log = tk.Text(msgs, height=8, bg=BG_CELL, fg=FG, insertbackground=FG, relief="flat",
                               font=("Consolas", 10), wrap="word")
            self.log.pack(fill="both", expand=True)
            for tag, col in (("err", REC), ("info", ACCENT), ("warn", WARN), ("ok", OKC), ("muted", MUTED)):
                self.log.tag_configure(tag, foreground=col)
            self.log.configure(state="disabled")

        # ---- connexion
        def refresh_ports(self):
            ports = []
            if serial is not None:
                for pt in serial.tools.list_ports.comports():
                    ports.append(f"{pt.device} — {pt.description}")
            ports.sort(key=lambda s: ("STLink" not in s and "STM" not in s, s))
            self.port_cb["values"] = ports
            if not self.port_cb.get() and ports:
                self.port_cb.set(ports[0])

        def toggle_connect(self):
            if self.source:
                self.disconnect()
            else:
                self.connect()

        def connect(self):
            if demo:
                self.source = DemoSource(self.q)
            else:
                if serial is None:
                    messagebox.showerror("pyserial manquant", "Installe-le avec :  pip install pyserial")
                    return
                sel = self.port_cb.get()
                if not sel:
                    messagebox.showwarning("Port", "Aucun port série trouvé. Branche la carte puis clique sur ↻.")
                    return
                self.source = SerialSource(sel.split(" — ")[0], int(self.baud_cb.get()), self.q)
            self.source.start()
            self.conn_btn.configure(text="Déconnecter")

        def disconnect(self):
            if self.source:
                self.source.stop()
                if self.source.is_alive() and self.source is not threading.current_thread():
                    self.source.join(timeout=1.5)
                self.source = None
            self.conn_btn.configure(text="Connecter")
            self.conn_lbl.configure(text="● déconnecté", foreground=MUTED)

        # ---- réception
        def poll(self):
            try:
                for _ in range(200):
                    kind, payload = self.q.get_nowait()
                    if kind == "line":
                        line = payload.strip()
                        if not line or set(line) <= set("= "):
                            continue
                        tap = parse_tap(line)
                        if tap:
                            self.on_tap(tap, line)
                        else:
                            self.add_log(line.lstrip("# ").strip(), "err" if "ERREUR" in line else None)
                    elif kind == "connected":
                        self.conn_lbl.configure(text=f"● {payload}", foreground=OKC)
                        self.add_log(f"Connecté : {payload}", "info")
                    elif kind == "error":
                        self.add_log(payload, "err")
                        self.disconnect()
            except queue.Empty:
                pass
            now = time.monotonic()
            for z, (rect, t1, t2, k) in self.pads.items():
                on = self.flash.get(z, 0) > now
                self.keys.itemconfigure(rect, fill=KEYS[k] if on else IDLE,
                                        outline="white" if on else "#555b64")
                self.keys.itemconfigure(t1, fill="#111" if on and k == 2 else FG)
            self._poll_id = self.after(10, self.poll)

        def on_tap(self, tap, line):
            tap = rescue_tap(tap)
            self.counts[tap["kind"]] += 1
            detail = "  ".join(f"{n} {v}%" for n, v in tap["probs"].items())
            if tap["kind"] == "zone":
                note = note_for(tap["zone"])
                if note:
                    k = zone_index(tap["zone"])
                    self.flash[tap["zone"]] = time.monotonic() + 0.45
                    vol = volume_for(tap["zone"], tap["force"])
                    play_zone(k, volume=vol)
                    extra = "  (rattrapée)" if tap.get("rescued") else ""
                    self.last_lbl.configure(text=f"♪ {label_for(k)}   {tap['zone']}  {tap['pct']} %"
                                                 f"   F={tap['force']} mg  vol {vol:.0%}{extra}",
                                            foreground=WARN if extra else OKC)
                    color = KEYS[zone_index(tap["zone"])]
                else:
                    self.last_lbl.configure(text=f"{tap['zone']} {tap['pct']} % (pas de note)", foreground=FG)
                    color = ACCENT
                self.add_log(line + ("   -> rattrapée" if tap.get("rescued") else ""), "ok")
            elif tap["kind"] == "autre":
                self.last_lbl.configure(text="autre chose : pas de note", foreground=MUTED)
                color = "#5f646c"
                self.add_log(line, "muted")
            else:
                z = f"{tap['zone']} {tap['pct']} %" if tap["zone"] else ""
                self.last_lbl.configure(text=f"? pas reconnue  {z}", foreground=WARN)
                color = WARN
                self.add_log(line, "warn")
            self.detail_lbl.configure(text=detail)
            self.history = (self.history + [color])[-HISTORY:]
            self.draw_strip()
            self.update_counts()

        def draw_strip(self):
            c = self.strip
            c.delete("all")
            off = HISTORY - len(self.history)
            for i, col in enumerate(self.history):
                x = (off + i) * 18
                c.create_rectangle(x + 2, 6, x + 16, 34, fill=col, outline="")

        def update_counts(self):
            n = self.counts
            self.count_lbl.configure(text=f"Notes jouées : {n['zone']}   ·   autre : {n['autre']}   ·   "
                                          f"pas reconnues : {n['doute']}")

        def add_log(self, text, tag=None):
            self.log.configure(state="normal")
            self.log.insert("end-1c", text + "\n", tag or ())
            if int(self.log.index("end-1c").split(".")[0]) > 500:
                self.log.delete("1.0", "100.0")
            self.log.see("end")
            self.log.configure(state="disabled")

        def on_close(self):
            self.after_cancel(self._poll_id)
            self.disconnect()
            self.destroy()

    App().mainloop()
    return 0


# --------------------------------------------------------------------------- #
# Console (l'ancien piano, sans fenêtre)                                      #
# --------------------------------------------------------------------------- #
def handle(line):
    hit = parse_line(line)
    if hit:
        zone, pct = hit
        note = note_for(zone)
        if note:
            k = zone_index(zone)
            print(f"{zone:8s} {pct:3d} %   ♪ {label_for(k)}")
            play_zone(k, wait=True)
        else:
            print(f"{zone:8s} {pct:3d} %   (pas de note pour cette classe)")
    elif line.startswith("#") or line.startswith("TAPE"):
        print(line)


def find_port():
    ports = list(serial.tools.list_ports.comports())
    st = [p.device for p in ports if "STLink" in (p.description or "").replace("-", "")]
    return st[0] if st else (ports[0].device if len(ports) == 1 else None)


def run_console(port, demo):
    if demo:
        print("DÉMO : tapes simulées (Ctrl+C pour arrêter)")
        try:
            while True:
                k = random.randint(1, 5)
                handle(f"TAPE zone{k} {random.randint(70, 99)}%" if k < 5 else "TAPE - (autre chose)")
                time.sleep(0.6)
        except KeyboardInterrupt:
            return 0
    if serial is None:
        print("Il manque pyserial : pip install pyserial")
        return 1
    port = port or find_port()
    if not port:
        print("Port introuvable : préciser --port (voir --liste)")
        return 1
    try:
        ser = serial.Serial(port, 115200, timeout=0.5)
    except serial.SerialException as e:
        print(f"Impossible d'ouvrir {port} : {e}\n(PuTTY ou l'outil de collecte l'utilise peut-être)")
        return 1
    print(f"À l'écoute sur {port} : tapez sur la table (Ctrl+C pour arrêter)")
    try:
        while True:
            raw = ser.readline()
            if raw:
                handle(raw.decode("ascii", "replace").rstrip())
    except KeyboardInterrupt:
        return 0
    finally:
        ser.close()


def main(argv=None):
    ap = argparse.ArgumentParser(description="La table qui écoute : une note par zone tapée")
    ap.add_argument("--demo", action="store_true", help="sans carte : des tapes au hasard")
    ap.add_argument("--grille", type=parse_grid, default=None,
                    help="place des touches comme les gommettes, rangées séparées par des virgules : "
                         "\"4 1, 3 2\" (défaut : une rangée 1 2 3 4)")
    ap.add_argument("--console", action="store_true", help="sans fenêtre : une ligne par tape dans le terminal")
    ap.add_argument("--port", help="console : port série (COM5, /dev/ttyACM0…) ; défaut : le ST-LINK")
    ap.add_argument("--liste", action="store_true", help="afficher les ports série et quitter")
    ap.add_argument("--sons", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "sons"),
                    help="dossier de vos sons : zone1.wav, zone2_kick.mp3… (défaut : tools/sons)")
    args = ap.parse_args(argv)
    sound_msg = load_sounds(args.sons)
    print(sound_msg)
    if args.liste:
        if serial is None:
            print("Il manque pyserial : pip install pyserial")
            return 1
        for p in serial.tools.list_ports.comports():
            print(f"{p.device:12s} {p.description}")
        return 0
    if args.console:
        return run_console(args.port, args.demo)
    return run_gui(args.demo, args.grille, sound_msg)


if __name__ == "__main__":
    sys.exit(main())
