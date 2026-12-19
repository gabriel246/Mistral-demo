"""Shared helpers for the NEBULA STRIKE asset generator."""
import re
import numpy as np


def rgb15(hexcolor):
    h = hexcolor.lstrip("#")
    r, g, b = int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16)
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def palette(colors):
    """colors: list of 16 hex strings -> list of 16 u16"""
    assert len(colors) == 16
    return [rgb15(c) for c in colors]


def pack_tile(tile):
    """tile: 8x8 array of palette indices (0-15) -> 8 u32 words (4bpp)."""
    words = []
    for row in tile:
        w = 0
        for x in range(8):
            w |= (int(row[x]) & 0xF) << (4 * x)
        words.append(w)
    return words


def pack_tiles(tiles):
    """tiles: (n,8,8) index array -> flat list of u32"""
    out = []
    for t in tiles:
        out.extend(pack_tile(t))
    return out


def image_to_tiles(img):
    """img: (h,w) index array, h/w multiples of 8 -> (n,8,8) tiles row-major"""
    h, w = img.shape
    tiles = []
    for ty in range(h // 8):
        for tx in range(w // 8):
            tiles.append(img[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8].copy())
    return np.array(tiles, dtype=np.uint8)


def flip_tile(t, hf, vf):
    if hf:
        t = t[:, ::-1]
    if vf:
        t = t[::-1, :]
    return t


def unique_tiles_with_flips(img, max_unique=100000):
    """Convert an index image to (unique_tiles, map_entries).
    Map entries: tile | hflip<<10 | vflip<<11. Returns None if too many unique."""
    h, w = img.shape
    tiles = image_to_tiles(img)
    canon = {}
    unique = []
    entries = []
    for t in tiles:
        best = None
        bestkey = None
        for hf in (0, 1):
            for vf in (0, 1):
                v = flip_tile(t, hf, vf)
                key = v.tobytes()
                if bestkey is None or key < bestkey:
                    bestkey = key
                    best = (v, hf, vf)
        v, hf, vf = best
        key = v.tobytes()
        if key not in canon:
            if len(unique) >= max_unique:
                return None
            canon[key] = len(unique)
            unique.append(v)
        entries.append(canon[key] | (hf << 10) | (vf << 11))
    mw = w // 8
    mh = h // 8
    return np.array(unique, dtype=np.uint8), np.array(entries, dtype=np.uint16).reshape(mh, mw)


def load_font(path):
    """Parse font8x8_basic.h -> dict charcode -> (8,8) bool array (LSB = left)."""
    src = open(path).read()
    body = src[src.index("{"):src.rindex("}")]
    rows = re.findall(r"\{([^{}]+)\}", body)
    font = {}
    for i, r in enumerate(rows):
        vals = [int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]{2})", r)]
        if len(vals) != 8:
            continue
        arr = np.zeros((8, 8), dtype=np.uint8)
        for y in range(8):
            for x in range(8):
                arr[y, x] = (vals[y] >> x) & 1
        font[i] = arr
    return font


def ascii_sprite(rows, charmap, half=False):
    """rows: list of strings. charmap: dict char -> palette index.
    half=True: rows are the left half, mirrored to full width."""
    if half:
        rows = [r + r[::-1] for r in rows]
    h = len(rows)
    w = len(rows[0])
    assert w % 8 == 0 and h % 8 == 0, f"sprite {w}x{h} not tile aligned"
    img = np.zeros((h, w), dtype=np.uint8)
    for y, row in enumerate(rows):
        assert len(row) == w, f"row {y} has {len(row)} chars, expected {w}"
        for x, ch in enumerate(row):
            img[y, x] = charmap.get(ch, 0)
    return img


def value_noise(rng, h, w, cells_y, cells_x):
    """Periodic smooth value noise in [0,1], shape (h,w)."""
    grid = rng.random((cells_y, cells_x))
    ys = np.linspace(0, cells_y, h, endpoint=False)
    xs = np.linspace(0, cells_x, w, endpoint=False)
    y0 = np.floor(ys).astype(int)
    x0 = np.floor(xs).astype(int)
    fy = ys - y0
    fx = xs - x0
    fy = fy * fy * (3 - 2 * fy)
    fx = fx * fx * (3 - 2 * fx)
    y1 = (y0 + 1) % cells_y
    x1 = (x0 + 1) % cells_x
    g00 = grid[np.ix_(y0, x0)]
    g01 = grid[np.ix_(y0, x1)]
    g10 = grid[np.ix_(y1, x0)]
    g11 = grid[np.ix_(y1, x1)]
    fx2 = fx[None, :]
    fy2 = fy[:, None]
    top = g00 * (1 - fx2) + g01 * fx2
    bot = g10 * (1 - fx2) + g11 * fx2
    return top * (1 - fy2) + bot * fy2


BAYER4 = np.array([
    [0, 8, 2, 10],
    [12, 4, 14, 6],
    [3, 11, 1, 9],
    [15, 7, 13, 5],
], dtype=np.float32) / 16.0


def bayer(h, w):
    return np.tile(BAYER4, (h // 4 + 1, w // 4 + 1))[:h, :w]


class Assets:
    """Collects named arrays and #defines, emits assets.c / assets.h."""

    def __init__(self):
        self.arrays = []   # (ctype, name, values, per_line)
        self.defines = []  # (name, value)

    def define(self, name, value):
        self.defines.append((name, value))

    def add_u32(self, name, values):
        self.arrays.append(("u32", name, [int(v) & 0xFFFFFFFF for v in values], 8))

    def add_u16(self, name, values):
        self.arrays.append(("u16", name, [int(v) & 0xFFFF for v in values], 12))

    def add_u8(self, name, values):
        self.arrays.append(("u8", name, [int(v) & 0xFF for v in values], 16))

    def add_s8(self, name, values):
        self.arrays.append(("s8", name, [int(v) for v in values], 16))

    def emit(self, c_path, h_path):
        guard = "GEN_ASSETS_H"
        with open(h_path, "w") as h:
            h.write(f"#ifndef {guard}\n#define {guard}\n\n")
            h.write("#include \"../gba.h\"\n\n")
            for name, value in self.defines:
                h.write(f"#define {name} {value}\n")
            h.write("\n")
            for ctype, name, values, _ in self.arrays:
                h.write(f"extern const {ctype} {name}[];\n")
            h.write(f"\n#endif\n")
        with open(c_path, "w") as c:
            c.write("#include \"assets.h\"\n\n")
            for ctype, name, values, per_line in self.arrays:
                c.write(f"const {ctype} {name}[] = {{\n")
                for i in range(0, len(values), per_line):
                    chunk = values[i:i + per_line]
                    if ctype == "u32":
                        line = ",".join(f"0x{v:08X}" for v in chunk)
                    elif ctype == "u16":
                        line = ",".join(f"0x{v:04X}" for v in chunk)
                    else:
                        line = ",".join(str(v) for v in chunk)
                    c.write("    " + line + ",\n")
                c.write("};\n\n")
        total = sum(len(v) for _, _, v, _ in self.arrays)
        print(f"assets: {len(self.arrays)} arrays, {total} entries -> {c_path}, {h_path}")
