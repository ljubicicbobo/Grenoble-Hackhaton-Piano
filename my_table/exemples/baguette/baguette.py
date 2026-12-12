#!/usr/bin/env python3
"""
baguette.py - La baguette magique : les sorts s'affichent sur le PC (tkinter), dans le style de siege.py.

La carte, en mode reconnaissance (APP_MODE_NANOEDGE, avec votre librairie et le decision.c de la baguette),
écrit une ligne par geste :
    GESTE cercle 97%   (cercle 97% zigzag 1% frappe 0% v 1% autre 1%)
    GESTE ? pas reconnu (zigzag 45%)   (...)
    GESTE - (autre mouvement)   (...)
Cet outil :
  - lance le SORT associé au geste reconnu : grand dessin animé, nom du sort, confiance ;
  - montre les probabilités de chaque classe pour le dernier geste (les hésitations de l'IA) ;
  - tient le grimoire : combien de fois chaque sort a été lancé, les ratés, les mouvements ignorés.

Les sorts se changent dans le dictionnaire SORTS ci-dessous (une entrée par NOM DE CLASSE de votre
librairie) : nom affiché, couleur, dessin. Une classe absente du dictionnaire a un sort par défaut.

Utilisation (depuis le dossier de votre projet) :
    python exemples/baguette/baguette.py            # carte réelle (115200 bauds)
    python exemples/baguette/baguette.py --demo     # gestes simulés, sans carte
    python exemples/baguette/baguette.py --port COM5   # se connecte tout de suite à ce port

Dépendance : pip install pyserial  (tkinter est fourni avec Python sous Windows)
"""
import argparse
import math
import queue
import random
import re
import threading
import time
import tkinter as tk
from tkinter import messagebox, ttk

try:
    import serial
    import serial.tools.list_ports
except ImportError:          # le mode --demo fonctionne sans pyserial
    serial = None

BAUDS = ["115200", "230400", "460800", "921600"]

BG_CELL = "#1e2127"
BG = "#2b2f36"
FG = "#e6e6e6"
MUTED = "#9aa0a6"
ACCENT = "#4fc3f7"
REC = "#ef5350"
WARN = "#ffb74d"
OKC = "#81c784"
IDLE = "#3a3f47"

# Classe de la librairie -> (nom du sort, couleur, dessin). Dessins : bouclier, eclair, feu, levitation, etoile.
SORTS = {
    "cercle": ("Bouclier", "#4fc3f7", "bouclier"),
    "zigzag": ("Éclair", "#ffd54f", "eclair"),
    "frappe": ("Boule de feu", "#ff7043", "feu"),
    "v":      ("Lévitation", "#b388ff", "levitation"),
}
DEFAUT = ("Sort mystère", "#81c784", "etoile")
ANIM_S = 2.5                 # durée de l'animation d'un sort

RE_PROBS = re.compile(r"([A-Za-z0-9_\-]+) (\d+)%")


def parse_line(line):
    """('geste', dict) | ('msg', texte) | None.

    dict : {"type": "sort" | "rate" | "autre", "classe": nom ou None, "conf": %, "probs": [(classe, %)]}"""
    line = line.strip()
    if not line:
        return None
    if line.startswith("GESTE "):
        rest = line[6:]
        i = rest.rfind("(")
        probs = [(c, int(p)) for c, p in RE_PROBS.findall(rest[i:])] if i >= 0 else []
        if rest.startswith("-"):
            return ("geste", {"type": "autre", "classe": None, "conf": 0, "probs": probs})
        if rest.startswith("?"):
            m = RE_PROBS.search(rest[: i if i > 0 else len(rest)])
            return ("geste", {"type": "rate", "classe": m.group(1) if m else None,
                              "conf": int(m.group(2)) if m else 0, "probs": probs})
        m = re.match(r"(\S+)\s+(\d+)%", rest)
        if not m:
            return None                                   # ligne tronquée (connexion en milieu de ligne)
        return ("geste", {"type": "sort", "classe": m.group(1), "conf": int(m.group(2)), "probs": probs})
    if set(line) <= set("= "):
        return None
    return ("msg", line.lstrip("# ").strip())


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
    """Simule la carte : un geste toutes les 3 s environ, parfois raté ou ignoré."""

    CLASSES = ["cercle", "zigzag", "frappe", "v", "autre"]

    def __init__(self, out_q):
        super().__init__(daemon=True)
        self.q = out_q
        self.stop_evt = threading.Event()

    def run(self):
        self.q.put(("connected", "DÉMO (gestes simulés)"))
        self.q.put(("line", "# Baguette : mode DEMO (gestes simules)\n"))
        while not self.stop_evt.is_set():
            for _ in range(random.randint(25, 40)):
                if self.stop_evt.is_set():
                    return
                time.sleep(0.1)
            k = random.choices(range(5), weights=[3, 3, 3, 3, 1])[0]
            p = [random.random() * 0.1 for _ in range(5)]
            p[k] += random.choice([6, 6, 6, 0.8])
            s = sum(p)
            pct = [round(100 * v / s) for v in p]
            probs = " ".join(f"{c} {v}%" for c, v in zip(self.CLASSES, pct))
            c, v = self.CLASSES[k], pct[k]
            if c == "autre":
                line = f"GESTE - (autre mouvement)   ({probs})"
            elif v < 60:
                line = f"GESTE ? pas reconnu ({c} {v}%)   ({probs})"
            else:
                line = f"GESTE {c} {v}%   ({probs})"
            self.q.put(("line", line + "\n"))

    def stop(self):
        self.stop_evt.set()


