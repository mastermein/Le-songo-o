#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import distance_transform_edt as edt
from scipy.ndimage import gaussian_filter

OR_STOPS = [(0.0, (255, 232, 130)), (0.35, (255, 196, 62)), (0.7, (228, 138, 26)), (1.0, (150, 80, 12))]
BLEU_STOPS = [(0.0, (190, 230, 255)), (0.35, (110, 190, 255)), (0.7, (50, 130, 230)), (1.0, (20, 70, 150))]
BOIS_STOPS = [(0.0, (78, 42, 18)), (0.45, (46, 25, 11)), (1.0, (20, 11, 5))]
BOIS_BLEU = [(0.0, (30, 38, 56)), (0.45, (18, 24, 38)), (1.0, (8, 11, 20))]


def vgrad(h, w, stops):
    ys = np.linspace(0.0, 1.0, h)
    pos = [s[0] for s in stops]
    out = np.zeros((h, w, 3), np.float32)
    for c in range(3):
        out[:, :, c] = np.interp(ys, pos, [s[1][c] for s in stops])[:, None]
    return out


def grain(h, w, seed, amp):
    """Veines horizontales : ne varie qu'avec y, donc le milieu d'un bouton peut s'etirer sans couture."""
    rng = np.random.default_rng(seed)
    r = gaussian_filter(rng.normal(0, 1, h), 1.5)
    r = r / (r.std() + 1e-6)
    return (1.0 + amp * r)[:, None, None].astype(np.float32)


def comp(base, rgb, alpha):
    """Pose une couche (rgb, alpha) sur base RGBA (flottants 0..1 / 0..255 pour rgb)."""
    a = np.clip(alpha, 0, 1)[..., None]
    ba = base[..., 3:4]
    oa = a + ba * (1 - a)
    orgb = (rgb * a + base[..., :3] * ba * (1 - a)) / np.maximum(oa, 1e-6)
    return np.concatenate([orgb, oa], -1).astype(np.float32)


def couleur(h, w, rgb):
    out = np.zeros((h, w, 3), np.float32)
    out[:, :] = rgb
    return out


def poly_mask(w, h, pts):
    im = Image.new("L", (w, h), 0)
    ImageDraw.Draw(im).polygon(pts, fill=255)
    return np.asarray(im, np.float32) / 255.0


def dist_int(mask):
    """Distance au bord, en considerant l'exterieur de l'image comme vide."""
    p = 4
    m = np.pad(mask > 0.5, p, constant_values=False)
    return edt(m)[p:-p, p:-p]


def bande(d, centre, demi):
    return np.clip(1.0 - np.abs(d - centre) / demi, 0, 1)


def vers_png(rgba, taille, chemin):
    arr = np.concatenate([rgba[..., :3], rgba[..., 3:4] * 255.0], -1)
    img = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGBA")
    if img.size != taille:
        img = img.resize(taille, Image.LANCZOS)
    img.save(chemin, optimize=True)
    return img


