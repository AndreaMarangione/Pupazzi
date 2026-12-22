#!/usr/bin/env python3
# Generates src/engine/font_hud.h (declarations) and src/engine/font_hud_data.h (data): HUD glyphs
# and drawings (since 0.5.2, Orbita style), already at the exact pixel size at 640x480, with soft
# edges.
#   python3 tools/make_font.py                         (writes the two files in src/engine/)
#   python3 tools/make_font.py --anteprima FILE.png    (the atlas as the game builds it, glow excluded)
# Requires Pillow with raqm (the kerning pairs), uharfbuzz and freetype-py (Hindi, Chinese and
# Japanese): pip install uharfbuzz freetype-py.
#
# Latin glyphs: Chakra Petch SemiBold and Bold (third_party/fonts, SIL OFL 1.1), one "face" for
# each size used by the interface. Each face has its own set of glyphs: the titles only capitals,
# digits and punctuation, the texts all of ASCII with the accented letters of Italian, Spanish and
# Portuguese and a few symbols. The game texts are written in UTF-8; the symbols outside Latin-1
# have a slot from 0x80 to 0x9F (see SPECIAL), which in Latin-1 are control characters that are
# never used. The title faces also have the glow: the game computes it at startup by blurring the
# glyph (see hud.cpp), here there is only its slot in the atlas.
#
# Since 0.5.3 also the other scripts, only with the glyphs of the texts in lang/*.txt (testi.txt and
# the files of the planets, read by make_lang.py):
#  - Simplified Chinese and Japanese: Noto Sans CJK SC and JP, Medium and Bold (SIL OFL 1.1; from
#    the system: package fonts-noto-cjk, or the folder in PUPAZZI_NOTO_CJK), one glyph per code
#    point;
#  - Hindi: Poppins Medium and Bold (third_party/fonts, SIL OFL 1.1). Devanagari has to be shaped
#    (joined consonants, vowels before the consonant...): here each word of the texts is shaped
#    once with HarfBuzz and becomes a run of pieces (font glyphs, each at its position, in quarters
#    of a pixel); the game looks up the whole word. A word that is not there (a new text not yet
#    generated) is drawn letter by letter, without shaping it.
# Each Latin face has its own script faces (HUD_FACE_SF): for the small texts a little bigger than
# the Latin one (Chinese and Japanese at 14 pixels, Hindi at 15), in the big faces (@T32...) only
# the glyphs of the texts marked that way in lang/*.txt.
#
# Drawings: hearts, X, the faces of the 4 heroes in 3 layers, stars, small arrows, the Earth and the
# planets, the network, the arrows towards teammates and the crate power-ups (0.5.4), at every size
# needed; the game colors them by drawing them one on top of the other.
#
# In the generated file: for each glyph and drawing the position in the atlas (2048 wide, as tall
# as needed rounded up to ATLAS_STEP rows, at most ATLAS_MAX_H, packed here), the size, the offset from the pen on the baseline, the advance in
# sixteenths of a pixel and the pixels as 4-bit alpha (two per byte); for each face the kerning
# pairs (from a quarter of a pixel up).
import os
import re
import sys
from math import cos, pi, sin
from PIL import Image, ImageChops, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import make_lang  # noqa: E402

FONTS = ROOT + "/third_party/fonts/"
FONT = {600: FONTS + "ChakraPetch-SemiBold.ttf", 700: FONTS + "ChakraPetch-Bold.ttf"}
DEVA_FONT = {"M": FONTS + "Poppins-Medium.ttf", "B": FONTS + "Poppins-Bold.ttf"}
NOTO_DIR = os.environ.get("PUPAZZI_NOTO_CJK", "/usr/share/fonts/opentype/noto")
CJK_FONT = {"M": NOTO_DIR + "/NotoSansCJK-Medium.ttc", "B": NOTO_DIR + "/NotoSansCJK-Bold.ttc"}
CJK_INDEX = {"SC": 2, "JP": 0}     # faces inside the .ttc files: 0 JP, 1 KR, 2 SC, 3 TC, 4 HK
ATLAS_W = 2048
# Height: the rows used rounded up to a multiple of ATLAS_STEP (the atlas grows a little at a time, not
# doubling: the GPU renderer uploads it as a texture that is not a power of two, which OpenGL ES 2 allows
# with CLAMP_TO_EDGE and without mipmaps, see glr.cpp), at most ATLAS_MAX_H (the texture size every GPU
# of OpenGL ES 2 takes is 2048, the console's Mali-G31 takes 8192; the memory is W x H bytes in the
# core, and as much again in the GPU).
ATLAS_STEP = 64
ATLAS_MAX_H = 4096
GLOW_PAD = 12          # glow margin: 3 box-blur passes of width 9 (radius 4)
SS = 16                # drawings are made 16 times bigger and then scaled down

SPECIAL = {"→": 0x80, "←": 0x81, "↑": 0x82, "↓": 0x83, "’": 0x84, "…": 0x85, "•": 0x86}
LATIN = "àèéìòùÀÈÉÌÒÙáíóúñÁÍÓÚÑçÇüÜöÖäÄ«»·×°âêîôûãõÂÊÎÔÛÃÕ¿¡ªº"
FULL = "".join(chr(c) for c in range(32, 127)) + LATIN + "".join(SPECIAL)
TITLE = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!?.,:;'-/()+ÀÈÉÌÒÙÁÍÓÚÑÇÜÖÄ×’→ÂÊÎÔÛÃÕ¿¡"

# name, weight, size in pixels, glyphs, glow, script face (Chinese, Japanese, Hindi)
FACES = [
    ("LOGO", 700, 80, "PUAZI", True, None),
    ("T44", 700, 44, TITLE, True, "T44"),
    ("T38", 700, 38, TITLE, True, "T38"),
    ("T32", 700, 32, TITLE, True, "T32"),
    ("T25", 700, 25, TITLE, False, "T25"),
    ("B24", 700, 24, FULL, False, "B22"),
    ("B22", 700, 22, FULL, False, "B22"),
    ("S17", 600, 17, FULL, False, "S16"),
    ("B16", 700, 16, FULL, False, "B16"),
    ("S16", 600, 16, FULL, False, "S16"),
    ("S15", 600, 15, FULL, False, "S16"),
    ("S14", 600, 14, FULL, False, "S16"),
    ("B13", 700, 13, FULL, False, "B13"),
    ("S13", 600, 13, FULL, False, "S13"),
    ("B12", 700, 12, FULL, False, "B13"),
    ("S12", 600, 12, FULL, False, "S13"),
    ("B11", 700, 11, FULL, False, "B13"),
    ("B10", 700, 10, FULL, False, "B13"),
]

# Script faces: weight (Medium or Bold), size in pixels for Chinese and Japanese and for Hindi,
# texts (all, or only those marked with the big face), glow.
SCRIPT_FACES = [
    ("S13", "M", 14, 15, None, False),
    ("B13", "B", 14, 15, None, False),
    ("S16", "M", 16, 17, None, False),
    ("B16", "B", 16, 17, None, False),
    ("B22", "B", 22, 22, "@B22", False),
    ("T25", "B", 24, 25, "@T25", False),
    ("T32", "B", 30, 30, "@T32", True),
    ("T38", "B", 36, 36, "@T38", True),
    ("T44", "B", 42, 42, "@T44", True),
]
SCRIPTS = ["SC", "JP", "DEVA"]           # like HUD_CJK_SC, HUD_CJK_JP, HUD_DEVA in hud.h
SCRIPT_LANG = {"SC": "zh", "JP": "ja", "DEVA": "hi"}
# The language names (language page, S16; entry on the first screen, S13) are each written with
# their own glyphs, whatever the chosen language.
LANG_NAMES = {"SC": "中文", "JP": "日本語", "DEVA": "हिन्दी"}


def slot(ch):
    c = ord(ch)
    if ch in SPECIAL:
        return SPECIAL[ch]
    assert c < 0x80 or 0xA0 <= c <= 0xFF, ch
    return c


def is_cjk(c):
    o = ord(c)
    return 0x3000 <= o <= 0x30FF or 0x3400 <= o <= 0x9FFF or 0xF900 <= o <= 0xFAFF or 0xFF00 <= o <= 0xFFEF


def is_deva(c):
    o = ord(c)
    return 0x900 <= o <= 0x97F or o in (0x200C, 0x200D)


DEVA_WORD = re.compile("[ऀ-ॿ‌‍]+")


def fnv(b):
    h = 2166136261
    for x in b:
        h = ((h ^ x) * 16777619) & 0xFFFFFFFF
    return h


# --- drawings ------------------------------------------------------------------------------------
# Each drawing receives an ImageDraw and the function P that maps the coordinates (u from 0 to 1
# across the width, v from 0 to 1 down the height, y pointing down) to pixels of the big image.


class Mapper:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.scale = min(w, h)

    def __call__(self, u, v):
        return (u * self.w, v * self.h)


def ellipse(d, P, cx, cy, rx, ry, rot=0.0, fill=255):
    a = rot * pi / 180.0
    pts = []
    for k in range(96):
        t = 2.0 * pi * k / 96
        x, y = rx * cos(t), ry * sin(t)
        pts.append(P(cx + x * cos(a) - y * sin(a), cy + x * sin(a) + y * cos(a)))
    d.polygon(pts, fill=fill)


def circle(d, P, cx, cy, r, fill=255):
    # A true circle even in a non-square box: r is in fractions of the width.
    ellipse(d, P, cx, cy, r, r * P.w / P.h, 0.0, fill)


