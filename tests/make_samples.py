"""Genere des fichiers FITS de test (numpy seulement, ecriture FITS manuelle).

Scene vue a l'ecran : fond en degrade, etoiles, tache ROUGE en haut a gauche,
VERTE au centre, BLEUE en bas a droite, et un carre BLANC dans le coin haut-gauche.
Une vignette correcte doit montrer exactement cela (orientation + couleurs).

usage : python make_samples.py [dossier_sortie]
"""
import os
import sys

import numpy as np

W, H = 1200, 800
rng = np.random.default_rng(42)


def card(key, value=None, comment=""):
    if value is None:
        s = key.ljust(8)
    else:
        if isinstance(value, bool):
            v = "T" if value else "F"
            v = v.rjust(20)
        elif isinstance(value, str):
            v = ("'" + value.replace("'", "''").ljust(8) + "'").ljust(20)
        else:
            v = repr(value).rjust(20)
        s = key.ljust(8) + "= " + v
        if comment:
            s += " / " + comment
    return s[:80].ljust(80)


def write_fits(path, data, bitpix, extra=(), bzero=None, as_extension=False):
    dtypes = {8: ">u1", 16: ">i2", 32: ">i4", -32: ">f4", -64: ">f8"}
    arr = np.ascontiguousarray(data).astype(dtypes[bitpix])
    shape = arr.shape[::-1]  # NAXIS1 = colonnes

    def header(cards):
        h = "".join(cards) + card("END")
        h += " " * (-len(h) % 2880)
        return h.encode("ascii")

    def axes_cards():
        cs = [card("BITPIX", bitpix), card("NAXIS", len(shape))]
        cs += [card(f"NAXIS{i + 1}", n) for i, n in enumerate(shape)]
        return cs

    body = arr.tobytes()
    body += b"\0" * (-len(body) % 2880)
    with open(path, "wb") as f:
        if as_extension:
            f.write(header([card("SIMPLE", True), card("BITPIX", 8), card("NAXIS", 0),
                            card("EXTEND", True)] + list(extra)))
            cards = [card("XTENSION", "IMAGE")] + axes_cards() + [card("PCOUNT", 0), card("GCOUNT", 1)]
        else:
            cards = [card("SIMPLE", True)] + axes_cards() + list(extra)
        if bzero is not None:
            cards += [card("BZERO", bzero), card("BSCALE", 1)]
        f.write(header(cards))
        f.write(body)
    print("ecrit", path)


def scene():
    """Retourne (R, G, B) en float, ligne 0 = haut de l'ecran."""
    y, x = np.mgrid[0:H, 0:W].astype(np.float64)
    bg = 1000 + 300 * x / W + 150 * y / H
    planes = [bg.copy(), bg.copy(), bg.copy()]

    def blob(cx, cy, r, amp):
        return amp * np.exp(-((x - cx) ** 2 + (y - cy) ** 2) / (2 * r * r))

    planes[0] += blob(W * 0.25, H * 0.25, 80, 3000)
    planes[1] += blob(W * 0.5, H * 0.5, 80, 3000)
    planes[2] += blob(W * 0.75, H * 0.75, 80, 3000)
    stars = np.zeros((H, W))
    for _ in range(300):
        sx, sy = rng.integers(5, W - 5), rng.integers(5, H - 5)
        stars[sy - 1:sy + 2, sx - 1:sx + 2] += rng.uniform(2000, 30000)
    for p in planes:
        p += stars
        p[20:90, 20:90] = 40000  # repere haut-gauche
        p += rng.normal(0, 25, p.shape)
    return [np.clip(p, 0, 65000) for p in planes]


def mosaic(r, g, b, pattern):
    """Mosaique CFA ; pattern decrit le bloc 2x2 en ordre fichier."""
    out = np.empty_like(r)
    src = {"R": r, "G": g, "B": b}
    for i, ch in enumerate(pattern):
        dy, dx = divmod(i, 2)
        out[dy::2, dx::2] = src[ch][dy::2, dx::2]
    return out


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "samples")
    os.makedirs(outdir, exist_ok=True)
    r, g, b = scene()
    lum = (r + g + b) / 3
    up = np.flipud  # ordre fichier par defaut : ligne 0 = bas de l'image

    p = lambda n: os.path.join(outdir, n)
    # Mono 16 bits non signe (BZERO = 32768), ordre bas-haut standard.
    write_fits(p("mono_u16.fits"), up(lum) - 32768, 16, bzero=32768)
    # Mono 8 bits.
    write_fits(p("mono_u8.fit"), up(lum) / 65000 * 255, 8)
    # Mono 32 bits flottant avec des NaN.
    f = up(lum).astype(np.float32) / 65535
    f[:50, :] = np.nan
    write_fits(p("mono_f32_nan.fits"), f, -32)
    # Mono 64 bits flottant dans une extension IMAGE.
    write_fits(p("mono_f64_ext.fts"), up(lum) / 65535, -64, as_extension=True)
    # Cube RGB (NAXIS3 = 3), entier 32 bits.
    write_fits(p("rgb_i32.fits"), np.stack([up(r), up(g), up(b)]), 32)
    # Cube RGB flottant ecrit de haut en bas.
    write_fits(p("rgb_f32_topdown.fits"), np.stack([r, g, b]).astype(np.float32) / 65535, -32,
               extra=[card("ROWORDER", "TOP-DOWN")])
    # Brutes Bayer TOP-DOWN (style N.I.N.A./ASIAIR), BAYERPAT en ordre fichier.
    for pat in ("RGGB", "BGGR", "GRBG", "GBRG"):
        write_fits(p(f"bayer_{pat.lower()}_topdown.fits"), mosaic(r, g, b, pat) - 32768, 16, bzero=32768,
                   extra=[card("BAYERPAT", pat), card("ROWORDER", "TOP-DOWN")])
    # Brute Bayer avec decalage YBAYROFF=1 : bloc reel = GBRG, declare RGGB + offset.
    write_fits(p("bayer_rggb_yoff1_topdown.fits"), mosaic(r, g, b, "GBRG") - 32768, 16, bzero=32768,
               extra=[card("BAYERPAT", "RGGB"), card("XBAYROFF", 0), card("YBAYROFF", 1),
                      card("ROWORDER", "TOP-DOWN")])
    # Brute Bayer bas-haut : mosaique en ordre fichier sur l'image retournee.
    write_fits(p("bayer_rggb_bottomup.fits"), mosaic(up(r), up(g), up(b), "RGGB") - 32768, 16, bzero=32768,
               extra=[card("BAYERPAT", "RGGB")])


if __name__ == "__main__":
    main()