# --------------------------------------------------------------------------- boutons
def bouton(etat, chemin):
    S = 2
    W, H, M, d = 1200, 180, 20, 64
    TW, TH = W + 2 * M, H + 2 * M
    pts = [(M + d, M), (M + W - d, M), (M + W, M + H / 2), (M + W - d, M + H), (M + d, M + H), (M, M + H / 2)]
    mask = poly_mask(TW * S, TH * S, [(x * S, y * S) for x, y in pts])
    din = edt(mask > 0.5)
    dout = edt(mask < 0.5)
    base = np.zeros((TH * S, TW * S, 4), np.float32)

    if etat == "survol":
        glow = np.exp(-dout / (7.0 * S)) * 0.95 * (mask < 0.5)
        base = comp(base, couleur(TH * S, TW * S, (255, 150, 25)), glow)

    k = {"normal": 1.0, "survol": 1.15, "appui": 0.62}[etat]
    fond = vgrad(TH * S, TW * S, BOIS_STOPS) * grain(TH * S, TW * S, 7, 0.07)
    if etat == "survol":
        fond = fond * 1.25
    fond = np.clip(fond * (0.75 if etat == "appui" else 1.0), 0, 255)
    base = comp(base, fond, mask)

    # reflet doux sous le bord haut
    reflet = np.exp(-np.clip(din - 12 * S, 0, None) / (14 * S)) * (din > 12 * S) * 0.22
    haut = np.linspace(1, 0, TH * S)[:, None]
    base = comp(base, couleur(TH * S, TW * S, (255, 200, 110)), reflet * haut * mask)

    or_ = vgrad(TH * S, TW * S, OR_STOPS) * k
    or_ = np.clip(or_, 0, 255)
    base = comp(base, or_, (din < 10 * S) * mask)
    base = comp(base, couleur(TH * S, TW * S, (62, 30, 5)), bande(din, 1.0 * S, 1.6 * S) * mask)
    base = comp(base, couleur(TH * S, TW * S, (18, 9, 3)), bande(din, 12 * S, 2.6 * S) * 0.75 * mask)
    base = comp(base, np.clip(or_ * 0.95, 0, 255), bande(din, 25 * S, 1.4 * S) * 0.55 * mask)

    # emblemes en losange, a gauche et a droite
    em = Image.new("L", (TW * S, TH * S), 0)
    dr = ImageDraw.Draw(em)
    cy = (M + H / 2) * S
    for cx in (M + 68, M + W - 68):
        cx *= S
        for dem, ep in ((34, 6), ):
            dr.polygon([(cx, cy - dem * S), (cx + dem * S, cy), (cx, cy + dem * S), (cx - dem * S, cy)], fill=255)
            dr.polygon([(cx, cy - (dem - ep) * S), (cx + (dem - ep) * S, cy), (cx, cy + (dem - ep) * S),
                        (cx - (dem - ep) * S, cy)], fill=0)
        dr.polygon([(cx, cy - 15 * S), (cx + 15 * S, cy), (cx, cy + 15 * S), (cx - 15 * S, cy)], fill=255)
        dr.polygon([(cx, cy - 6 * S), (cx + 6 * S, cy), (cx, cy + 6 * S), (cx - 6 * S, cy)], fill=0)
    em = np.asarray(em, np.float32) / 255.0
    base = comp(base, or_, em)

    vers_png(base, (TW, TH), chemin)


