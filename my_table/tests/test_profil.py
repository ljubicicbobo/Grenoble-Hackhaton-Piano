#!/usr/bin/env python3
"""test_profil.py - Les profils de collecte et les lanceurs du gabarit MEMS (et de ses exemples) sont
cohérents avec le firmware (Core/Inc/app_config.h). Si vous changez le signal, ce test dit quoi mettre à jour."""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
FW = os.path.join(ROOT, "NUCLEO_L476RG_IKS01A3_TEMPLATE")
sys.path.insert(0, os.path.join(ROOT, "..", "outils"))
import collecte_coeur as cc  # noqa: E402

fails = 0


def check(cond, msg):
    global fails
    print(("  ok    : " if cond else "  ECHEC : ") + msg)
    fails += 0 if cond else 1


def config(path):
    cfg = open(path, encoding="utf8").read()
    return {m.group(1): int(m.group(2)) for m in re.finditer(r"#define\s+(\w+)\s+(\d+)\b", cfg)}


def profil(nom, cfg_path, prof_path):
    d = config(cfg_path)
    samples, axes, vmax = d["SIGNAL_SAMPLES"], d["SIGNAL_AXES"], d["SIGNAL_VALUE_MAX"]
    p = cc.Profile.load(prof_path)
    check(not p.warnings, f"{nom} : profil sans avertissement")
    check(p.length == samples * axes, f"{nom} : « longueur » = SIGNAL_SAMPLES x SIGNAL_AXES = {samples * axes}")
    check(p.display == "courbes" and len(p.axes) == axes and p.samples == samples,
          f"{nom} : affichage en courbes, {axes} axes de {samples} instants")
    check(p.value_max == vmax, f"{nom} : « valeur_max » = SIGNAL_VALUE_MAX = {vmax}")
    check(p.baud == 115200, f"{nom} : 115200 bauds")


profil("gabarit", os.path.join(FW, "Core", "Inc", "app_config.h"), os.path.join(ROOT, "tools", "profil_collecte.json"))
for ex in ("baguette", "table"):
    profil(ex, os.path.join(ROOT, "exemples", ex, "app_config.h"), os.path.join(ROOT, "exemples", ex, "profil_collecte.json"))

# Les lanceurs démarrent (--help) et trouvent l'outil commun
for script in ("template_logger_gui.py", "template_logger.py"):
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", script), "--help"], capture_output=True, text=True)
    check(r.returncode == 0, f"tools/{script} --help")

print(f"TOUS LES TESTS PASSENT ({fails} echec(s))" if fails == 0 else f"{fails} ECHEC(S)")
sys.exit(1 if fails else 0)