def stroke(d, P, pts, w, fill=255):
    # Polyline of width w (in fractions of the short side) with round ends and joints.
    q = [P(u, v) for u, v in pts]
    width = int(round(w * P.scale))
    d.line(q, fill=fill, width=width, joint="curve")
    for x, y in (q[0], q[-1]):
        r = width / 2.0
        d.ellipse([x - r, y - r, x + r, y + r], fill=fill)


def heart_points(P, cx, cy, k):
    pts = []
    for i in range(160):
        t = 2.0 * pi * i / 160
        x = 16.0 * sin(t) ** 3
        y = 13.0 * cos(t) - 5.0 * cos(2 * t) - 2.0 * cos(3 * t) - cos(4 * t)
        pts.append(P(cx + x / 16.0 * k, cy - (y + 2.5) / 16.0 * k))
    return pts


def g_heart(d, P):
    d.polygon(heart_points(P, 0.5, 0.52, 0.43), fill=255)


def g_heart_empty(d, P):
    d.polygon(heart_points(P, 0.5, 0.52, 0.43), fill=255)
    d.polygon(heart_points(P, 0.5, 0.515, 0.25), fill=0)


def g_cross(d, P):
    stroke(d, P, [(0.2, 0.2), (0.8, 0.8)], 0.17)
    stroke(d, P, [(0.8, 0.2), (0.2, 0.8)], 0.17)


# Astro, astronaut from Earth: round helmet with the visor.
def astro_1(d, P):
    circle(d, P, 0.5, 0.46, 0.41)
    d.rounded_rectangle([P(0.25, 0.78), P(0.75, 0.97)], radius=0.07 * P.scale, fill=255)
    d.rounded_rectangle([P(0.03, 0.36), P(0.13, 0.58)], radius=0.04 * P.scale, fill=255)
    d.rounded_rectangle([P(0.87, 0.36), P(0.97, 0.58)], radius=0.04 * P.scale, fill=255)


def astro_2(d, P):
    d.rounded_rectangle([P(0.18, 0.27), P(0.82, 0.67)], radius=0.17 * P.scale, fill=255)


def astro_3(d, P):
    ellipse(d, P, 0.34, 0.39, 0.085, 0.055, -25.0)
    circle(d, P, 0.47, 0.34, 0.03)


# Mochi, rabbit from the Moon.
def mochi_1(d, P):
    ellipse(d, P, 0.5, 0.68, 0.34, 0.29)
    ellipse(d, P, 0.33, 0.29, 0.105, 0.25, -12.0)
    ellipse(d, P, 0.67, 0.29, 0.105, 0.25, 12.0)


def mochi_2(d, P):
    ellipse(d, P, 0.335, 0.32, 0.048, 0.165, -12.0)
    ellipse(d, P, 0.665, 0.32, 0.048, 0.165, 12.0)
    ellipse(d, P, 0.27, 0.77, 0.065, 0.045)
    ellipse(d, P, 0.73, 0.77, 0.065, 0.045)


def mochi_3(d, P):
    ellipse(d, P, 0.37, 0.64, 0.05, 0.068)
    ellipse(d, P, 0.63, 0.64, 0.05, 0.068)
    ellipse(d, P, 0.5, 0.75, 0.045, 0.032)


# Marzio, Martian from the pole.
def marzio_1(d, P):
    circle(d, P, 0.5, 0.62, 0.34)
    stroke(d, P, [(0.4, 0.36), (0.26, 0.12)], 0.065)
    stroke(d, P, [(0.6, 0.36), (0.74, 0.12)], 0.065)
    circle(d, P, 0.25, 0.1, 0.075)
    circle(d, P, 0.75, 0.1, 0.075)


def marzio_2(d, P):
    circle(d, P, 0.5, 0.56, 0.19)


def marzio_3(d, P):
    circle(d, P, 0.52, 0.58, 0.085)
    d.arc([P(0.37, 0.64), P(0.63, 0.86)], start=35, end=145, fill=255, width=int(round(0.045 * P.scale)))


# Zolfo, flame from Venus.
def zolfo_1(d, P):
    circle(d, P, 0.5, 0.68, 0.29)
    d.polygon([P(0.215, 0.7), P(0.2, 0.52), P(0.27, 0.35), P(0.34, 0.43), P(0.39, 0.21), P(0.47, 0.31), P(0.54, 0.03),
               P(0.62, 0.3), P(0.7, 0.17), P(0.75, 0.4), P(0.8, 0.52), P(0.785, 0.7)], fill=255)


def zolfo_2(d, P):
    circle(d, P, 0.5, 0.75, 0.19)
    d.polygon([P(0.315, 0.76), P(0.34, 0.56), P(0.43, 0.61), P(0.51, 0.34), P(0.6, 0.57), P(0.67, 0.5), P(0.685, 0.76)], fill=255)


def zolfo_3(d, P):
    ellipse(d, P, 0.415, 0.69, 0.045, 0.062, 8.0)
    ellipse(d, P, 0.585, 0.69, 0.045, 0.062, -8.0)


# Lesto, drop of quicksilver from Mercury (0.10): the drop with its tip bent back, a light streak, the eyes.
def lesto_1(d, P):
    circle(d, P, 0.5, 0.66, 0.31)
    d.polygon([P(0.2, 0.6), P(0.3, 0.38), P(0.45, 0.22), P(0.6, 0.1), P(0.74, 0.04), P(0.7, 0.16), P(0.68, 0.3),
               P(0.75, 0.45), P(0.8, 0.6)], fill=255)


def lesto_2(d, P):
    ellipse(d, P, 0.33, 0.6, 0.045, 0.13, 20.0)
    circle(d, P, 0.4, 0.4, 0.035)


def lesto_3(d, P):
    ellipse(d, P, 0.41, 0.66, 0.045, 0.065)
    ellipse(d, P, 0.59, 0.66, 0.045, 0.065)
    d.arc([P(0.4, 0.7), P(0.6, 0.86)], start=35, end=145, fill=255, width=int(round(0.04 * P.scale)))


# Nembo, storm cloud from Jupiter (0.11): the cloud of round puffs, the lightning under it, the eyes.
def nembo_1(d, P):
    circle(d, P, 0.3, 0.5, 0.2)
    circle(d, P, 0.52, 0.38, 0.26)
    circle(d, P, 0.74, 0.52, 0.19)
    d.rounded_rectangle([P(0.1, 0.48), P(0.92, 0.74)], radius=0.12 * P.scale, fill=255)


def nembo_2(d, P):
    d.polygon([P(0.5, 0.7), P(0.64, 0.7), P(0.56, 0.82), P(0.68, 0.82), P(0.42, 0.99), P(0.5, 0.86), P(0.38, 0.86)], fill=255)


def nembo_3(d, P):
    ellipse(d, P, 0.42, 0.54, 0.045, 0.065)
    ellipse(d, P, 0.62, 0.54, 0.045, 0.065)
    d.arc([P(0.43, 0.56), P(0.61, 0.7)], start=35, end=145, fill=255, width=int(round(0.035 * P.scale)))


# Anello, sprite of the rings of Saturn (0.12): the head with its pointed ears; the pointed cap and the ring; the eyes.
def anello_1(d, P):
    circle(d, P, 0.5, 0.58, 0.26)
    d.polygon([P(0.3, 0.5), P(0.02, 0.36), P(0.28, 0.7)], fill=255)
    d.polygon([P(0.7, 0.5), P(0.98, 0.36), P(0.72, 0.7)], fill=255)


def anello_2(d, P):
    d.polygon([P(0.25, 0.46), P(0.66, 0.02), P(0.75, 0.46)], fill=255)
    d.rounded_rectangle([P(0.22, 0.4), P(0.78, 0.5)], radius=0.05 * P.scale, fill=255)
    d.arc([P(0.08, 0.72), P(0.92, 1.0)], start=-10, end=190, fill=255, width=int(round(0.07 * P.scale)))


def anello_3(d, P):
    ellipse(d, P, 0.41, 0.6, 0.04, 0.06)
    ellipse(d, P, 0.59, 0.6, 0.04, 0.06)
    d.arc([P(0.42, 0.62), P(0.58, 0.76)], start=30, end=150, fill=255, width=int(round(0.035 * P.scale)))


# Marea, sea creature of Neptune (0.14): the round head; the coral crown and the fins at her ears; the eyes and the smile.
def marea_1(d, P):
    circle(d, P, 0.5, 0.58, 0.31)


def marea_2(d, P):
    d.polygon([P(0.42, 0.32), P(0.5, 0.0), P(0.58, 0.32)], fill=255)
    d.polygon([P(0.29, 0.38), P(0.27, 0.07), P(0.43, 0.32)], fill=255)
    d.polygon([P(0.71, 0.38), P(0.73, 0.07), P(0.57, 0.32)], fill=255)
    d.polygon([P(0.23, 0.5), P(0.0, 0.42), P(0.21, 0.72)], fill=255)
    d.polygon([P(0.77, 0.5), P(1.0, 0.42), P(0.79, 0.72)], fill=255)


def marea_3(d, P):
    ellipse(d, P, 0.38, 0.57, 0.065, 0.085)
    ellipse(d, P, 0.62, 0.57, 0.065, 0.085)
    d.arc([P(0.39, 0.6), P(0.61, 0.8)], start=25, end=155, fill=255, width=int(round(0.045 * P.scale)))


