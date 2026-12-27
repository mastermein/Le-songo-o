#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import os
import sys

# Meme liste que kSongooImagesRequises (SongooAssets.h) : le static_assert signale toute divergence.
IMAGES_REQUISES = (
    ["assets/trou%d.png" % i for i in range(16)]
    + ["assets/Background.png", "assets/hand.png", "assets/Songo'oIcon.png"]
    + ["assets/parchemin_histoire.png"]
    # Interface : voir tools/preparer_mes_images.py et tools/generer_ui.py (copier leurs sorties dans assets/)
    + ["assets/ui_btn_normal.png",
       "assets/ui_btn_survol.png",
       "assets/ui_btn_appui.png",
       "assets/ui_panel_j1.png",
       "assets/ui_panel_j1_on.png",
       "assets/ui_panel_j2.png",
       "assets/ui_panel_j2_on.png",
       "assets/ui_plaque.png",
       "assets/ui_fond_partie.png",
       "assets/ui_m_nouvelle.png",
       "assets/ui_m_histoire.png",
       "assets/ui_m_options.png",
       "assets/ui_m_credits.png",
       "assets/ui_m_quitter.png",
       "assets/ui_logo.png",
       "assets/ui_b_menu.png",
       "assets/ui_b_options.png",
       "assets/ui_b_credits.png"]
)
IMAGES_OPTIONNELLES = ["assets/ui_m_aventure.png", "assets/logo_rihen_intro.png"]  # bouton complet, avec son texte
SONS_ATTENDUS = ["audio/background.mp3", "audio/credit.mp3", "audio/deposit.mp3",
                 "audio/pickup.mp3", "audio/tambour.mp3"]
# Pack facultatif : lu d'abord dans Applications/Songoo/audio, puis dans le dossier source.
SONS_SONGOO = [
    "audio/credit.wav",
    "audio/ambiance_menu_aventure_boucle.wav", "audio/ambiance_partie_boucle.wav",
    "audio/clic_bouton.wav", "audio/selection_trou.wav", "audio/ramasser_graines.wav",
    "audio/deposer_graine.wav", "audio/capture.wav", "audio/changement_tour_tambour.wav",
    "audio/coup_impossible.wav", "audio/annuler_coup.wav", "audio/etoile.wav",
    "audio/victoire.wav", "audio/defaite.wav"
]
EXTS_IMAGES = {".png", ".jpg", ".jpeg"}
EXTS_SONS = {".mp3", ".wav", ".ogg"}


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    racine = sys.argv[1]
    sans_audio = "--sans-audio" in sys.argv
    base = os.path.dirname(os.path.abspath(__file__))
    sortie = os.path.join(base, "..", "src", "Songoo", "SongooAssetsDonnees.h")

    manquantes = [n for n in IMAGES_REQUISES if not os.path.isfile(os.path.join(racine, *n.split("/")))]
    if manquantes:
        print("IMAGES OBLIGATOIRES MANQUANTES (%d) sous %s :" % (len(manquantes), racine))
        for n in manquantes:
            print("  -", n)
        print("Rien n'a ete ecrit : le jeu ne compilera pas tant que ces images n'existent pas.")
        return 1

    fichiers = [(n, os.path.join(racine, *n.split("/"))) for n in IMAGES_REQUISES]
    for nom in IMAGES_OPTIONNELLES:
        chemin = os.path.join(racine, *nom.split("/"))
        if nom == "assets/logo_rihen_intro.png":
            projet = os.path.abspath(os.path.join(base, ".."))
            candidat = os.path.join(projet, *nom.split("/"))
            if os.path.isfile(candidat): chemin = candidat
        if os.path.isfile(chemin):
            fichiers.append((nom, chemin))
            print("image optionnelle incluse :", nom)
    if not sans_audio:
        projet = os.path.abspath(os.path.join(base, ".."))
        for n in SONS_SONGOO:
            candidates = [os.path.join(projet, *n.split("/")), os.path.join(racine, *n.split("/"))]
            chemin = next((c for c in candidates if os.path.isfile(c)), None)
            if chemin:
                fichiers.append((n, chemin))
                print("son du pack :", n)
            else:
                print("avertissement : son du pack absent (facultatif) :", n)
        for n in SONS_ATTENDUS:
            chemin = os.path.join(racine, *n.split("/"))
            if os.path.isfile(chemin):
                fichiers.append((n, chemin))
            else:
                print("avertissement : son absent, le jeu sera muet pour lui :", n)

    with open(sortie, "w", encoding="utf-8", newline="\n") as f:
        f.write("// GENERE par tools/embarquer_assets.py - ne pas modifier a la main.\n#pragma once\n")
        f.write('#include "Songoo/SongooAssets.h"\n\nnamespace nkentseu {\nnamespace jeux {\nnamespace songoo {\nnamespace donnees {\n')
        for i, (_, chemin) in enumerate(fichiers):
            with open(chemin, "rb") as src:
                data = src.read()
            f.write("inline const uint8 kD%d[] = {\n" % i)
            for k in range(0, len(data), 24):
                f.write(",".join(str(b) for b in data[k:k + 24]) + ",\n")
            f.write("0};\n")
        f.write("}\n\ninline constexpr NkSongooAsset kSongooAssets[] = {\n")
        for i, (nom, chemin) in enumerate(fichiers):
            f.write('    {"%s", donnees::kD%d, %d},\n' % (nom, i, os.path.getsize(chemin)))
        f.write("};\ninline constexpr int32 kSongooAssetsN = %d;\n}}}\n" % len(fichiers))

    total = sum(os.path.getsize(c) for _, c in fichiers)
    print("%d fichiers embarques (%.1f Mo) -> %s" % (len(fichiers), total / 1e6, os.path.normpath(sortie)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