# --------------------------------------------------------------------------- icones
def icone(nom, chemin):
    N = 512
    im = Image.new("L", (N, N), 0)
    dr = ImageDraw.Draw(im)
    if nom == "play":
        dr.polygon([(150, 90), (150, 422), (440, 256)], fill=255)
    elif nom == "histoire":
        dr.rounded_rectangle((100, 70, 412, 442), radius=48, fill=255)
        for y in (150, 225, 300, 375):
            dr.rounded_rectangle((165, y - 14, 355, y + 14), radius=12, fill=0)
            dr.rectangle((135, y - 14, 150, y + 14), fill=0)
    elif nom == "options":
        c = 256
        dr.ellipse((c - 140, c - 140, c + 140, c + 140), fill=255)
        t = Image.new("L", (N, N), 0)
        for k in range(8):
            tooth = Image.new("L", (N, N), 0)
            ImageDraw.Draw(tooth).rounded_rectangle((c - 38, c - 205, c + 38, c - 110), radius=14, fill=255)
            t = Image.fromarray(np.maximum(np.asarray(t), np.asarray(tooth.rotate(k * 45, center=(c, c)))))
        im = Image.fromarray(np.maximum(np.asarray(im), np.asarray(t)))
        dr = ImageDraw.Draw(im)
        dr.ellipse((c - 62, c - 62, c + 62, c + 62), fill=0)
    elif nom == "credits":
        dr.polygon([(256, 125), (256, 430), (60, 392), (60, 98)], fill=255)
        dr.polygon([(256, 125), (256, 430), (452, 392), (452, 98)], fill=255)
        for y in (190, 250, 310):
            dr.line((100, y - 8, 225, y + 14), fill=0, width=14)
            dr.line((412, y - 8, 287, y + 14), fill=0, width=14)
        dr.rectangle((247, 100, 265, 440), fill=0)
    elif nom == "quitter":
        dr.rounded_rectangle((70, 62, 270, 450), radius=26, fill=255)
        dr.rounded_rectangle((110, 102, 230, 410), radius=14, fill=0)
        dr.ellipse((200, 240, 222, 262), fill=255)
        dr.rectangle((250, 235, 380, 277), fill=255)
        dr.polygon([(365, 185), (462, 256), (365, 327)], fill=255)
    elif nom == "menu":
        dr.polygon([(256, 62), (44, 252), (118, 252), (118, 440), (394, 440), (394, 252), (468, 252)], fill=255)
        dr.rounded_rectangle((216, 312, 296, 440), radius=10, fill=0)
    m = np.asarray(im, np.float32) / 255.0
    if nom in ("play",):
        m = (gaussian_filter(m, 10) > 0.5).astype(np.float32)
    m = gaussian_filter(m, 1.0)
    h = N
    base = np.zeros((h, N, 4), np.float32)
    ombre = np.roll(gaussian_filter(m, 7), 9, axis=0) * 0.65
    base = comp(base, couleur(h, N, (0, 0, 0)), ombre)
    stops = [(0.0, (255, 238, 140)), (0.5, (255, 190, 50)), (1.0, (205, 112, 12))]
    base = comp(base, vgrad(h, N, stops), m)
    base = comp(base, couleur(h, N, (255, 250, 210)), np.clip(m - np.roll(m, 6, axis=0), 0, 1) * 0.6)
    vers_png(base, (128, 128), chemin)


# --------------------------------------------------------------------------- medaillon masque
def masque(dr, cx, cy, k, fill):
    def p(x, y):
        return (cx + x * k, cy + y * k)
    dr.polygon([p(-40, -48), p(-26, -80), p(-8, -56), p(0, -88), p(8, -56), p(26, -80), p(40, -48)], fill=fill)
    dr.ellipse((cx - 38 * k, cy - 54 * k, cx + 38 * k, cy + 52 * k), fill=fill)


def masque_traits(dr, cx, cy, k, fond):
    def p(x, y):
        return (cx + x * k, cy + y * k)
    for sx in (-1, 1):
        dr.polygon([p(sx * 8, -12), p(sx * 30, -20), p(sx * 26, -8), p(sx * 10, -6)], fill=fond)
    dr.polygon([p(-4, -4), p(4, -4), p(7, 24), p(-7, 24)], fill=fond)
    dr.ellipse((cx - 10 * k, cy + 30 * k, cx + 10 * k, cy + 40 * k), fill=fond)
    dr.polygon([p(0, -50), p(8, -40), p(0, -30), p(-8, -40)], fill=fond)