# Rotolo, ball of ice of Uranus (0.13): the round body; the spikes and the brows; the eyes and the grin.
def rotolo_1(d, P):
    circle(d, P, 0.5, 0.56, 0.38)


def rotolo_2(d, P):
    d.polygon([P(0.4, 0.22), P(0.5, 0.0), P(0.6, 0.22)], fill=255)
    d.polygon([P(0.19, 0.36), P(0.1, 0.09), P(0.35, 0.24)], fill=255)
    d.polygon([P(0.81, 0.36), P(0.9, 0.09), P(0.65, 0.24)], fill=255)
    stroke(d, P, [(0.24, 0.42), (0.44, 0.48)], 0.075)
    stroke(d, P, [(0.76, 0.42), (0.56, 0.48)], 0.075)


def rotolo_3(d, P):
    ellipse(d, P, 0.37, 0.58, 0.06, 0.075)
    ellipse(d, P, 0.63, 0.58, 0.06, 0.075)
    d.arc([P(0.34, 0.56), P(0.66, 0.84)], start=25, end=155, fill=255, width=int(round(0.055 * P.scale)))


FACE_LAYERS = [astro_1, astro_2, astro_3, mochi_1, mochi_2, mochi_3, marzio_1, marzio_2, marzio_3, zolfo_1, zolfo_2, zolfo_3,
               lesto_1, lesto_2, lesto_3, nembo_1, nembo_2, nembo_3,
               anello_1, anello_2, anello_3, rotolo_1, rotolo_2, rotolo_3, marea_1, marea_2, marea_3]

# 5-pointed star (as in the mockups: box 24).
STAR = [(12, 2.6), (14.9, 8.6), (21.5, 9.5), (16.7, 14.1), (17.9, 20.6), (12, 17.4), (6.1, 20.6), (7.3, 14.1), (2.5, 9.5), (9.1, 8.6)]


def g_star(d, P):
    d.polygon([P(x / 24.0, y / 24.0) for x, y in STAR], fill=255)


def g_star_o(d, P):
    stroke(d, P, [(x / 24.0, y / 24.0) for x, y in STAR + STAR[:1]], 2.0 / 24.0)


def g_chev_r(d, P):     # box 8 x 12
    q = [(2 / 8, 2 / 12), (6 / 8, 6 / 12), (2 / 8, 10 / 12)]
    stroke(d, P, q, 2.0 / 8.0)


def g_chev_l(d, P):
    q = [(6 / 8, 2 / 12), (2 / 8, 6 / 12), (6 / 8, 10 / 12)]
    stroke(d, P, q, 2.0 / 8.0)


def g_tri_r(d, P):      # small filled triangle (box 8 x 10)
    d.polygon([P(0.1, 0.05), P(0.95, 0.5), P(0.1, 0.95)], fill=255)


def g_tri_u(d, P):
    d.polygon([P(0.05, 0.9), P(0.5, 0.1), P(0.95, 0.9)], fill=255)


def g_tri_d(d, P):
    d.polygon([P(0.05, 0.1), P(0.5, 0.9), P(0.95, 0.1)], fill=255)


# Network (0.5.4, box 18 x 14): three arcs and the dot.
def g_wifi(d, P):
    for r in (11.5, 7.6, 3.8):
        pts = []
        for i in range(25):
            a = (225.0 + 90.0 * i / 24.0) * pi / 180.0
            pts.append(((9.0 + r * cos(a)) / 18.0, (13.0 + r * sin(a)) / 14.0))
        stroke(d, P, pts, 2.0 / 14.0)
    circle(d, P, 9.0 / 18.0, 12.2 / 14.0, 1.7 / 18.0)


# Arrow towards an off-screen teammate (0.5.4, box 20): points towards k * 45 degrees
# (0 right, 2 down, 4 left, 6 up).
def g_arrow(k):
    def f(d, P):
        a = k * pi / 4.0
        c, s = cos(a), sin(a)
        pts = [(0.46, 0.0), (-0.34, 0.37), (-0.14, 0.0), (-0.34, -0.37)]
        d.polygon([P(0.5 + x * c - y * s, 0.5 + x * s + y * c) for x, y in pts], fill=255)
    return f


# Crate power-ups (0.5.4, box 14): >> VELOCITA', flame FURIA, shield INVINCIBILE, lightning CARICA
# (as on the game's coins, see build_powers in models.cpp).
def g_power(k):
    def f(d, P):
        if k == 0:
            for j in range(2):
                x = 0.16 + 0.36 * j
                stroke(d, P, [(x, 0.16), (x + 0.3, 0.5), (x, 0.84)], 0.17)
        elif k == 1:
            d.polygon([P(0.5, 0.02), P(0.78, 0.42), P(0.86, 0.66), P(0.74, 0.88), P(0.5, 0.98), P(0.26, 0.88), P(0.14, 0.66), P(0.22, 0.42)],
                      fill=255)
        elif k == 2:
            d.polygon([P(0.12, 0.08), P(0.88, 0.08), P(0.88, 0.5), P(0.7, 0.78), P(0.5, 0.96), P(0.3, 0.78), P(0.12, 0.5)], fill=255)
        else:
            d.polygon([P(0.64, 0.02), P(0.2, 0.56), P(0.47, 0.56), P(0.34, 0.98), P(0.82, 0.4), P(0.54, 0.4)], fill=255)
    return f


# The Earth (box 26): sea, lands, thin ring.
def earth_sea(d, P):
    circle(d, P, 0.5, 0.5, 11.0 / 26.0)


def earth_land(d, P):
    k = 1.0 / 26.0
    d.polygon([P(a * k, b * k) for a, b in [(7, 9.5), (9, 7.5), (12, 7.6), (13.2, 9), (12.4, 11.2), (14.2, 13.5), (13.6, 16.4),
                                           (11.4, 17.3), (10.4, 15.6), (8.6, 14.8), (6.4, 13.6), (5.9, 11.4)]], fill=255)
    d.polygon([P(a * k, b * k) for a, b in [(15.2, 6.2), (18.2, 6.8), (20.2, 9.2), (18.4, 9.8), (16.4, 10.2), (15.0, 8.4)]], fill=255)
    d.polygon([P(a * k, b * k) for a, b in [(17.0, 15.0), (19.6, 14.4), (19.0, 17.6), (17.2, 18.2)]], fill=255)


def earth_ring(d, P):
    w = int(round(1.2 / 26.0 * P.scale))
    r = 12.0 / 26.0
    d.ellipse([P(0.5 - r, 0.5 - r), P(0.5 + r, 0.5 + r)], outline=255, width=w)


# Planets (box 16; Saturn 20 x 16).
def pl_body(d, P):
    circle(d, P, 0.5, 0.5, 6.5 / 16.0)


def pl_craters(d, P):
    circle(d, P, 6.0 / 16, 6.5 / 16, 1.4 / 16)
    circle(d, P, 10.0 / 16, 10.0 / 16, 1.0 / 16)


def pl_spot(d, P):
    circle(d, P, 9.5 / 16, 6.0 / 16, 1.2 / 16)


def pl_streak(d, P):
    pts = []
    for i in range(17):
        t = i / 16.0          # curve from (3, 9.5) to (13, 9): quadratic with control point (8, 11)
        x = (1 - t) ** 2 * 3 + 2 * (1 - t) * t * 8 + t * t * 13
        y = (1 - t) ** 2 * 9.5 + 2 * (1 - t) * t * 11.2 + t * t * 9
        pts.append((x / 16.0, y / 16.0))
    stroke(d, P, pts, 1.4 / 16.0)


def pl_bands(d, P):
    w = int(round(1.4 / 16.0 * P.scale))
    for y, x0, x1 in ((6.5, 2.0, 14.0), (10.0, 1.8, 14.2)):
        d.line([P(x0 / 16, y / 16), P(x1 / 16, y / 16)], fill=255, width=w)


def sat_body(d, P):     # box 20 x 16
    ellipse(d, P, 0.5, 0.5, 5.2 / 20.0, 5.2 / 16.0)


def sat_ring(d, P):
    w = 1.4
    for k in range(-2, 3):          # ring: ellipse of thickness w (several ellipses close together)
        o = w * k / 4.0
        rx, ry = (9.0 + o) / 20.0, (2.6 + o) / 16.0
        d.ellipse([P(0.5 - rx, 8.5 / 16 - ry), P(0.5 + rx, 8.5 / 16 + ry)], outline=255, width=max(1, int(round(w / 4.0 / 16.0 * P.h))))


# --- the nine planets and the lock (0.6) ---------------------------------------------------------
# For the map menu: every planet as a small badge (box 26, the size of the Earth above, which stays
# as it is) and, from the Moon on, as a big drawing. A planet is a few layers of one flat colour
# each, which ui.cpp draws one over the other (planet_badge, planet_big). A layer is painted in the
# planet's own coordinates: centre (0, 0), limb at distance 1, y down. What lies on the globe is cut
# at the limb, a little inside it, so that the feathered edge of the disc below does not get thicker.


