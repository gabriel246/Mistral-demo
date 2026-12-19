#!/usr/bin/env python3
"""Generates all graphics for NEBULA STRIKE into src/gen/assets.{c,h}
plus preview PNGs in build/ for inspection."""
import os
import numpy as np
from PIL import Image
import gfx
from gfx import (palette, pack_tiles, unique_tiles_with_flips, load_font,
                 ascii_sprite, value_noise, bayer, Assets, image_to_tiles)

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
GEN = os.path.join(ROOT, "src", "gen")
BUILD = os.path.join(ROOT, "build")
os.makedirs(GEN, exist_ok=True)
os.makedirs(BUILD, exist_ok=True)

A = Assets()
rng = np.random.default_rng(20261219)

# ---------------------------------------------------------------- palettes
BG_PALETTES = [
    # 0: nebula (BG0)
    ["#000000", "#070A1A", "#0B1230", "#101C48", "#16285E", "#1D3674", "#25468C", "#2F58A3",
     "#3C6DB8", "#4E86C9", "#66A0D8", "#86B8E6", "#A8D0F0", "#C8E4F8", "#E2F2FF", "#FFFFFF"],
    # 1: far stars (BG1)
    ["#000000", "#2A2F45", "#4A5478", "#6E7BA8", "#9AA8D0", "#C8D4F0", "#FFFFFF", "#FFE8C0",
     "#A8E8FF", "#8894B8", "#5A6488", "#3A4258", "#D8E8FF", "#FFF4D8", "#78E8FF", "#B0B8D0"],
    # 2: near dust (BG2)
    ["#000000", "#3A4A6A", "#6A86B8", "#A8C8F0", "#FFFFFF", "#FFF0C0", "#88E0FF", "#D8F0FF",
     "#5A78A8", "#88A8D8", "#C8E8FF", "#FFFFFF", "#FFE8A8", "#A8F0FF", "#E8F8FF", "#88A0C8"],
    # 3..8: text (1=main, 2=shadow)
    ["#000000", "#FFFFFF", "#20242E"] + ["#000000"] * 13,
    ["#000000", "#FFE040", "#4A3800"] + ["#000000"] * 13,
    ["#000000", "#58E8FF", "#06283A"] + ["#000000"] * 13,
    ["#000000", "#FF5860", "#3A0808"] + ["#000000"] * 13,
    ["#000000", "#68F088", "#0A3018"] + ["#000000"] * 13,
    ["#000000", "#9AA4B8", "#20242E"] + ["#000000"] * 13,
    # 9: logo (1=outline, 2=shadow, 3..15=gradient)
    ["#000000", "#0A0A1E", "#1A1038", "#183A6E", "#1E4E8C", "#2666A8", "#2E80C0", "#3E9AD4",
     "#58B4E8", "#78CCF4", "#9CE0FA", "#C0F0FF", "#E8FAFF", "#FFFFFF", "#FFD8F0", "#FF9AD8"],
] + [["#000000"] * 16 for _ in range(6)]

