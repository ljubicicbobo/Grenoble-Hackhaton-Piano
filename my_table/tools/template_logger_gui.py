#!/usr/bin/env python3
"""
template_logger_gui.py - Collecte graphique du gabarit MEMS pour NanoEdge AI Studio.

Lanceur de l'outil commun du dépôt (outils/collecte_nanoedge.py) avec le profil de ce projet
(profil_collecte.json : 256 échantillons x 3 axes ax,ay,az entrelacés = 768 valeurs 0..1000, 500 = zéro).
Renommez les classes dans profil_collecte.json ; si vous changez le signal (Core/Src/signal.c),
mettez aussi à jour « longueur » et « affichage » (voir outils/README.md, « Le profil »).

Utilisation :
    python template_logger_gui.py                 # carte réelle (115200 bauds)
    python template_logger_gui.py --demo          # données simulées, sans carte
    python template_logger_gui.py --out test      # autre dossier (relatif au dossier de ce script)

Raccourcis : 1 à 9 = choisir la classe, Espace = démarrer/arrêter l'enregistrement,
Retour arrière = supprimer le dernier signal enregistré.
Dépendance : pip install pyserial  (tkinter est fourni avec Python sous Windows)
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "outils"))
import collecte_nanoedge  # noqa: E402

PROFILE = os.path.join(HERE, "profil_collecte.json")

if __name__ == "__main__":
    sys.exit(collecte_nanoedge.main(sys.argv[1:], profile_path=PROFILE,
                                    description="Collecte graphique du gabarit MEMS"))