class Globe:
    def __init__(self, P, cx, cy, px, small):
        # cx, cy: centre in pixels of the box; px: radius in pixels; small: the badge (fewer details)
        self.P, self.small, self.px = P, small, px
        self.s = P.w / (P.w_px * 1.0)           # big-image pixels per pixel
        self.cx, self.cy = cx * self.s, cy * self.s

    def pt(self, x, y):
        return (self.cx + x * self.px * self.s, self.cy + y * self.px * self.s)

    def poly(self, d, pts, fill=255):
        d.polygon([self.pt(x, y) for x, y in pts], fill=fill)

    def oval(self, d, x, y, rx, ry, rot=0.0, fill=255):
        a = rot * pi / 180.0
        self.poly(d, [(x + rx * cos(t) * cos(a) - ry * sin(t) * sin(a), y + rx * cos(t) * sin(a) + ry * sin(t) * cos(a))
                      for t in (2.0 * pi * k / 128 for k in range(128))], fill)

    def line(self, d, pts, w, fill=255):
        # Polyline of width w (in radii) with round ends and joints.
        q = [self.pt(x, y) for x, y in pts]
        width = max(1, int(round(w * self.px * self.s)))
        d.line(q, fill=fill, width=width, joint="curve")
        for x, y in (q[0], q[-1]):
            d.ellipse([x - width / 2.0, y - width / 2.0, x + width / 2.0, y + width / 2.0], fill=fill)

    def blob(self, d, pts, fill=255):
        # Closed smooth outline through the points (Catmull-Rom).
        n, out = len(pts), []
        for i in range(n):
            p0, p1, p2, p3 = pts[i - 1], pts[i], pts[(i + 1) % n], pts[(i + 2) % n]
            for k in range(10):
                t = k / 10.0
                out.append(tuple(0.5 * (2 * p1[c] + (p2[c] - p0[c]) * t + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * t * t +
                                        (3 * p1[c] - p0[c] - 3 * p2[c] + p3[c]) * t ** 3) for c in (0, 1)))
        self.poly(d, out, fill)

    def band(self, d, y0, t, amp=0.0, freq=4.0, ph=0.0, rot=0.0, x0=-1.2, x1=1.2, fill=255):
        # Belt across the globe: centre line y0 + amp sin(freq x + ph), t thick (tapered to a point
        # at x0 and x1 when they are inside the globe), turned by rot degrees around the centre.
        a, n = rot * pi / 180.0, 64
        top, bot = [], []
        for k in range(n + 1):
            x = x0 + (x1 - x0) * k / n
            u = k / float(n)
            th = t * (min(1.0, 6.0 * u, 6.0 * (1.0 - u)) if (x0 > -1.0 or x1 < 1.0) else 1.0)
            y = y0 + amp * sin(freq * x + ph)
            top.append((x, y - th / 2.0))
            bot.append((x, y + th / 2.0))
        self.poly(d, [(x * cos(a) - y * sin(a), x * sin(a) + y * cos(a)) for x, y in top + bot[::-1]], fill)

    def on_globe(self, paint, inset=0.7):
        # What paint draws, kept only inside the limb (inset pixels inside it), added to the layer.
        tmp = Image.new("L", self.P.img.size, 0)
        paint(ImageDraw.Draw(tmp))
        mask = Image.new("L", self.P.img.size, 0)
        r = (self.px - inset) * self.s
        ImageDraw.Draw(mask).ellipse([self.cx - r, self.cy - r, self.cx + r, self.cy + r], fill=255)
        self.P.img.paste(ImageChops.lighter(self.P.img, ImageChops.multiply(tmp, mask)))


def crescents(g, d, spots, k=0.3):
    # The lit inner wall of each crater (x, y, r): a crescent on its lower right.
    for x, y, r in spots:
        g.oval(d, x, y, r, r)
        g.oval(d, x - k * r, y - k * r, r, r, 0.0, 0)


LUNA_CRATERS = [(-0.36, -0.24, 0.27), (0.36, 0.32, 0.21), (0.38, -0.46, 0.13), (-0.14, 0.56, 0.12), (-0.66, 0.34, 0.09),
                (0.02, -0.74, 0.08), (0.72, -0.04, 0.07), (0.06, 0.08, 0.06)]
MERC_CRATERS = [(0.16, -0.14, 0.36), (-0.54, 0.34, 0.15), (0.46, 0.58, 0.13), (-0.42, -0.56, 0.11), (-0.1, 0.7, 0.08),
                (0.74, -0.42, 0.07), (-0.76, -0.12, 0.07)]


def pl_disc(g, d):
    g.oval(d, 0, 0, 1, 1)


def pl_shade(g, d):       # the night side: a crescent on the lower right (drawn dark, see-through)
    g.oval(d, 0, 0, 1, 1)
    g.oval(d, -0.24, -0.24, 1.02, 1.02, 0.0, 0)


def pl_light(g, d):       # cartoon highlight on the upper left
    g.oval(d, -0.46, -0.5, 0.2, 0.085, -42.0)
    g.oval(d, -0.7, -0.2, 0.05, 0.05)


def luna_a(g, d):         # the Moon: grey, with craters
    g.on_globe(lambda t: [g.oval(t, x, y, r, r) for x, y, r in (LUNA_CRATERS[:3] if g.small else LUNA_CRATERS)])


def luna_b(g, d):
    g.on_globe(lambda t: crescents(g, t, LUNA_CRATERS[:5]))


def marte_a(g, d):        # Mars: red-orange, the dark lands
    def paint(t):
        g.blob(t, [(-1.1, 0.02), (-0.62, -0.16), (-0.26, -0.04), (0.02, -0.26), (0.34, -0.14), (0.46, 0.1), (0.2, 0.32),
                   (-0.1, 0.26), (-0.36, 0.44), (-0.72, 0.36), (-1.1, 0.5)])
        g.oval(t, 0.56, 0.52, 0.2, 0.1, -22.0)
        if not g.small:
            g.oval(t, 0.2, -0.56, 0.17, 0.07, 14.0)
            g.oval(t, -0.52, -0.5, 0.09, 0.05, -10.0)
    g.on_globe(paint)


def marte_b(g, d):        # the polar caps
    def paint(t):
        g.poly(t, [(-1.1, -1.1)] + [(x / 10.0, -0.74 + 0.045 * sin(x * 0.9)) for x in range(-11, 12)] + [(1.1, -1.1)])
        if not g.small:
            g.poly(t, [(-1.1, 1.1)] + [(x / 10.0, 0.9 - 0.03 * sin(x * 1.1)) for x in range(-11, 12)] + [(1.1, 1.1)])
    g.on_globe(paint)


def venere_a(g, d):       # Venus: cream yellow, the pale swirls of the clouds
    def paint(t):
        g.band(t, -0.52, 0.2, 0.07, 3.2, 0.4, -16.0)
        g.band(t, 0.02, 0.24, 0.08, 2.8, 1.9, -16.0)
        if not g.small:
            g.band(t, 0.56, 0.17, 0.06, 3.4, 3.4, -16.0)
    g.on_globe(paint)


def venere_b(g, d):       # ...and the darker ones
    def paint(t):
        g.band(t, -0.26, 0.1 if not g.small else 0.14, 0.07, 3.0, 1.2, -16.0)
        g.band(t, 0.32, 0.11 if not g.small else 0.15, 0.08, 3.0, 2.8, -16.0)
        if not g.small:
            g.band(t, 0.8, 0.08, 0.05, 3.4, 0.2, -16.0)
            g.band(t, -0.8, 0.07, 0.05, 3.4, 2.2, -16.0)
    g.on_globe(paint)


def merc_a(g, d):         # Mercury: grey-brown, a great basin and small craters
    g.on_globe(lambda t: [g.oval(t, x, y, r, r) for x, y, r in (MERC_CRATERS[:3] if g.small else MERC_CRATERS)])


def merc_b(g, d):
    def paint(t):
        crescents(g, t, MERC_CRATERS[:4])
        x, y, r = MERC_CRATERS[0]
        g.oval(t, x, y, r * 0.52, r * 0.52)           # the inner ring of the basin
        g.oval(t, x, y, r * 0.36, r * 0.36, 0.0, 0)
    g.on_globe(paint)


def giove_a(g, d):        # Jupiter: the dark belts
    def paint(t):
        g.band(t, -0.36, 0.17 if not g.small else 0.2, 0.02, 6.0, 0.0)
        g.band(t, 0.2, 0.2 if not g.small else 0.22, 0.02, 5.0, 1.0)
        if not g.small:
            g.band(t, -0.74, 0.1, 0.015, 6.0, 2.0)
            g.band(t, 0.66, 0.11, 0.015, 6.0, 3.0)
    g.on_globe(paint)


def giove_b(g, d):        # ...the pale zone on the equator and around the spot
    def paint(t):
        g.band(t, -0.08, 0.1, 0.015, 5.0, 0.5)
        g.oval(t, 0.36, 0.36, 0.3, 0.2)
    g.on_globe(paint)


def giove_c(g, d):        # ...and the Great Red Spot
    g.on_globe(lambda t: g.oval(t, 0.36, 0.36, 0.22, 0.135))


def nettuno_a(g, d):      # Neptune: deep blue, the dark spot
    def paint(t):
        g.oval(t, -0.28, -0.14, 0.27, 0.16, -8.0)
        if not g.small:
            g.oval(t, 0.42, 0.52, 0.12, 0.07, -8.0)
    g.on_globe(paint)


def nettuno_b(g, d):      # ...and the bright streaks of cloud
    def paint(t):
        g.band(t, -0.44, 0.07 if not g.small else 0.12, 0.03, 4.0, 0.0, -8.0, -0.2, 0.62)
        g.band(t, 0.2, 0.08 if not g.small else 0.13, 0.04, 3.5, 1.0, -8.0, -0.7, 0.5)
        if not g.small:
            g.band(t, 0.62, 0.06, 0.03, 4.0, 2.0, -8.0, -0.25, 0.4)
            g.oval(t, -0.02, -0.02, 0.09, 0.035, -8.0)
    g.on_globe(paint)