# --------------------------------------------------------------------------- panneaux joueur
def panneau(joueur, actif, chemin):
    S = 2
    W, H = 1020, 280
    bleu = joueur == 2
    stops = BLEU_STOPS if bleu else OR_STOPS
    bois = BOIS_BLEU if bleu else BOIS_STOPS
    c = 34
    pts = [(c, 0), (W - c, 0), (W, c), (W, H - c), (W - c, H), (c, H), (0, H - c), (0, c)]
    # on dessine toujours a la maniere du J1 (medaillon a gauche) puis on retourne pour le J2
    mask = poly_mask(W * S, H * S, [(x * S, y * S) for x, y in pts])
    din = dist_int(mask)
    base = np.zeros((H * S, W * S, 4), np.float32)
    k = 1.25 if actif else 1.0
    fond = vgrad(H * S, W * S, bois) * grain(H * S, W * S, 11 if not bleu else 12, 0.07)
    base = comp(base, np.clip(fond, 0, 255), mask)
    if actif:
        teinte = (255, 180, 40) if not bleu else (70, 160, 255)
        lueur = np.exp(-np.clip(din - 14 * S, 0, None) / (18 * S)) * (din > 14 * S) * 0.30
        base = comp(base, couleur(H * S, W * S, teinte), lueur * mask)
    or_ = np.clip(vgrad(H * S, W * S, stops) * k, 0, 255)
    base = comp(base, or_, (din < 9 * S) * mask)
    base = comp(base, couleur(H * S, W * S, (14, 8, 3)), bande(din, 1.0 * S, 1.6 * S) * mask)
    base = comp(base, couleur(H * S, W * S, (10, 6, 3)), bande(din, 11 * S, 2.4 * S) * 0.75 * mask)
    base = comp(base, or_, bande(din, 22 * S, 1.3 * S) * 0.5 * mask)

    # encart des graines gagnees (cote droit en orientation J1)
    enc = Image.new("L", (W * S, H * S), 0)
    ImageDraw.Draw(enc).rounded_rectangle((640 * S, 52 * S, 990 * S, 228 * S), radius=22 * S, fill=255)
    enc = np.asarray(enc, np.float32) / 255.0
    de = dist_int(enc)
    base = comp(base, couleur(H * S, W * S, (8, 5, 3)), enc * 0.78)
    base = comp(base, or_, bande(de, 2.0 * S, 1.6 * S) * 0.7 * enc)

    # medaillon
    cx, cy, R = 150 * S, 140 * S, 100 * S
    md = Image.new("L", (W * S, H * S), 0)
    ImageDraw.Draw(md).ellipse((cx - R, cy - R, cx + R, cy + R), fill=255)
    md = np.asarray(md, np.float32) / 255.0
    dm = dist_int(md)
    base = comp(base, couleur(H * S, W * S, (0, 0, 0)), gaussian_filter(md, 6 * S) * 0.5)
    base = comp(base, np.clip(or_, 0, 255), (dm < 9 * S) * md)
    base = comp(base, couleur(H * S, W * S, (40, 22, 10) if not bleu else (14, 22, 40)), (dm >= 9 * S) * md)
    base = comp(base, couleur(H * S, W * S, (14, 8, 3)), bande(dm, 10.5 * S, 1.5 * S) * md)
    glyphe = Image.new("L", (W * S, H * S), 0)
    gd = ImageDraw.Draw(glyphe)
    masque(gd, cx, cy + 14 * S, 0.9 * S, 255)
    traits = Image.new("L", (W * S, H * S), 0)
    td = ImageDraw.Draw(traits)
    masque_traits(td, cx, cy + 14 * S, 0.9 * S, 255)
    glyphe = np.asarray(glyphe, np.float32) / 255.0
    traits = np.asarray(traits, np.float32) / 255.0
    base = comp(base, or_, glyphe)
    base = comp(base, couleur(H * S, W * S, (40, 22, 10) if not bleu else (14, 22, 40)), traits)

    # petits losanges aux chanfreins
    lo = Image.new("L", (W * S, H * S), 0)
    ld = ImageDraw.Draw(lo)
    for (x, y) in ((c * 0.45, c * 0.45), (W - c * 0.45, c * 0.45), (c * 0.45, H - c * 0.45), (W - c * 0.45, H - c * 0.45)):
        x *= S
        y *= S
        r = 9 * S
        ld.polygon([(x, y - r), (x + r, y), (x, y + r), (x - r, y)], fill=255)
    base = comp(base, np.clip(or_ * 1.05, 0, 255), np.asarray(lo, np.float32) / 255.0)

    if bleu:
        base = base[:, ::-1]
    vers_png(base, (W, H), chemin)