OBJ_PALETTES = [
    # 0 player
    ["#000000", "#0A1030", "#145A78", "#1E96B4", "#58D8E8", "#FFFFFF", "#A83C08", "#FF8C1A",
     "#FFD860", "#FFF8D0", "#2A3A5A", "#88F0FF", "#0E3A50", "#30B8D0", "#C8F8FF", "#704018"],
    # 1 player bullet
    ["#000000", "#B87800", "#FFC828", "#FFF0A0", "#FFFFFF"] + ["#000000"] * 11,
    # 2 drone
    ["#000000", "#0A2A10", "#1E5C28", "#38A844", "#78E878", "#D8FFD8", "#FF5860", "#FFB0B0",
     "#145020", "#50C860", "#A8F8A8", "#306838", "#488848", "#80C888", "#E8FFE8", "#882830"],
    # 3 turret
    ["#000000", "#2A1408", "#6E3410", "#B8641C", "#F0A038", "#FFE0A0", "#FF4020", "#FFD860",
     "#502008", "#904818", "#D88028", "#FFC070", "#FFF0D0", "#A02818", "#FF8050", "#FFE8B0"],
    # 4 diver
    ["#000000", "#2A0A30", "#5C1A6E", "#9C38B8", "#D868E8", "#F8C8FF", "#FFF0FF", "#FF58A0",
     "#401048", "#782898", "#B850D0", "#E890F8", "#FFE0FF", "#C03878", "#FF90C0", "#FFD0E8"],
    # 5 carrier / boss pods
    ["#000000", "#181C28", "#3A4258", "#5E6A88", "#8E9AB8", "#C8D0E8", "#A82828", "#E84838",
     "#FF8A60", "#402028", "#682830", "#982C2C", "#D84840", "#FF7058", "#FFB098", "#E8ECF8"],
    # 6 enemy bullet pink
    ["#000000", "#5C0A2A", "#B81A5C", "#FF5C9A", "#FFC8DE", "#FFFFFF"] + ["#000000"] * 10,
    # 7 enemy bullet blue
    ["#000000", "#0A2A5C", "#1A5CB8", "#5C9AFF", "#C8DEFF", "#FFFFFF"] + ["#000000"] * 10,
    # 8 enemy bullet yellow
    ["#000000", "#5C3A0A", "#B8861A", "#FFD85C", "#FFF0C8", "#FFFFFF"] + ["#000000"] * 10,
    # 9 explosions
    ["#000000", "#201818", "#4A2A20", "#8C3A18", "#C85A18", "#F08C28", "#FFC044", "#FFE880",
     "#FFF8D8", "#FFFFFF", "#6A6A72", "#3A3A44", "#8A8A92", "#A8A8B0", "#D8D8E0", "#501008"],
    # 10 powerups
    ["#000000", "#082A18", "#18A058", "#58E888", "#0A2A4A", "#2E86DE", "#8CD8FF", "#5C3A08",
     "#FFC828", "#FFF0B0", "#FFFFFF", "#C83878", "#401020", "#FF9AC0", "#9AA4B8", "#303840"],
    # 11 hit flash
    ["#000000"] + ["#FFFFFF"] * 15,
    # 12 boss core
    ["#000000", "#0A0A20", "#2A1A4A", "#4A2E7A", "#6E46A8", "#9A6AD0", "#C89AF0", "#58E8F0",
     "#A8F8FF", "#FFFFFF", "#FF4A8A", "#FF9AC0", "#183A4A", "#2A6A7A", "#48A8B8", "#D8FCFF"],
    # 13 shield
    ["#000000", "#1A4A6E", "#2E86C0", "#58B8E8", "#9CE0FF", "#D8F4FF"] + ["#000000"] * 10,
    # 14 misc
    ["#000000", "#202430", "#FFFFFF", "#FFE040", "#FF5860", "#68F088", "#58E8FF", "#9AA4B8",
     "#403848", "#606878", "#C8D0E0", "#FF9A40", "#30C0FF", "#FF60C0", "#80FF80", "#404050"],
    # 15 spare
    ["#000000"] * 16,
]

bg_pal = np.array([c for p in BG_PALETTES for c in palette(p)], dtype=np.uint16)
obj_pal = np.array([c for p in OBJ_PALETTES for c in palette(p)], dtype=np.uint16)
A.add_u16("bg_palette", bg_pal)
A.add_u16("obj_palette", obj_pal)