def sat_bands(g, d):      # Saturn: two soft belts
    def paint(t):
        g.band(t, -0.3, 0.2, 0.0, 1.0, 0.0, SAT_TILT)
        if not g.small:
            g.band(t, 0.52, 0.14, 0.0, 1.0, 0.0, SAT_TILT)
            g.band(t, -0.72, 0.1, 0.0, 1.0, 0.0, SAT_TILT)
    g.on_globe(paint)


# Rings: ellipses around the planet's centre, in radii of the planet, turned by tilt degrees. front:
# only the half that passes in front of the globe (drawn again after the globe), cut just beyond the limb.
SAT_TILT, URA_TILT = -14.0, 68.0


def ring_layer(tilt, bands, flat, front, stroke=0.0):
    def f(g, d):
        tmp = Image.new("L", g.P.img.size, 0)
        t = ImageDraw.Draw(tmp)
        a = tilt * pi / 180.0
        for r0, r1 in reversed(bands):            # from radius r0 to r1 along the long axis, the outer one first
            if stroke > 0.0:                      # a thin ring: the same width all around
                rm = 0.5 * (r0 + r1)
                pts = [(rm * cos(u), rm * flat * sin(u)) for u in (2.0 * pi * k / 96 for k in range(97))]
                g.line(t, [(x * cos(a) - y * sin(a), x * sin(a) + y * cos(a)) for x, y in pts], stroke)
            else:
                g.oval(t, 0, 0, r1, r1 * flat, tilt)
                g.oval(t, 0, 0, r0, r0 * flat, tilt, 0)
        if front:
            keep = Image.new("L", g.P.img.size, 0)
            box = [(-1.07, 0.0), (1.07, 0.0), (1.07, 3.0), (-1.07, 3.0)]
            g.poly(ImageDraw.Draw(keep), [(x * cos(a) - y * sin(a), x * sin(a) + y * cos(a)) for x, y in box])
            tmp = ImageChops.multiply(tmp, keep)
        g.P.img.paste(ImageChops.lighter(g.P.img, tmp))
    return f


SAT_RINGS = [(1.22, 1.5), (1.6, 1.98)]
SAT_RINGS_SMALL = [(1.24, 1.8)]
URA_RINGS = [(1.5, 1.62)]


def ura_band(g, d):       # Uranus: a paler belt, lying along its tilted rings' plane
    g.on_globe(lambda t: g.band(t, 0.05, 0.3 if not g.small else 0.4, 0.0, 1.0, 0.0, URA_TILT))


def planet_icon(fn, w, h, cx, cy, px, small):
    # A layer in a box w x h, the planet's centre at (cx, cy) pixels and its radius px pixels.
    def f(d, P):
        P.w_px = w
        fn(Globe(P, cx, cy, px, small), d)
    return f


# Lock (closed planet, hero still to unlock): shackle and body; the big one with the keyhole.
def g_lock(keyhole):
    def f(d, P):
        w = int(round(0.15 * P.w))
        d.arc([P(0.24, 0.06), P(0.76, 0.74)], start=180, end=360, fill=255, width=w)
        d.line([P(0.24, 0.4)[0] + w / 2.0 - 0.5, P(0, 0.4)[1], P(0.24, 0.4)[0] + w / 2.0 - 0.5, P(0, 0.56)[1]], fill=255, width=w)
        d.line([P(0.76, 0.4)[0] - w / 2.0 + 0.5, P(0, 0.4)[1], P(0.76, 0.4)[0] - w / 2.0 + 0.5, P(0, 0.56)[1]], fill=255, width=w)
        d.rounded_rectangle([P(0.08, 0.46), P(0.92, 0.98)], radius=0.14 * P.w, fill=255)
        if keyhole:
            circle(d, P, 0.5, 0.66, 0.085, 0)
            d.polygon([P(0.46, 0.68), P(0.54, 0.68), P(0.565, 0.86), P(0.435, 0.86)], fill=0)
    return f


# Small badges (PS_*: box 26, radius 11 like the Earth's sea; Saturn and Uranus smaller, with the
# rings inside the same circle) and big drawings (PB_*: radius 50 in a box of 104; Saturn 36 and
# Uranus 38, with their rings in a box of their own). In the game every layer is placed from the
# planet's centre (see build): hud_icon(h, HI_PB_DISC, cx, cy, colour).
def planet_icons():
    out = []
    for pre, box, px, sat, ura, small in (("PS", 26, 11.0, 5.8, 6.4, True), ("PB", 104, 50.0, 36.0, 38.0, False)):
        c = box / 2.0
        for name, fn in (("DISC", pl_disc), ("LUNA_A", luna_a), ("LUNA_B", luna_b), ("MARTE_A", marte_a), ("MARTE_B", marte_b),
                         ("VENERE_A", venere_a), ("VENERE_B", venere_b), ("MERC_A", merc_a), ("MERC_B", merc_b),
                         ("GIOVE_A", giove_a), ("GIOVE_B", giove_b), ("GIOVE_C", giove_c), ("NETT_A", nettuno_a), ("NETT_B", nettuno_b)):
            if small and name in ("LUNA_B", "MERC_B", "GIOVE_B"):
                continue                              # too fine for the badge
            out.append(("%s_%s" % (pre, name), planet_icon(fn, box, box, c, c, px, small), box, box))
        if not small:
            out += [("PB_SHADE", planet_icon(pl_shade, box, box, c, c, px, small), box, box),
                    ("PB_LIGHT", planet_icon(pl_light, box, box, c, c, px, small), box, box)]
        # Saturn and Uranus: globe layers in the common box (small) or in a box that fits them (big);
        # Uranus's ring is a thin line, the same width all around.
        for key, r, bands_fn, tilt, rings, flat, stroke in (
                ("SAT", sat, sat_bands, SAT_TILT, SAT_RINGS_SMALL if small else SAT_RINGS, 0.3, 0.0),
                ("URA", ura, ura_band, URA_TILT, URA_RINGS, 0.3, 0.2 if small else 0.075)):
            gb = box if small else int(2 * r + 4)
            gc = gb / 2.0
            out += [("%s_%s_DISC" % (pre, key), planet_icon(pl_disc, gb, gb, gc, gc, r, small), gb, gb),
                    ("%s_%s_BAND" % (pre, key), planet_icon(bands_fn, gb, gb, gc, gc, r, small), gb, gb)]
            if not small:
                out.append(("%s_%s_SHADE" % (pre, key), planet_icon(pl_shade, gb, gb, gc, gc, r, small), gb, gb))
            # Box of the rings: the turned ellipse of the outer edge, plus two pixels around.
            a, ro = tilt * pi / 180.0, (rings[-1][1] + stroke) * r
            rw = box if small else 2 * int(((ro * cos(a)) ** 2 + (ro * flat * sin(a)) ** 2) ** 0.5 + 3)
            rh = box if small else 2 * int(((ro * sin(a)) ** 2 + (ro * flat * cos(a)) ** 2) ** 0.5 + 3)
            for suffix, front in (("RING", False), ("RING_F", True)):
                layer = planet_icon(ring_layer(tilt, rings, flat, front, stroke), rw, rh, rw / 2.0, rh / 2.0, r, small)
                out.append(("%s_%s_%s" % (pre, key, suffix), layer, rw, rh))
    return out


PLANET_ICONS = planet_icons()
PLANET_NAMES = set(name for name, _fn, _w, _h in PLANET_ICONS)

# name, function, width, height
ICONS = [("HEART", g_heart, 12, 12), ("HEART_EMPTY", g_heart_empty, 12, 12), ("CROSS30", g_cross, 30, 30),
         ("STAR15", g_star, 15, 15), ("STAR16", g_star, 16, 16), ("STAR16O", g_star_o, 16, 16),
         ("STAR22", g_star, 22, 22), ("STAR26", g_star, 26, 26), ("STAR30", g_star, 30, 30), ("STAR34", g_star, 34, 34),
         ("CHEV_R", g_chev_r, 8, 12), ("CHEV_L", g_chev_l, 8, 12),
         ("TRI_R", g_tri_r, 8, 10), ("TRI_U", g_tri_u, 10, 8), ("TRI_D", g_tri_d, 10, 8),
         ("EARTH_SEA", earth_sea, 26, 26), ("EARTH_LAND", earth_land, 26, 26), ("EARTH_RING", earth_ring, 26, 26),
         ("PL_BODY", pl_body, 15, 15), ("PL_CRATERS", pl_craters, 15, 15), ("PL_SPOT", pl_spot, 15, 15),
         ("PL_STREAK", pl_streak, 15, 15), ("PL_BANDS", pl_bands, 15, 15), ("SAT_BODY", sat_body, 19, 15), ("SAT_RING", sat_ring, 19, 15),
         ("WIFI", g_wifi, 18, 14)]
ICONS += [("ARW%d" % k, g_arrow(k), 20, 20) for k in range(8)]
ICONS += [("PW%d" % k, g_power(k), 14, 14) for k in range(4)]
ICONS += PLANET_ICONS
ICONS += [("LOCK14", g_lock(False), 12, 14), ("LOCK24", g_lock(True), 20, 24)]
for px in (20, 24, 30, 40):
    for k, fn in enumerate(FACE_LAYERS):
        ICONS.append(("FACE%d_%d" % (px, k), fn, px, px))