# --------------------------------------------------------------------------- plaque du message
def plaque(chemin):
    S = 2
    W, H = 920, 330
    c = 40
    corps = [(20 + c, 96), (900 - c, 96), (900, 96 + c), (900, 310 - c), (900 - c, 310), (20 + c, 310), (20, 310 - c), (20, 96 + c)]
    crete = [(350, 100), (400, 40), (520, 40), (570, 100)]
    m1 = poly_mask(W * S, H * S, [(x * S, y * S) for x, y in corps])
    m2 = poly_mask(W * S, H * S, [(x * S, y * S) for x, y in crete])
    mask = np.maximum(m1, m2)
    din = edt(mask > 0.5)
    base = np.zeros((H * S, W * S, 4), np.float32)
    fond = vgrad(H * S, W * S, BOIS_STOPS) * grain(H * S, W * S, 21, 0.07)
    base = comp(base, np.clip(fond, 0, 255), mask)
    or_ = np.clip(vgrad(H * S, W * S, OR_STOPS), 0, 255)
    base = comp(base, or_, (din < 9 * S) * mask)
    base = comp(base, couleur(H * S, W * S, (14, 8, 3)), bande(din, 1.0 * S, 1.6 * S) * mask)
    base = comp(base, couleur(H * S, W * S, (10, 6, 3)), bande(din, 11 * S, 2.4 * S) * 0.75 * mask)
    base = comp(base, or_, bande(din, 22 * S, 1.3 * S) * 0.5 * mask)
    # cache la jonction entre la crete et le corps
    em = Image.new("L", (W * S, H * S), 0)
    dr = ImageDraw.Draw(em)
    cx, cy = 460 * S, 72 * S
    for dem, ep in ((34, 6),):
        dr.polygon([(cx, cy - dem * S), (cx + dem * S, cy), (cx, cy + dem * S), (cx - dem * S, cy)], fill=255)
        dr.polygon([(cx, cy - (dem - ep) * S), (cx + (dem - ep) * S, cy), (cx, cy + (dem - ep) * S),
                    (cx - (dem - ep) * S, cy)], fill=0)
    dr.polygon([(cx, cy - 13 * S), (cx + 13 * S, cy), (cx, cy + 13 * S), (cx - 13 * S, cy)], fill=255)
    # filets de part et d'autre du texte
    for y in (140, 268):
        dr.rounded_rectangle((120 * S, y * S - 2 * S, 800 * S, y * S + 2 * S), radius=2 * S, fill=255)
        dr.polygon([(460 * S, y * S - 9 * S), (469 * S, y * S), (460 * S, y * S + 9 * S), (451 * S, y * S)], fill=255)
    base = comp(base, or_, np.asarray(em, np.float32) / 255.0 * 0.95)
    vers_png(base, (W, H), chemin)


