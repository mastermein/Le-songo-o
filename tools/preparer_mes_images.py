#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import glob
import os
import sys

import numpy as np
from PIL import Image
from scipy import ndimage as ndi


def detourer(img, seuil=215, erosion=2, neutre=False):
    """Rend transparent le fond clair (blanc ou damier gris) relie aux bords de l'image.
    neutre=True : considere aussi comme fond tout gris/blanc peu colore (ombre portee grise, damier)."""
    rgb = np.asarray(img.convert("RGB"))
    mn = rgb.min(axis=2).astype(int)
    mx = rgb.max(axis=2).astype(int)
    clair = (mn >= seuil) if not neutre else ((mx - mn) < 26) & (mn >= 95)
    lab, n = ndi.label(clair)
    bord = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    if neutre:   # aussi les poches fermees assez grandes (centre des O et du G) : ce sont du damier
        taille = ndi.sum(clair, lab, index=np.arange(1, n + 1))
        bord |= {i + 1 for i, t in enumerate(taille) if t > 300}
    fond = np.isin(lab, list(bord))
    # on mange `erosion` pixels du sujet pour supprimer la frange blanche, puis on adoucit le bord
    fond = ndi.binary_dilation(fond, iterations=erosion)
    alpha = 1.0 - ndi.gaussian_filter(fond.astype(np.float32), 0.9)
    out = np.dstack([rgb, np.clip(alpha, 0, 1) * 255]).astype(np.uint8)
    return Image.fromarray(out, "RGBA")


def rogner(img, marge=6):
    bb = img.getchannel("A").point(lambda v: 255 if v > 20 else 0).getbbox()
    if not bb:
        return img
    x0, y0, x1, y1 = bb
    return img.crop((max(0, x0 - marge), max(0, y0 - marge), min(img.width, x1 + marge), min(img.height, y1 + marge)))


def largeur(img, w):
    return img.resize((w, max(1, round(img.height * w / img.width))), Image.LANCZOS)


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    src = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets_ui")
    os.makedirs(out, exist_ok=True)

    for fichier, nom in (("BN", "nouvelle"), ("BH", "histoire"), ("BO", "options"), ("BC", "credits"), ("BQ", "quitter")):
        im = rogner(detourer(Image.open(os.path.join(src, fichier + ".png"))))
        largeur(im, 960).save(os.path.join(out, "ui_m_%s.png" % nom), optimize=True)

    logo = rogner(detourer(Image.open(os.path.join(src, "Logo_Menu.png")), erosion=3, neutre=True))
    largeur(logo, 1400).save(os.path.join(out, "ui_logo.png"), optimize=True)

    rangee = glob.glob(os.path.join(src, "file_*.png"))
    if rangee:
        r = Image.open(rangee[0]).convert("RGBA")
        a = np.asarray(r.getchannel("A")).astype(np.float32)
        col = a.sum(axis=0)
        # on coupe la rangee en 3 aux deux colonnes les plus vides autour de 1/3 et 2/3
        w = r.width
        coupes = []
        for centre in (w // 3, 2 * w // 3):
            lo, hi = centre - w // 12, centre + w // 12
            coupes.append(lo + int(np.argmin(col[lo:hi])))
        morceaux = [r.crop((0, 0, coupes[0], r.height)), r.crop((coupes[0], 0, coupes[1], r.height)),
                    r.crop((coupes[1], 0, w, r.height))]
        for nom, m in zip(("menu", "options", "credits"), morceaux):
            largeur(rogner(m), 640).save(os.path.join(out, "ui_b_%s.png" % nom), optimize=True)

    fond = Image.open(os.path.join(src, "Songo_oIcon.png")).convert("RGBA")
    fond.save(os.path.join(out, "Songo'oIcon.png"), optimize=True)
    print("images pretes dans", os.path.normpath(out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