# ---------------------------------------------------------------- nebula (BG0, pal 0)
def gen_nebula(w, h, levels, dither):
    n = (value_noise(rng, h, w, 4, w // 64) * 0.55
         + value_noise(rng, h, w, 8, w // 32) * 0.28
         + value_noise(rng, h, w, 16, w // 16) * 0.12
         + value_noise(rng, h, w, 32, w // 8) * 0.05)
    n = (n - n.min()) / (n.max() - n.min())
    cloud = np.clip((n - 0.40) / 0.45, 0, 1) ** 1.4
    if dither:
        d = bayer(h, w) - 0.5
        idx = np.floor(cloud * levels + d * 0.9).astype(int) + 1
    else:
        idx = np.floor(cloud * levels).astype(int) + 1
    idx[cloud <= 0.02] = 0
    return np.clip(idx, 0, levels).astype(np.uint8)


nebula = None
for w, h in ((512, 256), (256, 256)):
    for levels, dither in ((14, False), (14, True), (9, False), (9, True), (6, False)):
        img = gen_nebula(w, h, levels, dither)
        res = unique_tiles_with_flips(img, max_unique=100000)
        count = len(res[0])
        print(f"nebula {w}x{h} levels={levels} dither={dither}: unique={count}")
        if count <= 512:
            neb_tiles, neb_map = res
            nebula = img
            break
    if nebula is not None:
        break
assert nebula is not None, "nebula tile budget exceeded"
A.define("NEB_TILE_COUNT", len(neb_tiles))
A.define("NEB_MAP_W", neb_map.shape[1])
A.define("NEB_MAP_H", neb_map.shape[0])
A.add_u32("neb_tiles", pack_tiles(neb_tiles))
A.add_u16("neb_map", neb_map.flatten())

# ---------------------------------------------------------------- far stars (BG1, 256x256, pal 1)
STAR_SIZE = 256
stars = np.zeros((STAR_SIZE, STAR_SIZE), dtype=np.uint8)
for _ in range(260):
    x, y = rng.integers(0, STAR_SIZE, 2)
    c = int(rng.choice([1, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8]))
    stars[y, x] = c
for _ in range(14):
    x, y = rng.integers(2, STAR_SIZE - 2, 2)
    c = int(rng.choice([5, 6, 7, 8]))
    stars[y, x] = c
    stars[y, x - 1] = stars[y, x + 1] = max(1, c - 2)
    stars[y - 1, x] = stars[y + 1, x] = max(1, c - 2)
res = unique_tiles_with_flips(stars, max_unique=280)
assert res is not None
star_tiles, star_map = res
print(f"stars: unique tiles={len(star_tiles)}")
A.define("STAR_TILE_COUNT", len(star_tiles))
A.add_u32("star_tiles", pack_tiles(star_tiles))
A.add_u16("star_map", star_map.flatten())

# ---------------------------------------------------------------- near dust (BG2, 256x256, pal 2)
dust = np.zeros((STAR_SIZE, STAR_SIZE), dtype=np.uint8)
for _ in range(34):
    x, y = rng.integers(0, STAR_SIZE, 2)
    ln = int(rng.integers(3, 8))
    c = int(rng.choice([2, 3, 3, 4, 5, 6]))
    for i in range(ln):
        dust[(y + i) % STAR_SIZE, x] = c if i < ln - 1 else max(1, c - 1)
for _ in range(22):
    x, y = rng.integers(1, STAR_SIZE - 1, 2)
    c = int(rng.choice([3, 4, 4, 5, 6]))
    dust[y, x] = c
    if rng.random() < 0.5:
        dust[y, x - 1] = dust[y, x + 1] = max(1, c - 2)
res = unique_tiles_with_flips(dust, max_unique=220)
assert res is not None
dust_tiles, dust_map = res
DUST_TILE_BASE = len(star_tiles)
dust_map = dust_map + DUST_TILE_BASE
print(f"dust: unique tiles={len(dust_tiles)} base={DUST_TILE_BASE}")
A.define("DUST_TILE_BASE", DUST_TILE_BASE)
A.define("DUST_TILE_COUNT", len(dust_tiles))
A.add_u32("dust_tiles", pack_tiles(dust_tiles))
A.add_u16("dust_map", dust_map.flatten())

# ---------------------------------------------------------------- font (BG3, charbase 2)
font = load_font(os.path.join(HERE, "font8x8_basic.h"))

CUSTOM_GLYPHS = {
    "ICON_LIFE": [
        "...XX...",
        "...XX...",
        "..XXXX..",
        "..XXXX..",
        ".XXXXXX.",
        "XXXXXXXX",
        "X.XXXX.X",
        "...XX...",
    ],
    "ICON_BOMB": [
        "...XX...",
        ".X.XX.X.",
        "..XXXX..",
        "XXXXXXXX",
        "XXXXXXXX",
        "..XXXX..",
        ".X.XX.X.",
        "...XX...",
    ],
    "ICON_GRAZE": [
        "...X....",
        "...X....",
        "...X....",
        ".XXXXX..",
        "...X....",
        "...X....",
        "...X....",
        "........",
    ],
    "BAR_FULL": ["XXXXXXXX"] * 8,
    "BAR_HALF": [
        "XXXXXXXX",
        "XXXX...X",
        "XXXX...X",
        "XXXX...X",
        "XXXX...X",
        "XXXX...X",
        "XXXX...X",
        "XXXXXXXX",
    ],
    "BAR_EMPTY": [
        "XXXXXXXX",
        "X......X",
        "X......X",
        "X......X",
        "X......X",
        "X......X",
        "X......X",
        "XXXXXXXX",
    ],
    "ICON_CURSOR": [
        "X.......",
        "XX......",
        "XXX.....",
        "XXXX....",
        "XXX.....",
        "XX......",
        "X.......",
        "........",
    ],
    "ICON_DIAMOND": [
        "...XX...",
        "..XXXX..",
        ".XXXXXX.",
        "XXXXXXXX",
        ".XXXXXX.",
        "..XXXX..",
        "...XX...",
        "........",
    ],
}


def glyph_tile(bits, shadow=True):
    """bits: (8,8) 0/1 -> (8,8) indices with 1=main, 2=drop shadow"""
    img = np.zeros((8, 8), dtype=np.uint8)
    if shadow:
        sh = np.zeros_like(bits)
        sh[1:, 1:] = bits[:-1, :-1]
        img[(sh > 0) & (bits == 0)] = 2
    img[bits > 0] = 1
    return img


font_tiles = []
for code in range(32, 127):
    bits = font.get(code, np.zeros((8, 8), dtype=np.uint8))
    font_tiles.append(glyph_tile(bits, shadow=(code != 32)))
A.define("FONT_FIRST_CHAR", 32)
A.define("FONT_LAST_CHAR", 126)
A.define("FONT_TILE_BASE", 0)
custom_base = len(font_tiles)
for i, (name, rows) in enumerate(CUSTOM_GLYPHS.items()):
    bits = np.array([[1 if ch == "X" else 0 for ch in r] for r in rows], dtype=np.uint8)
    font_tiles.append(glyph_tile(bits, shadow=False))
    A.define(f"FONT_{name}", custom_base + i)
FONT_TILE_COUNT = len(font_tiles)
A.define("FONT_TILE_COUNT", FONT_TILE_COUNT)
A.add_u32("font_tiles", pack_tiles(np.array(font_tiles, dtype=np.uint8)))

# ---------------------------------------------------------------- logo (BG3, pal 9)
LOGO_W, LOGO_H = 240, 96
logo = np.zeros((LOGO_H, LOGO_W), dtype=np.uint8)


def draw_big_text(img, text, top, scale, gradient=True):
    gw = 8 * scale
    spacing = scale
    total = len(text) * gw + (len(text) - 1) * spacing
    x0 = (img.shape[1] - total) // 2
    mask = np.zeros(img.shape, dtype=np.uint8)
    for i, ch in enumerate(text):
        bits = font.get(ord(ch), np.zeros((8, 8), dtype=np.uint8))
        big = np.kron(bits, np.ones((scale, scale), dtype=np.uint8))
        x = x0 + i * (gw + spacing)
        mask[top:top + gw, x:x + gw] = big
    sh = np.zeros_like(mask)
    sh[4:, 4:] = mask[:-4, :-4]
    img[(sh > 0) & (mask == 0)] = 2
    dil = np.zeros_like(mask)
    for dy in (-2, -1, 0, 1, 2):
        for dx in (-2, -1, 0, 1, 2):
            dil |= np.roll(np.roll(mask, dy, 0), dx, 1)
    img[(dil > 0) & (mask == 0) & (img == 0)] = 1
    ys, xs = np.nonzero(mask)
    if gradient:
        rel = np.clip((ys - top) / max(1, gw - 1), 0, 1)
        idx = 3 + (rel * 12).astype(int)
    else:
        idx = np.full(len(ys), 15)
    img[ys, xs] = idx
    return mask


draw_big_text(logo, "NEBULA", 2, 4)
draw_big_text(logo, "STRIKE", 46, 4)
res = unique_tiles_with_flips(logo, max_unique=380)
assert res is not None, "logo tile budget exceeded"
logo_tiles, logo_map = res
LOGO_TILE_BASE = FONT_TILE_COUNT
logo_map = logo_map + LOGO_TILE_BASE
print(f"logo: unique tiles={len(logo_tiles)} base={LOGO_TILE_BASE}")
A.define("LOGO_TILE_BASE", LOGO_TILE_BASE)
A.define("LOGO_TILE_COUNT", len(logo_tiles))
A.define("LOGO_MAP_W", logo_map.shape[1])
A.define("LOGO_MAP_H", logo_map.shape[0])
A.add_u32("logo_tiles", pack_tiles(logo_tiles))
A.add_u16("logo_map", logo_map.flatten())

# ---------------------------------------------------------------- sprites (OBJ, 4bpp)
obj_tiles = []


def add_outline(img, outline=1):
    mask = img > 0
    dil = np.zeros_like(mask)
    dil[1:, :] |= mask[:-1, :]
    dil[:-1, :] |= mask[1:, :]
    dil[:, 1:] |= mask[:, :-1]
    dil[:, :-1] |= mask[:, 1:]
    out = img.copy()
    out[dil & ~mask] = outline
    return out


def add_sprite(name, img, outline=True):
    if outline:
        img = add_outline(img)
    h, w = img.shape
    tile = len(obj_tiles) // 8
    obj_tiles.extend(pack_tiles(image_to_tiles(img)))
    A.define(f"SPR_{name}_TILE", tile)
    A.define(f"SPR_{name}_W", w)
    A.define(f"SPR_{name}_H", h)
    print(f"sprite {name}: {w}x{h} tile={tile}")
    return img


def poly_mask(h, w, points):
    """Even-odd ray casting polygon fill."""
    ys, xs = np.mgrid[0:h, 0:w]
    inside = np.zeros((h, w), dtype=bool)
    n = len(points)
    for i in range(n):
        x1, y1 = points[i]
        x2, y2 = points[(i + 1) % n]
        cond = ((y1 > ys) != (y2 > ys))
        with np.errstate(divide="ignore", invalid="ignore"):
            xint = (x2 - x1) * (ys - y1) / (y2 - y1 + 1e-12) + x1
        inside ^= cond & (xs < xint)
    return inside


def ellipse_mask(h, w, cx, cy, rx, ry):
    ys, xs = np.mgrid[0:h, 0:w]
    return ((xs - cx) / rx) ** 2 + ((ys - cy) / ry) ** 2 <= 1.0


def gen_player(flame):
    h = w = 32
    img = np.zeros((h, w), dtype=np.uint8)
    body = poly_mask(h, w, [(16, 1), (12, 12), (11, 24), (21, 24), (20, 12)])
    body |= poly_mask(h, w, [(12, 13), (3, 23), (5, 27), (13, 23)])
    body |= poly_mask(h, w, [(20, 13), (29, 23), (27, 27), (19, 23)])
    body |= poly_mask(h, w, [(11, 22), (8, 29), (12, 27)])
    body |= poly_mask(h, w, [(21, 22), (24, 29), (20, 27)])
    img[body] = 3
    top_edge = body & ~np.roll(body, 1, 0)
    bot_edge = body & ~np.roll(body, -1, 0)
    img[top_edge] = 4
    img[bot_edge] = 2
    ys, xs = np.mgrid[0:h, 0:w]
    img[body & (np.abs(xs - 15.5) <= 1)] = 4
    wing_l = poly_mask(h, w, [(12, 13), (3, 23), (5, 27), (13, 23)])
    wing_r = poly_mask(h, w, [(20, 13), (29, 23), (27, 27), (19, 23)])
    img[wing_l & (xs <= 6)] = 7
    img[wing_r & (xs >= 26)] = 7
    cock = ellipse_mask(h, w, 15.5, 12, 2.6, 5.5)
    img[body & cock] = 7
    img[body & ellipse_mask(h, w, 15.5, 12, 3.4, 6.5) & ~cock] = 6
    img[body & ellipse_mask(h, w, 14.6, 9.5, 1.0, 2.0)] = 5
    for ex in (11, 18):
        eng = np.zeros((h, w), dtype=bool)
        eng[24:30, ex:ex + 3] = True
        img[eng & body] = 2
        img[26:29, ex + 1] = 8
    flame_len = 6 if flame == 0 else 9
    for ex in (11, 18):
        for y in range(29, min(32, 29 + flame_len)):
            t = (y - 29) / max(1, flame_len)
            c = 9 if t < 0.3 else (8 if t < 0.65 else 7)
            half = 1 if t < 0.6 else 0
            for x in range(ex + 1 - half, ex + 2 + half):
                if 0 <= x < w:
                    img[y, x] = c
    return add_outline(img)


for bank in range(3):
    for flame in range(2):
        img = gen_player(flame)
        if bank != 0:
            angle = 14 if bank == 1 else -14
            im = Image.fromarray(img, mode="L").rotate(
                angle, resample=Image.NEAREST, center=(15.5, 16), fillcolor=0)
            img = np.array(im, dtype=np.uint8)
        add_sprite(f"PLAYER_{bank}_{flame}", img, outline=False)


def gen_bolt(frame):
    img = np.zeros((16, 8), dtype=np.uint8)
    ln = 16 if frame == 0 else 12
    for y in range(ln):
        t = y / max(1, ln - 1)
        half = 1 if t < 0.15 else (2 if t < 0.8 else 1)
        for x in range(4 - half - 1, 4 + half + 1):
            if 0 <= x < 8:
                edge = (x == 4 - half - 1) or (x == 4 + half)
                img[y, x] = 2 if edge else (4 if abs(x - 3.5) < 1 else 3)
    return add_outline(img)


add_sprite("PBOLT_0", gen_bolt(0))
add_sprite("PBOLT_1", gen_bolt(1))


def gen_orb(size, big=False):
    img = np.zeros((size, size), dtype=np.uint8)
    c = (size - 1) / 2
    ys, xs = np.mgrid[0:size, 0:size]
    r = np.sqrt((xs - c) ** 2 + (ys - c) ** 2)
    R = size / 2
    img[r < R * 0.25] = 5
    img[(r >= R * 0.25) & (r < R * 0.5)] = 4
    img[(r >= R * 0.5) & (r < R * 0.75)] = 3
    img[(r >= R * 0.75) & (r < R * 0.95)] = 2
    img[(r >= R * 0.95) & (r < R)] = 1
    return img


add_sprite("ORB_8", gen_orb(8), outline=False)
add_sprite("ORB_16", gen_orb(16), outline=False)

DRONE = [
    "44......",
    "443.....",
    "4433....",
    ".4433...",
    ".44333..",
    "..44333.",
    "..43333.",
    "...4333.",
    "...4333.",
    "....433.",
    "....433.",
    ".....43.",
    ".....43.",
    ".....66.",
    "......6.",
    "......6.",
]
add_sprite("DRONE", ascii_sprite(DRONE, {".": 0, "4": 4, "3": 3, "6": 6}, half=True))

TURRET = [
    "..3333..",
    ".333333.",
    ".334433.",
    "33344433",
    "33444433",
    "33444433",
    ".334433.",
    ".333333.",
    "..3333..",
    "...66...",
    "...67...",
    "...67...",
    "...67...",
    "...67...",
    "...66...",
    "........",
]
add_sprite("TURRET_0", ascii_sprite(TURRET, {".": 0, "3": 3, "4": 4, "6": 6, "7": 7}, half=True))
TURRET1 = [r for r in TURRET]
TURRET1[9] = "...67..."
TURRET1[10] = "...67..."
TURRET1[11] = "...65..."
TURRET1[12] = "...65..."
TURRET1[13] = "...66..."
TURRET1[14] = "........"
add_sprite("TURRET_1", ascii_sprite(TURRET1, {".": 0, "3": 3, "4": 4, "5": 5, "6": 6, "7": 7}, half=True))

DIVER = [
    "4.......",
    "44......",
    "444.....",
    ".444....",
    ".4444...",
    "..4444..",
    "..44444.",
    "...4444.",
    "...4444.",
    "....444.",
    "....444.",
    ".....44.",
    ".....44.",
    ".....55.",
    "......5.",
    "......5.",
]
add_sprite("DIVER", ascii_sprite(DIVER, {".": 0, "4": 4, "5": 5}, half=True))

def gen_carrier():
    h = w = 32
    img = np.zeros((h, w), dtype=np.uint8)
    ys, xs = np.mgrid[0:h, 0:w]
    hull = ellipse_mask(h, w, 15.5, 12, 15.0, 9.0)
    dome = ellipse_mask(h, w, 15.5, 18, 9.0, 7.0)
    mask = hull | dome
    img[mask] = 3
    img[mask & ~np.roll(mask, 1, 0)] = 4
    img[mask & ~np.roll(mask, -1, 0)] = 2
    band = hull & (np.abs(ys - 12) <= 1.5)
    img[band] = 6
    img[band & (np.abs(ys - 12) <= 0.5)] = 7
    bay = ellipse_mask(h, w, 15.5, 20, 4.5, 4.5)
    img[bay & mask] = 6
    img[ellipse_mask(h, w, 15.5, 20, 3.0, 3.0) & mask] = 7
    img[ellipse_mask(h, w, 15.5, 21, 1.5, 1.5) & mask] = 8
    img[hull & (xs <= 2) & (np.abs(ys - 11) <= 1)] = 5
    img[hull & (xs >= 29) & (np.abs(ys - 11) <= 1)] = 5
    for ex in (10, 19):
        eng = np.zeros((h, w), dtype=bool)
        eng[23:28, ex:ex + 3] = True
        img[eng & mask] = 2
        img[25:28, ex + 1] = 8
        for y in range(28, 32):
            img[y, ex + 1] = 7 if y < 30 else 6
    return add_outline(img)


add_sprite("CARRIER", gen_carrier(), outline=False)


def gen_powerup(letter, border, fill):
    img = np.zeros((16, 16), dtype=np.uint8)
    ys, xs = np.mgrid[0:16, 0:16]
    capsule = (np.abs(xs - 7.5) <= 6.5) & (np.abs(ys - 7.5) <= 6.5)
    corner = (np.abs(xs - 7.5) + np.abs(ys - 7.5)) <= 12.5
    capsule &= corner
    inner = (np.abs(xs - 7.5) <= 5.0) & (np.abs(ys - 7.5) <= 5.0)
    img[capsule] = border
    img[capsule & inner] = fill
    bits = font.get(ord(letter), np.zeros((8, 8), dtype=np.uint8))
    img[4:12, 4:12][bits > 0] = 10
    return img


add_sprite("POWER_P", gen_powerup("P", 3, 1), outline=False)
add_sprite("POWER_B", gen_powerup("B", 6, 4), outline=False)
add_sprite("POWER_S", gen_powerup("S", 9, 7), outline=False)
add_sprite("POWER_L", gen_powerup("L", 13, 12), outline=False)


def gen_explosion(size, frames, r0, dr, colors):
    out = []
    c = (size - 1) / 2
    ys, xs = np.mgrid[0:size, 0:size]
    r = np.sqrt((xs - c) ** 2 + (ys - c) ** 2)
    ang = np.arctan2(ys - c, xs - c)
    for i in range(frames):
        img = np.zeros((size, size), dtype=np.uint8)
        R = r0 + dr * i
        noise = 0.8 + 0.4 * np.sin(ang * 5 + i * 2.3) * np.sin(ang * 3 - i)
        ring = np.abs(r - R * noise) < (1.0 + i * 0.25)
        img[ring] = colors[i]
        inner = (r < R * noise - 1.5) & (bayer(size, size) < max(0.0, 0.7 - i * 0.18))
        img[inner] = colors[min(i + 1, len(colors) - 1)]
        scatter = (r > R) & (r < R + 3) & (rng.random((size, size)) < max(0.0, 0.25 - i * 0.05))
        img[scatter] = colors[min(i + 1, len(colors) - 1)]
        out.append(img)
    return out


for i, img in enumerate(gen_explosion(16, 6, 2.0, 1.15, [9, 8, 7, 6, 5, 10])):
    add_sprite(f"EXPL_S_{i}", img, outline=False)
for i, img in enumerate(gen_explosion(32, 5, 4.0, 2.6, [9, 7, 6, 5, 10])):
    add_sprite(f"EXPL_B_{i}", img, outline=False)


def gen_boss_ring():
    size = 64
    img = np.zeros((size, size), dtype=np.uint8)
    c = (size - 1) / 2
    ys, xs = np.mgrid[0:size, 0:size]
    r = np.sqrt((xs - c) ** 2 + (ys - c) ** 2)
    ang = np.arctan2(ys - c, xs - c)
    ring = (r >= 25) & (r <= 31)
    seg = np.mod(ang, 2 * np.pi / 8)
    gap = seg < 0.10
    img[ring & ~gap] = 4
    img[ring & ~gap & (r < 26.5)] = 6
    img[ring & ~gap & (r > 29.5)] = 2
    img[ring & gap] = 0
    bolts = ring & (np.abs(np.mod(ang, 2 * np.pi / 8) - np.pi / 8) < 0.05) & (np.abs(r - 28) < 1.2)
    img[bolts] = 9
    outer = (r > 31) & (r <= 32)
    img[outer] = 1
    return img


def gen_boss_core():
    size = 64
    img = np.zeros((size, size), dtype=np.uint8)
    c = (size - 1) / 2
    ys, xs = np.mgrid[0:size, 0:size]
    r = np.sqrt((xs - c) ** 2 + (ys - c) ** 2)
    img[r < 4] = 9
    img[(r >= 4) & (r < 8)] = 8
    img[(r >= 8) & (r < 12)] = 7
    img[(r >= 12) & (r < 16)] = 5
    img[(r >= 16) & (r < 20)] = 4
    img[(r >= 20) & (r < 22)] = 3
    img[(r >= 22) & (r < 23.5)] = 1
    slit = (np.abs(ys - c) < 1.6) & (r < 19)
    img[slit] = 10
    slit2 = (np.abs(xs - c) < 1.6) & (r < 19) & (r > 6)
    img[slit2] = 10
    img[(np.abs(xs - c) < 1.0) & (np.abs(ys - c) < 1.0)] = 9
    return img


def gen_shield():
    size = 64
    img = np.zeros((size, size), dtype=np.uint8)
    c = (size - 1) / 2
    ys, xs = np.mgrid[0:size, 0:size]
    r = np.sqrt((xs - c) ** 2 + (ys - c) ** 2)
    band = (r >= 27) & (r <= 31)
    checker = ((xs + ys) % 2) == 0
    img[band & checker] = 3
    img[band & ~checker] = 2
    img[(r >= 30) & (r <= 31)] = 4
    img[(r >= 27) & (r < 28)] = 4
    return img


add_sprite("BOSS_RING", gen_boss_ring(), outline=False)
add_sprite("BOSS_CORE", gen_boss_core(), outline=False)
add_sprite("SHIELD", gen_shield(), outline=False)

A.define("OBJ_TILE_COUNT", len(obj_tiles) // 8)
A.add_u32("obj_tiles", obj_tiles)
print(f"OBJ tiles total: {len(obj_tiles) // 8} ({len(obj_tiles) * 4} bytes)")

import math
A.add_s8("sin_table_unused", [0])
A.arrays.pop()
A.arrays.append(("s16", "sin_table", [int(round(math.sin(2 * math.pi * i / 256) * 256)) for i in range(256)], 12))

A.emit(os.path.join(GEN, "assets.c"), os.path.join(GEN, "assets.h"))

# ---------------------------------------------------------------- previews
def save_index_png(img, pal, path, scale=2):
    rgb = np.zeros((img.shape[0], img.shape[1], 3), dtype=np.uint8)
    for idx in np.unique(img):
        if idx == 0:
            continue
        v = int(pal[idx])
        r = (v & 31) << 3
        g = ((v >> 5) & 31) << 3
        b = ((v >> 10) & 31) << 3
        rgb[img == idx] = (r, g, b)
    rgb[img == 0] = (16, 16, 32)
    im = Image.fromarray(rgb).resize((img.shape[1] * scale, img.shape[0] * scale), Image.NEAREST)
    im.save(path)


save_index_png(nebula, bg_pal[0:16], os.path.join(BUILD, "preview_nebula.png"), 1)
save_index_png(stars, bg_pal[16:32], os.path.join(BUILD, "preview_stars.png"), 1)
save_index_png(dust, bg_pal[32:48], os.path.join(BUILD, "preview_dust.png"), 1)
save_index_png(logo, bg_pal[9 * 16:10 * 16], os.path.join(BUILD, "preview_logo.png"), 2)

names = [n for n, _ in A.defines if n.startswith("SPR_") and n.endswith("_TILE")]
cols = 8
cell = 72
rows = (len(names) + cols - 1) // cols
sheet = np.zeros((rows * cell, cols * cell, 3), dtype=np.uint8)
sheet[:] = (20, 20, 36)
for i, name in enumerate(names):
    tile = dict(A.defines)[name]
    w = dict(A.defines)[name.replace("_TILE", "_W")]
    h = dict(A.defines)[name.replace("_TILE", "_H")]
    ntiles = (w // 8) * (h // 8)
    words = obj_tiles[tile * 8:(tile + ntiles) * 8]
    img = np.zeros((h, w), dtype=np.uint8)
    for t in range(ntiles):
        tx = (t % (w // 8)) * 8
        ty = (t // (w // 8)) * 8
        for y in range(8):
            word = words[t * 8 + y]
            for x in range(8):
                img[ty + y, tx + x] = (word >> (4 * x)) & 0xF
    pal_idx = 0
    if "DRONE" in name:
        pal_idx = 2
    elif "TURRET" in name:
        pal_idx = 3
    elif "DIVER" in name:
        pal_idx = 4
    elif "CARRIER" in name:
        pal_idx = 5
    elif "ORB" in name:
        pal_idx = 6
    elif "EXPL" in name:
        pal_idx = 9
    elif "POWER" in name:
        pal_idx = 10
    elif "BOSS" in name:
        pal_idx = 12
    elif "SHIELD" in name:
        pal_idx = 13
    elif "PBOLT" in name:
        pal_idx = 1
    pal = obj_pal[pal_idx * 16:(pal_idx + 1) * 16]
    rgb = np.zeros((h, w, 3), dtype=np.uint8)
    for idx in np.unique(img):
        if idx == 0:
            continue
        v = int(pal[idx])
        rgb[img == idx] = ((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3)
    ox = (i % cols) * cell + 4
    oy = (i // cols) * cell + 4
    sheet[oy:oy + h, ox:ox + w][img > 0] = rgb[img > 0]
Image.fromarray(sheet).resize((sheet.shape[1] * 2, sheet.shape[0] * 2), Image.NEAREST).save(
    os.path.join(BUILD, "preview_sprites.png"))
print("previews written to build/")
