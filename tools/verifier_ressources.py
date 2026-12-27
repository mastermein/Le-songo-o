#!/usr/bin/env python3
import argparse
from pathlib import Path
from embarquer_assets import IMAGES_REQUISES, IMAGES_OPTIONNELLES, SONS_ATTENDUS, SONS_SONGOO

parser = argparse.ArgumentParser(description="Inventorier les ressources attendues sans les modifier.")
parser.add_argument("racine", type=Path)
args = parser.parse_args()
absentes = []
for nom in IMAGES_REQUISES:
    if not (args.racine / nom).is_file():
        absentes.append(nom)
print("Images obligatoires manquantes :", len(absentes))
for nom in absentes:
    print("  " + nom)
for titre, noms in (("Images optionnelles", IMAGES_OPTIONNELLES), ("Sons référencés", SONS_ATTENDUS + SONS_SONGOO)):
    presents = sum((args.racine / nom).is_file() for nom in noms)
    print(f"{titre} présents : {presents}/{len(noms)}")
raise SystemExit(1 if absentes else 0)