# --------------------------------------------------------------------------- titre
def titre(chemin):
    W, H = 1100, 260
    S = 2
    pol = "/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf"
    font = ImageFont.truetype(pol, 170 * S)
    txt = "SONGO'O"
    tm = Image.new("L", (W * S, H * S), 0)
    dr = ImageDraw.Draw(tm)
    bb = dr.textbbox((0, 0), txt, font=font)
    x = (W * S - (bb[2] - bb[0])) // 2 - bb[0]
    y = (H * S - (bb[3] - bb[1])) // 2 - bb[1] + 4 * S
    dr.text((x, y), txt, font=font, fill=255)
    m = np.asarray(tm, np.float32) / 255.0
    base = np.zeros((H * S, W * S, 4), np.float32)
    base = comp(base, couleur(H * S, W * S, (255, 140, 20)), gaussian_filter(m, 16 * S) * 1.2)
    dil = (gaussian_filter(m, 5 * S) > 0.18).astype(np.float32)
    base = comp(base, couleur(H * S, W * S, (40, 18, 4)), gaussian_filter(dil, 1.0 * S))
    dil2 = (gaussian_filter(m, 2.5 * S) > 0.3).astype(np.float32)
    base = comp(base, couleur(H * S, W * S, (130, 62, 8)), gaussian_filter(dil2, 0.8 * S))
    base = comp(base, vgrad(H * S, W * S, [(0.0, (255, 244, 170)), (0.45, (255, 200, 60)), (1.0, (214, 120, 14))]),
                gaussian_filter(m, 0.8 * S))
    haut = np.clip(m - np.roll(m, 5 * S, axis=0), 0, 1)
    base = comp(base, couleur(H * S, W * S, (255, 252, 220)), haut * 0.55)
    bas = np.clip(m - np.roll(m, -5 * S, axis=0), 0, 1)
    base = comp(base, couleur(H * S, W * S, (110, 50, 5)), bas * 0.45)
    # filets dores et losanges au-dessus et au-dessous
    orn = Image.new("L", (W * S, H * S), 0)
    od = ImageDraw.Draw(orn)
    for yy in (22, H - 22):
        yy *= S
        od.rounded_rectangle((150 * S, yy - 2 * S, 470 * S, yy + 2 * S), radius=2 * S, fill=255)
        od.rounded_rectangle((630 * S, yy - 2 * S, 950 * S, yy + 2 * S), radius=2 * S, fill=255)
        cx = 550 * S
        r = 14 * S
        od.polygon([(cx, yy - r), (cx + r, yy), (cx, yy + r), (cx - r, yy)], fill=255)
    base = comp(base, np.clip(vgrad(H * S, W * S, OR_STOPS), 0, 255), np.asarray(orn, np.float32) / 255.0)
    vers_png(base, (W, H), chemin)


# --------------------------------------------------------------------------- fond de partie
def fond_partie(chemin):
    W, H = 1600, 900
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    dx = (xx - W / 2) / (W / 2)
    dy = (yy - H * 0.55) / (H / 2)
    r = np.sqrt(dx * dx * 0.8 + dy * dy)
    lum = np.clip(1.0 - r * 0.78, 0, 1) ** 1.6
    rgb = np.zeros((H, W, 3), np.float32)
    rgb[..., 0] = 10 + 62 * lum
    rgb[..., 1] = 6 + 30 * lum
    rgb[..., 2] = 3 + 11 * lum
    rng = np.random.default_rng(5)
    veine = gaussian_filter(rng.normal(0, 1, (H, 1)), 2.0)
    veine = veine / (veine.std() + 1e-6)
    rgb *= (1.0 + 0.05 * veine)[..., None]
    # frise kente fine en bas
    couls = [(150, 62, 18), (214, 160, 40), (34, 94, 44)]
    bandeau = np.zeros((10, W, 3), np.float32)
    seg = W / 40.0
    for i in range(W):
        bandeau[:, i] = couls[int(i / seg) % 3]
    rgb[H - 10:H] = rgb[H - 10:H] * 0.3 + bandeau * 0.7
    img = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    img.save(chemin, optimize=True)


def main():
    sortie = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets_ui")
    os.makedirs(sortie, exist_ok=True)
    p = lambda n: os.path.join(sortie, n)
    for etat in ("normal", "survol", "appui"):
        bouton(etat, p("ui_btn_%s.png" % etat))
    for ic in ("play", "histoire", "options", "credits", "quitter", "menu"):
        icone(ic, p("ui_ic_%s.png" % ic))
    for j in (1, 2):
        panneau(j, False, p("ui_panel_j%d.png" % j))
        panneau(j, True, p("ui_panel_j%d_on.png" % j))
    plaque(p("ui_plaque.png"))
    titre(p("ui_titre.png"))
    fond_partie(p("ui_fond_partie.png"))
    print("images ecrites dans", os.path.normpath(sortie))


if __name__ == "__main__":
    main()