def draw(fn, w, h):
    big = Image.new("L", (w * SS, h * SS), 0)
    P = Mapper(w * SS, h * SS)
    P.img = big            # for the drawings that compose their layers (the planets)
    fn(ImageDraw.Draw(big), P)
    return big.resize((w, h), Image.BOX)



# --- Latin glyphs -------------------------------------------------------------------------------


def render_face(name, weight, size, chars):
    font = ImageFont.truetype(FONT[weight], size, layout_engine=ImageFont.Layout.BASIC)
    glyphs = []
    for ch in chars:
        adv = font.getlength(ch)
        if ch == " ":
            glyphs.append((ch, None, 0, 0, adv))
            continue
        mask, off = font.getmask2(ch, mode="L", anchor="ls")
        img = Image.frombytes("L", mask.size, bytes(mask)) if mask.size[0] and mask.size[1] else None
        if img is not None:
            bb = img.getbbox()
            if bb is None:
                img = None
            else:
                img = img.crop(bb)
                off = (off[0] + bb[0], off[1] + bb[1])
        glyphs.append((ch, img, off[0] if img else 0, off[1] if img else 0, adv))
    # Kerning: how much the width of a pair changes compared to the two glyphs on their own.
    kfont = ImageFont.truetype(FONT[weight], size, layout_engine=ImageFont.Layout.RAQM)
    single = {ch: kfont.getlength(ch) for ch in chars}
    kern = []
    letters = [c for c in chars if c != " "]
    for a in letters:
        for b in letters:
            k = kfont.getlength(a + b) - single[a] - single[b]
            q = int(round(k * 16))
            if abs(q) >= 4:          # below a quarter of a pixel it is not visible
                kern.append((slot(a), slot(b), q))
    asc = int(round(size * 0.992))
    desc = int(round(size * 0.308))
    return dict(name=name, weight=weight, size=size, glyphs=glyphs, kern=kern, asc=asc, desc=desc)


# --- language texts -------------------------------------------------------------------------------


def hud_upper(s):
    # like hud_upper in hud.cpp: a-z and the Latin-1 lowercase letters (except the division sign)
    out = []
    for c in s:
        o = ord(c)
        if "a" <= c <= "z" or (0xE0 <= o <= 0xFE and o != 0xF7):
            c = chr(o - 32)
        out.append(c)
    return "".join(out)


def gather():
    """For each (script, script face) the glyphs (Chinese, Japanese) or the words (Hindi) that are
    needed; and the problems: characters that no face can draw."""
    texts, errors = make_lang.parse()
    if errors:
        for where, msg in errors:
            sys.stderr.write("%s: %s\n" % (where, msg) if where else "make_font: %s\n" % msg)
        sys.exit("make_font: i testi di lang/*.txt hanno errori (python3 tools/make_lang.py)")
    for t in texts:                   # the %d become digits (the %s are other texts of the table)
        for l in t.t:
            t.t[l] = make_lang.CONV.sub(lambda m: "%" if m.group(6) == "%" else ("" if m.group(6) == "s" else "0"), t.t[l])
    problems = []
    for t in texts:
        for l in ("it", "en", "es", "pt"):
            s = t.t[l]
            bad = sorted(set(c for c in s if c not in FULL))
            if bad:
                problems.append("%s %r: caratteri senza disegno %r" % (l, s[:40], "".join(bad)))
            if any(f.startswith("@T") for f in t.faces):
                bad = sorted(set(c for c in hud_upper(s) if c not in TITLE))
                if bad:
                    problems.append("%s %r (titolo): caratteri senza disegno nei titoli %r" % (l, s[:40], "".join(bad)))
    need = {}
    for script in SCRIPTS:
        lang = SCRIPT_LANG[script]
        for t in texts:
            s = t.t[lang]
            bad = sorted(set(c for c in s if c not in FULL and not (is_deva(c) if script == "DEVA" else is_cjk(c))))
            if bad:
                problems.append("%s %r: caratteri senza disegno %r" % (lang, s[:40], "".join(bad)))
            if any(f.startswith("@T") for f in t.faces):
                bad = sorted(set(c for c in s if c in FULL and hud_upper(c) not in TITLE))
                if bad:
                    problems.append("%s %r (titolo): caratteri senza disegno nei titoli %r" % (lang, s[:40], "".join(bad)))
        for name, _w, _pc, _pd, flag, _glow in SCRIPT_FACES:
            items = set()
            srcs = [t.t[lang] for t in texts if flag is None or flag in t.faces]
            if name in ("S13", "S16"):
                srcs.append(LANG_NAMES[script])
            for s in srcs:
                if script == "DEVA":
                    items |= set(DEVA_WORD.findall(s))
                else:
                    items |= set(c for c in s if is_cjk(c))
            need[(script, name)] = sorted(items)
    return need, problems


# --- Chinese and Japanese -----------------------------------------------------------------------

LOAD = None


def ft_load_flags():
    import freetype
    return freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_LIGHT


def ft_image(face):
    """The glyph just loaded in face: cropped image and offset (or None)."""
    g = face.glyph
    bm = g.bitmap
    w, h, pitch = bm.width, bm.rows, bm.pitch
    if w == 0 or h == 0:
        return None, 0, 0
    buf = bytes(bm.buffer)
    img = Image.frombytes("L", (w, h), b"".join(buf[y * pitch:y * pitch + w] for y in range(h)))
    bb = img.getbbox()
    if bb is None:
        return None, 0, 0
    return img.crop(bb), g.bitmap_left + bb[0], -g.bitmap_top + bb[1]


def render_cjk(script, weight, px, chars):
    import freetype
    path = CJK_FONT[weight]
    if not os.path.exists(path):
        sys.exit("make_font: manca %s (pacchetto fonts-noto-cjk, oppure PUPAZZI_NOTO_CJK=<cartella>)" % path)
    face = freetype.Face(path, index=CJK_INDEX[script])
    face.set_pixel_sizes(0, px)
    out = []
    for ch in chars:
        if face.get_char_index(ord(ch)) == 0:
            sys.exit("make_font: %r non c'e' in %s (%s)" % (ch, path, script))
        face.load_char(ch, ft_load_flags())
        img, ox, oy = ft_image(face)
        out.append((ord(ch), img, ox, oy, face.glyph.advance.x / 64.0))
    return out


# --- Hindi ----------------------------------------------------------------------------------------