# --------------------------------------------------------------------------- #
# Interface                                                                   #
# --------------------------------------------------------------------------- #
class App(tk.Tk):
    BOX = 360

    def __init__(self, demo=False, port=None):
        super().__init__()
        self.title("Baguette magique · NanoEdge AI")
        self.configure(bg=BG)
        self.minsize(920, 620)
        self.demo = demo
        self.q = queue.Queue()
        self.source = None
        self.spell = None                 # (nom, couleur, dessin) du sort en cours
        self.spell_t = 0.0
        self.counts = {}                  # sort lancé -> nombre
        self.missed = 0
        self.ignored = 0
        self.particles = []
        self._style()
        self._build()
        self.refresh_ports()
        self._poll_id = self.after(30, self.poll)
        self.protocol("WM_DELETE_WINDOW", self.on_close)
        if port:
            self.port_cb.set(next((p for p in self.port_cb["values"] if p.startswith(port)), port))
        if demo or port:
            self.connect()

    # ---- apparence -------------------------------------------------------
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
        self.conn_btn = ttk.Button(top, text="Connecter", style="Accent.TButton", command=self.toggle_connect)
        self.conn_btn.pack(side="left", padx=10)
        self.conn_lbl = ttk.Label(top, text="● déconnecté", style="Muted.TLabel")
        self.conn_lbl.pack(side="left")

        body = ttk.Frame(self, padding=(12, 0, 12, 8))
        body.pack(fill="both", expand=True)

        # ---- gauche : la scène du sort
        left = ttk.Frame(body)
        left.pack(side="left", fill="y")
        b = self.BOX
        self.scene = tk.Canvas(left, width=b, height=b, bg=BG_CELL, highlightthickness=0)
        self.scene.pack()
        self.title_lbl = ttk.Label(left, text="Baguette immobile, puis un geste franc",
                                   font=("Segoe UI", 20, "bold"))
        self.title_lbl.pack(pady=(10, 0))
        self.sub_lbl = ttk.Label(left, text="en attente de la carte", style="Muted.TLabel",
                                 font=("Segoe UI", 12))
        self.sub_lbl.pack()

        # ---- droite : probabilités, grimoire, messages
        right = ttk.Frame(body, padding=(16, 0, 0, 0))
        right.pack(side="left", fill="both", expand=True)
        f = ttk.LabelFrame(right, text=" Le dernier geste : probabilité de chaque classe ", padding=10)
        f.pack(fill="x")
        self.probs = tk.Canvas(f, width=420, height=150, bg=BG_CELL, highlightthickness=0)
        self.probs.pack(anchor="w")
        g = ttk.LabelFrame(right, text=" Le grimoire ", padding=10)
        g.pack(fill="x", pady=(10, 0))
        self.book_lbl = ttk.Label(g, text="Aucun sort lancé.", font=("Segoe UI", 12), justify="left")
        self.book_lbl.pack(anchor="w")
        ttk.Button(g, text="Remettre le grimoire à zéro", command=self.reset_book).pack(anchor="w", pady=(8, 0))
        msgs = ttk.LabelFrame(right, text=" Messages de la carte ", padding=8)
        msgs.pack(fill="both", expand=True, pady=(10, 0))
        self.log = tk.Text(msgs, height=6, bg=BG_CELL, fg=FG, insertbackground=FG, relief="flat",
                           font=("Consolas", 10), wrap="word")
        self.log.pack(fill="both", expand=True)
        for tag, col in (("err", REC), ("info", ACCENT), ("warn", WARN), ("ok", OKC), ("muted", MUTED)):
            self.log.tag_configure(tag, foreground=col)
        self.log.configure(state="disabled")
        self.draw_idle()

    # ---- connexion -------------------------------------------------------
    def refresh_ports(self):
        ports = []
        if serial is not None:
            for p in serial.tools.list_ports.comports():
                ports.append(f"{p.device} — {p.description}")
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
        if self.demo:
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
                self.source.join(timeout=1.5)      # libère le port avant toute reconnexion
            self.source = None
        self.conn_btn.configure(text="Connecter")
        self.conn_lbl.configure(text="● déconnecté", foreground=MUTED)

    # ---- réception -------------------------------------------------------
    def poll(self):
        try:
            for _ in range(200):
                kind, payload = self.q.get_nowait()
                if kind == "line":
                    p = parse_line(payload)
                    if not p:
                        continue
                    if p[0] == "geste":
                        self.on_gesture(p[1])
                    else:
                        self.add_log(p[1], "err" if "ERREUR" in p[1] else None)
                elif kind == "connected":
                    self.conn_lbl.configure(text=f"● {payload}", foreground=OKC)
                    self.add_log(f"Connecté : {payload}", "info")
                    self.sub_lbl.configure(text="connecté : la LED allumée = baguette prête")
                elif kind == "error":
                    self.add_log(payload, "err")
                    self.disconnect()
        except queue.Empty:
            pass
        self.animate()
        self._poll_id = self.after(30, self.poll)

    def on_gesture(self, g):
        self.draw_probs(g["probs"], g["classe"] if g["type"] == "sort" else None)
        if g["type"] == "autre":
            self.ignored += 1
            self.add_log("mouvement ignoré (classe autre)", "muted")
            self.sub_lbl.configure(text="mouvement ignoré (classe « autre »)")
        elif g["type"] == "rate":
            self.missed += 1
            self.spell, self.spell_t = None, 0.0
            self.draw_idle(missed=True)
            self.title_lbl.configure(text="Sort raté…", foreground=WARN)
            hint = f" (ressemble à {g['classe']} {g['conf']} %)" if g["classe"] else ""
            self.sub_lbl.configure(text="l'IA hésite : geste pas reconnu" + hint)
            self.add_log("raté" + hint, "warn")
        else:
            nom, coul, dessin = SORTS.get(g["classe"], (f"{DEFAUT[0]} ({g['classe']})",) + DEFAUT[1:])
            self.spell, self.spell_t = (nom, coul, dessin), time.monotonic()
            self.counts[nom] = self.counts.get(nom, 0) + 1
            self.title_lbl.configure(text=nom.upper() + " !", foreground=coul)
            self.sub_lbl.configure(text=f"geste « {g['classe']} » reconnu à {g['conf']} %")
            self.add_log(f"{nom} ({g['classe']} {g['conf']} %)", "ok")
            self.particles = [(random.uniform(0, 2 * math.pi), random.uniform(60, 170), random.uniform(2, 5))
                              for _ in range(40)]
        self.update_book()

    # ---- dessins ---------------------------------------------------------
    def draw_idle(self, missed=False):
        c, b = self.scene, self.BOX
        c.delete("all")
        col = WARN if missed else IDLE
        c.create_oval(b / 2 - 60, b / 2 - 60, b / 2 + 60, b / 2 + 60, outline=col, width=3, dash=(6, 6))
        c.create_text(b / 2, b / 2, text="?" if missed else "✦", fill=col, font=("Segoe UI", 48, "bold"))
        if not missed:
            self.title_lbl.configure(text="Baguette immobile, puis un geste franc", foreground=FG)

    def animate(self):
        if not self.spell:
            return
        t = time.monotonic() - self.spell_t
        if t > ANIM_S:
            self.spell = None
            self.draw_idle()
            self.title_lbl.configure(text="Prêt pour le sort suivant", foreground=FG)
            return
        nom, col, dessin = self.spell
        c, b = self.scene, self.BOX
        cx = cy = b / 2
        k = min(1.0, t / 0.4)                       # apparition
        fade = 1.0 if t < ANIM_S - 0.6 else (ANIM_S - t) / 0.6
        c.delete("all")
        # particules (étincelles qui s'envolent)
        for ang, speed, r in self.particles:
            d = speed * t
            x, y = cx + d * math.cos(ang), cy + d * math.sin(ang)
            rr = r * fade
            c.create_oval(x - rr, y - rr, x + rr, y + rr, fill=col, outline="")
        s = 110 * k
        w = max(1, int(6 * fade))
        if dessin == "bouclier":
            for i in range(3):
                rr = s * (0.6 + 0.2 * i) + 6 * math.sin(6 * t + i)
                c.create_oval(cx - rr, cy - rr, cx + rr, cy + rr, outline=col, width=w)
        elif dessin == "eclair":
            pts = [(-0.2, -1), (0.35, -1), (0.05, -0.15), (0.45, -0.15), (-0.3, 1), (-0.05, 0.15), (-0.45, 0.15)]
            jitter = 4 * math.sin(40 * t)
            c.create_polygon([v for x, y in pts for v in (cx + s * x + jitter, cy + s * y)], fill=col, outline="white",
                             width=2)
        elif dessin == "feu":
            for i, f in enumerate((1.0, 0.7, 0.4)):
                rr = s * f * (1 + 0.08 * math.sin(12 * t + i))
                c.create_oval(cx - rr, cy - rr, cx + rr, cy + rr, fill=("#bf360c", "#ff7043", "#ffd54f")[i],
                              outline="")
        elif dessin == "levitation":
            dy = -40 * math.sin(min(1.0, t / 1.2) * math.pi / 2)
            for i in range(3):
                y0 = cy + dy + s * (0.5 - 0.45 * i)
                c.create_line(cx - s * 0.6, y0 + s * 0.3, cx, y0 - s * 0.2, cx + s * 0.6, y0 + s * 0.3,
                              fill=col, width=w + 2, capstyle="round", joinstyle="round")
        else:
            pts = []
            for i in range(10):
                rr = s if i % 2 == 0 else s * 0.45
                a = -math.pi / 2 + i * math.pi / 5 + t
                pts += [cx + rr * math.cos(a), cy + rr * math.sin(a)]
            c.create_polygon(pts, fill=col, outline="white", width=2)

    def draw_probs(self, probs, best):
        c = self.probs
        c.delete("all")
        if not probs:
            return
        h = min(28, 150 // len(probs))
        for i, (cl, p) in enumerate(probs):
            y = 4 + i * h
            col = SORTS.get(cl, (None, MUTED))[1] if cl == best else "#5c636e"
            c.create_text(8, y + h / 2, text=cl, anchor="w", fill=FG, font=("Segoe UI", 11))
            c.create_rectangle(90, y + 4, 90 + 280 * p / 100, y + h - 4, fill=col, outline="")
            c.create_text(380, y + h / 2, text=f"{p} %", anchor="w", fill=FG, font=("Segoe UI", 11))

    def update_book(self):
        lignes = [f"{nom} : {n}" for nom, n in sorted(self.counts.items(), key=lambda kv: -kv[1])]
        total = sum(self.counts.values())
        txt = ("   ·   ".join(lignes) if lignes else "Aucun sort lancé.")
        txt += f"\nSorts lancés : {total}   ·   ratés : {self.missed}   ·   mouvements ignorés : {self.ignored}"
        self.book_lbl.configure(text=txt)

    def reset_book(self):
        self.counts, self.missed, self.ignored = {}, 0, 0
        self.update_book()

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


def main(argv=None):
    ap = argparse.ArgumentParser(description="Baguette magique : les sorts reconnus par la carte, sur le PC")
    ap.add_argument("--demo", action="store_true", help="gestes simulés, sans carte")
    ap.add_argument("--port", help="port série à ouvrir tout de suite (COM5, /dev/ttyACM0...)")
    args = ap.parse_args(argv)
    App(demo=args.demo, port=args.port).mainloop()


if __name__ == "__main__":
    main()