def render_deva(weight, px, words, nominal):
    """Words shaped with HarfBuzz: ([(hash, bytes, pieces, advance)], [pieces to draw]).
    A piece: (glyph, quarter pixel) -> image; in the word (piece, dx, dy) in whole pixels."""
    import freetype
    import uharfbuzz as hb
    path = DEVA_FONT[weight]
    hbfont = hb.Font(hb.Face(hb.Blob.from_file_path(path)))
    hbfont.scale = (px * 64, px * 64)
    face = freetype.Face(path)
    face.set_pixel_sizes(0, px)
    pieces = {}                       # (gid, frac) -> (img, ox, oy)

    def piece(gid, frac):
        key = (gid, frac)
        if key not in pieces:
            face.set_transform(freetype.Matrix(0x10000, 0, 0, 0x10000), freetype.Vector(int(round(frac * 64)), 0))
            face.load_glyph(gid, ft_load_flags())
            pieces[key] = ft_image(face)
            face.set_transform(freetype.Matrix(0x10000, 0, 0, 0x10000), freetype.Vector(0, 0))
        return key

    out = []
    for w in words:
        buf = hb.Buffer()
        buf.add_str(w)
        buf.direction = "ltr"
        buf.script = "Deva"
        buf.language = "hi"
        hb.shape(hbfont, buf, {})
        pen = 0
        run = []
        for info, pos in zip(buf.glyph_infos, buf.glyph_positions):
            if info.codepoint == 0:
                sys.exit("make_font: in Poppins manca un glifo della parola %r" % w)
            x = (pen + pos.x_offset) / 64.0
            q = round(x * 4) / 4.0
            ix = int(q // 1)
            frac = q - ix
            dy = int(round(-pos.y_offset / 64.0))
            k = piece(info.codepoint, frac)
            if pieces[k][0] is not None:
                run.append((k, ix, dy))
            pen += pos.x_advance
        b = w.encode("utf-8")
        out.append((fnv(b), len(b), run, pen / 64.0))
    # Single letters (words that are not there): the glyph of each code point, without shaping it.
    singles = []
    if nominal:
        cmap = sorted(c for c in range(0x900, 0x980) if face.get_char_index(c))
        for c in cmap:
            face.load_char(chr(c), ft_load_flags())
            img, ox, oy = ft_image(face)
            singles.append((c, img, ox, oy, face.glyph.linearHoriAdvance / 65536.0))
    return out, pieces, singles


# --- atlas -----------------------------------------------------------------------------------------


def pack(items):
    # items: (key, w, h). Shelves from the top, the tallest first: same layout at every run.
    order = sorted(range(len(items)), key=lambda i: (-items[i][2], -items[i][1], i))
    pos = [None] * len(items)
    x = y = shelf = 0
    for i in order:
        _, w, h = items[i]
        if x + w + 1 > ATLAS_W:
            y += shelf + 1
            x = shelf = 0
        pos[i] = (x + 1, y + 1)       # 1 empty pixel around: linear filtering never touches neighbors
        x += w + 1
        shelf = max(shelf, h)
    used = y + shelf + 2
    h = (used + ATLAS_STEP - 1) // ATLAS_STEP * ATLAS_STEP
    if h > ATLAS_MAX_H:
        sys.exit("make_font: l'atlante dei caratteri servirebbe alto %d righe, oltre il massimo di %d (ATLAS_MAX_H): "
                 "togliere caratteri o facce, oppure alzare il massimo dopo aver controllato memoria e texture "
                 "massima della GPU (glr.cpp)" % (used, ATLAS_MAX_H))
    return pos, used, h


# Kinds of item in the atlas, for the statistics: name and the refs kinds / scripts that belong to it.
def category(ref, sfaces):
    kind, a, _b = ref
    if kind == "g":
        return "facce latine"
    if kind in ("w", "sw"):
        return "aloni"
    if kind == "sg":
        return {"SC": "cinese", "JP": "giapponese", "DEVA": "hindi (pezzi delle parole)"}[sfaces[a]["script"]]
    return "disegni"


def usage(items, refs, sfaces, used_h, atlas_h):
    """How the rows of the atlas are used, by category: rows = area (with the 1-pixel gaps) / width,
    so they add up to a bit less than the rows used (the ends of the shelves stay empty)."""
    area, count = {}, {}
    for it, r in zip(items, refs):
        c = category(r, sfaces)
        area[c] = area.get(c, 0) + (it[1] + 1) * (it[2] + 1)
        count[c] = count.get(c, 0) + 1
    order = ["facce latine", "cinese", "giapponese", "hindi (pezzi delle parole)", "disegni", "aloni"]
    rows = ["%s %d (%.0f righe)" % (c, count[c], area[c] / ATLAS_W) for c in order if c in area]
    total = sum(area.values()) / ATLAS_W
    return ("make_font: atlante %d x %d, righe usate %d (%.0f di pixel, il resto e' fine scaffale): %s\n"
            % (ATLAS_W, atlas_h, used_h, total, ", ".join(rows)))


def nibbles(img):
    w, h = img.size
    px = img.load()
    out = bytearray()
    acc, n = 0, 0
    for y in range(h):
        for x in range(w):
            v = min(15, (px[x, y] + 8) // 17)
            if n == 0:
                acc = v
                n = 1
            else:
                out.append(acc | (v << 4))
                n = 0
    if n:
        out.append(acc)
    return out


def build():
    need, problems = gather()
    if problems:
        for p in problems:
            sys.stderr.write("make_font: %s\n" % p)
        sys.exit("make_font: %d testi con caratteri che non si sanno disegnare" % len(problems))
    faces = [dict(render_face(*f[:4]), glow=f[4], script=f[5]) for f in FACES]
    # Script faces: each one a list of glyphs (key, img, ox, oy, adv) and for Hindi the words.
    sfaces = []
    for script in SCRIPTS:
        for name, weight, pc, pd, flag, glow in SCRIPT_FACES:
            items = need[(script, name)]
            sf = dict(script=script, name=name, glow=glow, glyphs=[], words=[])
            if script == "DEVA":
                words, pieces, singles = render_deva(weight, pd, items, flag is None)
                keys = sorted(pieces)
                index = {k: i for i, k in enumerate(keys)}
                sf["glyphs"] = [(("g",) + k, pieces[k][0], pieces[k][1], pieces[k][2], 0.0) for k in keys]
                base = len(sf["glyphs"])
                sf["glyphs"] += [(c, img, ox, oy, adv) for c, img, ox, oy, adv in singles]
                sf["cps"] = [(c, base + i) for i, (c, _img, _ox, _oy, _adv) in enumerate(singles)]
                sf["words"] = [(h, n, [(index[k], dx, dy) for k, dx, dy in run], adv) for h, n, run, adv in words]
                seen = {}
                for h, n, _run, _adv in sf["words"]:
                    if (h, n) in seen:
                        sys.exit("make_font: due parole hindi con lo stesso hash: cambiare fnv")
                    seen[(h, n)] = 1
                sf["px"] = pd
            else:
                sf["glyphs"] = render_cjk(script, weight, pc, items)
                sf["cps"] = [(g[0], i) for i, g in enumerate(sf["glyphs"])]
                sf["px"] = pc
            sfaces.append(sf)
    # Drawings: (name, image, ox, oy). The planets' layers keep only the rectangle with something
    # in it and are placed from the centre of their box (ox, oy: where the rectangle starts from
    # there), so that layers with different boxes share the planet's centre; the others the whole
    # box, from its top-left corner.
    icons = []
    for name, fn, w, h in ICONS:
        img, ox, oy = draw(fn, w, h), 0, 0
        if name in PLANET_NAMES:
            bb = img.point(lambda v: 255 if v >= 9 else 0).getbbox()      # 9: the first value that is not 0 at 4 bits
            assert bb and w % 2 == 0 and h % 2 == 0, name
            img, ox, oy = img.crop(bb), bb[0] - w // 2, bb[1] - h // 2
        icons.append((name, img, ox, oy))
    items, refs = [], []
    for fi, f in enumerate(faces):
        for gi, (ch, img, ox, oy, adv) in enumerate(f["glyphs"]):
            if img is None:
                continue
            items.append(("g", img.size[0], img.size[1]))
            refs.append(("g", fi, gi))
            if f["glow"]:
                items.append(("w", img.size[0] + 2 * GLOW_PAD, img.size[1] + 2 * GLOW_PAD))
                refs.append(("w", fi, gi))
    for si, sf in enumerate(sfaces):
        for gi, (_k, img, ox, oy, adv) in enumerate(sf["glyphs"]):
            if img is None:
                continue
            items.append(("sg", img.size[0], img.size[1]))
            refs.append(("sg", si, gi))
            if sf["glow"]:
                items.append(("sw", img.size[0] + 2 * GLOW_PAD, img.size[1] + 2 * GLOW_PAD))
                refs.append(("sw", si, gi))
    for ii, (name, img, _ox, _oy) in enumerate(icons):
        items.append(("i", img.size[0], img.size[1]))
        refs.append(("i", ii, 0))
    items.append(("s", 8, 8))
    refs.append(("s", 0, 0))
    if items[-1] == ("s", 8, 8) and os.environ.get("PUPAZZI_ATLANTE_PIU"):
        # Test only: a taller atlas (PUPAZZI_ATLANTE_PIU=rows), to try heights that are not a power of two.
        extra = int(os.environ["PUPAZZI_ATLANTE_PIU"])
        items.append(("x", ATLAS_W - 2, extra - 1))
        refs.append(("x", 0, 0))
    pos, used_h, atlas_h = pack(items)
    return faces, sfaces, icons, refs, items, pos, used_h, atlas_h


def write_if_changed(path, text):
    old = open(path, encoding="utf-8").read() if os.path.exists(path) else None
    if old != text:
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)


def numbers(values, per=40):
    vals = list(values)
    return ["  " + ",".join(str(v) for v in vals[i:i + per]) + "," for i in range(0, len(vals), per)]


def main_header():
    faces, sfaces, icons, refs, items, pos, used_h, atlas_h = build()
    where = {refs[i]: pos[i] for i in range(len(refs))}
    data = bytearray()
    glyph_rows = []          # x, y, w, h, ox, oy, adv16, data, glow
    face_maps = []
    face_info = []
    kern_rows = []

    def add_glyphs(glyphs, gkey, wkey, idx_of, glow):
        first = len(glyph_rows)
        for gi, (_k, img, ox, oy, adv) in enumerate(glyphs):
            if img is None:
                glyph_rows.append([0, 0, 0, 0, 0, 0, int(round(adv * 16)), 0xFFFFFFFF, 0xFFFF])
                continue
            x, y = where[(gkey, idx_of, gi)]
            glyph_rows.append([x, y, img.size[0], img.size[1], ox, oy, int(round(adv * 16)), len(data), 0xFFFF])
            data.extend(nibbles(img))
        # Glows after the glyphs of the face: same size plus the margin, pixels computed by the game.
        if glow:
            for gi, (_k, img, ox, oy, adv) in enumerate(glyphs):
                if img is None:
                    continue
                src = first + gi
                x, y = where[(wkey, idx_of, gi)]
                widx = len(glyph_rows)
                glyph_rows.append([x, y, img.size[0] + 2 * GLOW_PAD, img.size[1] + 2 * GLOW_PAD, ox - GLOW_PAD, oy - GLOW_PAD,
                                   glyph_rows[src][6], 0xFFFFFFFF, src])
                glyph_rows[src][8] = widx
        return first

    for fi, f in enumerate(faces):
        first = add_glyphs(f["glyphs"], "g", "w", fi, f["glow"])
        m = [0xFFFF] * 256
        for gi, (ch, _img, _ox, _oy, _adv) in enumerate(f["glyphs"]):
            m[slot(ch)] = first + gi
        kfirst = len(kern_rows)
        kern_rows += sorted(f["kern"])
        face_maps.append(m)
        face_info.append((f["size"], f["asc"], f["desc"], kfirst, len(kern_rows) - kfirst, 1 if f["glow"] else 0))
    cp_rows, word_rows, run_rows, sface_rows = [], [], [], []
    for si, sf in enumerate(sfaces):
        first = add_glyphs(sf["glyphs"], "sg", "sw", si, sf["glow"])
        cps = sorted((c, first + g) for c, g in sf["cps"])
        words = sorted(sf["words"], key=lambda w: (w[0], w[1]))
        sface_rows.append((len(cp_rows), len(cps), len(word_rows), len(words)))
        cp_rows += cps
        for h, n, run, adv in words:
            word_rows.append((h, n, len(run_rows), len(run), int(round(adv * 16))))
            for gi, dx, dy in run:
                assert -32000 < dx < 32000 and -128 <= dy <= 127
                run_rows.append((first + gi, dx, dy))
    sf_index = {(sf["script"], sf["name"]): si for si, sf in enumerate(sfaces)}
    face_sf = []
    for f in faces:
        face_sf.append([sf_index[(s, f["script"])] if f["script"] else 255 for s in SCRIPTS])
    icon_first = len(glyph_rows)
    for ii, (name, img, ox, oy) in enumerate(icons):
        x, y = where[("i", ii, 0)]
        glyph_rows.append([x, y, img.size[0], img.size[1], ox, oy, img.size[0] * 16, len(data), 0xFFFF])
        data.extend(nibbles(img))
    sx, sy = where[("s", 0, 0)]
    assert len(glyph_rows) < 0xFFFF and len(sfaces) < 255

    h = []
    h.append("// Generated by tools/make_font.py: do not edit by hand (the data is in font_hud_data.h).")
    h.append("// Fonts: Chakra Petch SemiBold and Bold, Poppins Medium and Bold (Hindi), Noto Sans CJK SC and JP")
    h.append("// Medium and Bold (Chinese and Japanese), all SIL OFL 1.1: see third_party/fonts/LEGGIMI.txt.")
    h.append("// Drawings (hearts, faces, stars, planets...) made by make_font.py.")
    h.append("#pragma once")
    h.append("#include <stdint.h>")
    h.append("#define HUD_ATLAS_W %d" % ATLAS_W)
    h.append("#define HUD_ATLAS_H %d" % atlas_h)
    h.append("#define HUD_ATLAS_USED %d" % used_h)
    h.append("#define HUD_GLOW_PAD %d" % GLOW_PAD)
    h.append("#define HUD_SOLID_X %d" % sx)
    h.append("#define HUD_SOLID_Y %d" % sy)
    h.append("#define HUD_NGLYPHS %d" % len(glyph_rows))
    h.append("#define HUD_NFACES %d" % len(faces))
    h.append("#define HUD_NSFACES %d" % len(sfaces))
    h.append("#define HUD_NCPS %d" % max(1, len(cp_rows)))
    h.append("#define HUD_NWORDS %d" % max(1, len(word_rows)))
    h.append("#define HUD_NRUNS %d" % max(1, len(run_rows)))
    h.append("#define HUD_NKERN %d" % max(1, len(kern_rows)))
    h.append("#define HUD_NNIB %d" % len(data))
    h.append("struct HudGlyph { uint16_t x, y; uint8_t w, h; int8_t ox, oy; uint16_t adv16; uint32_t data; uint16_t glow; };")
    h.append("struct HudFace { uint8_t size, asc, desc, glow; uint16_t kern_first, kern_n; };")
    h.append("struct HudKern { uint8_t a, b; int8_t k16; };")
    h.append("// Script faces (Chinese, Japanese, Hindi): code points (in order) and shaped words (in order")
    h.append("// of the FNV-1a hash of their UTF-8 bytes, then of length), each one a run of pieces.")
    h.append("struct HudSFace { uint32_t cp_first, cp_n, word_first, word_n; };")
    h.append("struct HudCp { uint32_t cp; uint16_t glyph; };")
    h.append("struct HudWord { uint32_t hash; uint16_t len, run_n; uint32_t run_first; uint16_t adv16; };")
    h.append("struct HudRun { uint16_t glyph; int16_t dx; int8_t dy; };")
    h.append("enum {")
    for fi, f in enumerate(faces):
        h.append("  HF_%s = %d," % (f["name"], fi))
    h.append("};")
    h.append("enum {")
    for ii, (name, img, _ox, _oy) in enumerate(icons):
        h.append("  HI_%s = %d," % (name, icon_first + ii))
    h.append("};")
    h.append("extern const HudGlyph HUD_GLYPHS[HUD_NGLYPHS];")
    h.append("extern const HudFace HUD_FACES[HUD_NFACES];")
    h.append("extern const uint16_t HUD_FACE_MAP[HUD_NFACES][256];")
    h.append("extern const uint8_t HUD_FACE_SF[HUD_NFACES][3];   // script face for Chinese, Japanese, Hindi (255: none)")
    h.append("extern const HudKern HUD_KERN[HUD_NKERN];")
    h.append("extern const HudSFace HUD_SFACES[HUD_NSFACES];")
    h.append("extern const HudCp HUD_CPS[HUD_NCPS];")
    h.append("extern const HudWord HUD_WORDS[HUD_NWORDS];")
    h.append("extern const HudRun HUD_RUNS[HUD_NRUNS];")
    h.append("extern const uint8_t HUD_NIB[HUD_NNIB];")
    write_if_changed(os.path.join(ROOT, "src", "engine", "font_hud.h"), "\n".join(h) + "\n")

    o = []
    o.append("// Generated by tools/make_font.py: do not edit by hand. Only for hud.cpp.")
    o.append('#include "font_hud.h"')
    o.append("const HudGlyph HUD_GLYPHS[HUD_NGLYPHS] = {")
    for r in glyph_rows:
        assert -128 <= r[4] <= 127 and -128 <= r[5] <= 127 and r[2] < 256 and r[3] < 256, r
        o.append("  { %d, %d, %d, %d, %d, %d, %d, %du, %d }," % tuple(r))
    o.append("};")
    o.append("const HudFace HUD_FACES[HUD_NFACES] = {")
    for r in face_info:
        o.append("  { %d, %d, %d, %d, %d, %d }," % (r[0], r[1], r[2], r[5], r[3], r[4]))
    o.append("};")
    o.append("const uint16_t HUD_FACE_MAP[HUD_NFACES][256] = {")
    for m in face_maps:
        o.append("  { " + ", ".join(str(v) for v in m) + " },")
    o.append("};")
    o.append("const uint8_t HUD_FACE_SF[HUD_NFACES][3] = {")
    for r in face_sf:
        o.append("  { %d, %d, %d }," % tuple(r))
    o.append("};")
    o.append("const HudKern HUD_KERN[HUD_NKERN] = {")
    for a, b, k in kern_rows or [(0, 0, 0)]:
        assert -128 <= k <= 127
        o.append("  { %d, %d, %d }," % (a, b, k))
    o.append("};")
    o.append("const HudSFace HUD_SFACES[HUD_NSFACES] = {")
    for si, r in enumerate(sface_rows):
        o.append("  { %d, %d, %d, %d },   // %s %s" % (r + (sfaces[si]["script"], sfaces[si]["name"])))
    o.append("};")
    o.append("const HudCp HUD_CPS[HUD_NCPS] = {")
    for i in range(0, len(cp_rows), 8):
        o.append("  " + " ".join("{ %d, %d }," % r for r in cp_rows[i:i + 8]))
    if not cp_rows:
        o.append("  { 0, 0 },")
    o.append("};")
    o.append("const HudWord HUD_WORDS[HUD_NWORDS] = {")
    for i in range(0, len(word_rows), 4):
        o.append("  " + " ".join("{ %du, %d, %d, %d, %d }," % (r[0], r[1], r[3], r[2], r[4]) for r in word_rows[i:i + 4]))
    if not word_rows:
        o.append("  { 0, 0, 0, 0, 0 },")
    o.append("};")
    o.append("const HudRun HUD_RUNS[HUD_NRUNS] = {")
    for i in range(0, len(run_rows), 8):
        o.append("  " + " ".join("{ %d, %d, %d }," % r for r in run_rows[i:i + 8]))
    if not run_rows:
        o.append("  { 0, 0, 0 },")
    o.append("};")
    o.append("const uint8_t HUD_NIB[HUD_NNIB] = {")
    o += numbers(data)
    o.append("};")
    write_if_changed(os.path.join(ROOT, "src", "engine", "font_hud_data.h"), "\n".join(o) + "\n")
    nsg = sum(len(sf["glyphs"]) for sf in sfaces)
    sys.stderr.write("make_font: %d caratteri e disegni (%d di cinese, giapponese e hindi), %d parole hindi, %d coppie, "
                     "%d byte di pixel, atlante alto %d su %d\n" % (len(glyph_rows), nsg, len(word_rows), len(kern_rows), len(data),
                                                                    used_h, atlas_h))
    sys.stderr.write(usage(items, refs, sfaces, used_h, atlas_h))


def preview(path):
    faces, sfaces, icons, refs, items, pos, used_h, atlas_h = build()
    img = Image.new("L", (ATLAS_W, used_h), 24)
    for i, r in enumerate(refs):
        kind, a, b = r
        if kind == "g":
            g = faces[a]["glyphs"][b][1]
        elif kind == "sg":
            g = sfaces[a]["glyphs"][b][1]
        elif kind == "i":
            g = icons[a][1]
        else:
            continue
        img.paste(255, pos[i], g)
    img.save(path)


if len(sys.argv) == 3 and sys.argv[1] == "--anteprima":
    preview(sys.argv[2])
elif len(sys.argv) == 1:
    main_header()
else:
    sys.exit("uso: python3 tools/make_font.py [--anteprima FILE.png]")
