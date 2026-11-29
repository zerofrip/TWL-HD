#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Pages of the screen data channel: codec and payload layout (see docs/reports/eq5o and eq5r).

A recorder in a game that cannot write files shows its log on the main screen as pages. A page is 3168 bytes: u16 page
number, u16 page count, 3160 data bytes, u32 CRC32 of the first 3164 bytes. It is drawn as 64 x 44 cells of 4 x 4 pixels
(9 bits a cell, 3 bits a colour channel, low bits first, red first) under a header row of sixteen 16 x 16 pixel cells:
cell 0 white, cells 1 to 8 the page number (white = 1), cells 9 to 14 grey, cell 15 black. A cell level l (0..7) is the
5-bit colour LEVEL5[l].

Payload (little endian words): magic 0x32475754, swap number, entry count, vertex colour at the start of the frame,
number of words of the texture section; 78 render-state words; count x (command, value); the texture section: a record
count, then per texture its parameter, palette base and the byte sizes of texels, palette and index data, followed by those
bytes, each part padded to a whole word.

Capture geometry: a DS pixel (x, y) of the top screen is at (40 + 1.25 x, 1.25 y) in the 400 x 240 crop of a capture board
(tools/cc3dsfs_capture, docs/reports/eq4c).
"""

import struct
import zlib

LEVEL5 = (0, 4, 8, 13, 17, 22, 26, 31)
LEVEL8 = tuple((v << 3) | (v >> 2) for v in LEVEL5)
GREY = (15 << 3) | (15 >> 2)
PAGE_BYTES = 3168
PAGE_DATA = 3160
CELLS = 64 * 44
MAGIC = 0x32475754
HEADER_WORDS = 5
RSTA_WORDS = 78

DIRECT = {"scale": 1.0, "ox": 0.0, "oy": 0.0, "dx": 0.0, "dy": 0.0, "half": 0}
CAPTURE = {"scale": 1.25, "ox": 40.0, "oy": 0.0, "dx": -1.0, "dy": -1.0, "half": 1}


def make_pages(payload):
    """Cuts a payload into pages (bytes of PAGE_BYTES each)."""
    count = max(1, (len(payload) + PAGE_DATA - 1) // PAGE_DATA)
    pages = []
    for n in range(count):
        chunk = payload[n * PAGE_DATA:(n + 1) * PAGE_DATA]
        body = struct.pack("<HH", n, count) + chunk + bytes(PAGE_DATA - len(chunk))
        pages.append(body + struct.pack("<I", zlib.crc32(body) & 0xFFFFFFFF))
    return pages


def page_image(page, number):
    """The 256 x 192 RGB picture (PIL image) of a page."""
    from PIL import Image
    im = Image.new("RGB", (256, 192), (GREY,) * 3)
    px = im.load()

    def fill(x0, y0, size, rgb):
        for y in range(y0, y0 + size):
            for x in range(x0, x0 + size):
                px[x, y] = rgb
    for i in range(16):
        if i == 0:
            c = (255, 255, 255)
        elif i == 15:
            c = (0, 0, 0)
        elif i <= 8:
            c = (255, 255, 255) if (number >> (i - 1)) & 1 else (0, 0, 0)
        else:
            c = (GREY,) * 3
        fill(i * 16, 0, 16, c)
    bits = int.from_bytes(page, "little")
    for cell in range(CELLS):
        v = (bits >> (cell * 9)) & 0x1FF
        rgb = (LEVEL8[v & 7], LEVEL8[(v >> 3) & 7], LEVEL8[(v >> 6) & 7])
        fill((cell & 63) * 4, 16 + (cell >> 6) * 4, 4, rgb)
    return im


def _sample(im, x, y, half):
    x0, y0 = int(round(x - half)), int(round(y - half))
    x1, y1 = max(int(round(x + half)), x0 + 1), max(int(round(y + half)), y0 + 1)
    acc = [0, 0, 0]
    n = 0
    for yy in range(max(y0, 0), min(y1, im.size[1])):
        for xx in range(max(x0, 0), min(x1, im.size[0])):
            p = im.getpixel((xx, yy))
            for k in range(3):
                acc[k] += p[k]
            n += 1
    return [a / n for a in acc] if n else [0, 0, 0]


def _level(v):
    return min(range(8), key=lambda i: abs(LEVEL8[i] - v))


def page_number(im, geo):
    """The page number from the header row, or None when the header row is not there."""
    def at(i):
        return _sample(im, geo["ox"] + geo["scale"] * (i * 16 + 8), geo["oy"] + geo["scale"] * 8, geo["half"])
    if not (min(at(0)) > 200 and max(at(15)) < 60):
        return None
    n = 0
    for i in range(1, 9):
        if sum(at(i)) / 3 > 128:
            n |= 1 << (i - 1)
    return n


def decode_page(im, geo):
    """The 3168 bytes of a page picture (the CRC is not checked here)."""
    bits = 0
    nbits = 0
    out = bytearray()
    for cell in range(CELLS):
        x = geo["ox"] + geo["scale"] * ((cell & 63) * 4 + 2) + geo["dx"]
        y = geo["oy"] + geo["scale"] * (16 + (cell >> 6) * 4 + 2) + geo["dy"]
        s = _sample(im, x, y, geo["half"])
        v = _level(s[0]) | (_level(s[1]) << 3) | (_level(s[2]) << 6)
        bits |= v << nbits
        nbits += 9
        while nbits >= 8:
            out.append(bits & 255)
            bits >>= 8
            nbits -= 8
    return bytes(out)


def check_page(page):
    """(page number, page count, data, crc ok)."""
    number, count = struct.unpack_from("<HH", page, 0)
    ok = (zlib.crc32(page[:PAGE_BYTES - 4]) & 0xFFFFFFFF) == struct.unpack_from("<I", page, PAGE_BYTES - 4)[0]
    return number, count, page[4:PAGE_BYTES - 4], ok


def payload_length(header_words):
    magic, _seq, count, _color, tex_words = header_words
    return 4 * (HEADER_WORDS + RSTA_WORDS + 2 * count + tex_words)


def assemble(pages):
    """pages: dict number -> data (3160 bytes). Returns the payload cut to its own length, or None if a page is missing."""
    if not pages:
        return None
    total = max(pages) + 1
    if any(n not in pages for n in range(total)):
        return None
    raw = b"".join(pages[n] for n in range(total))
    head = struct.unpack_from("<5I", raw, 0)
    if head[0] != MAGIC:
        return None
    return raw[:payload_length(head)]


def build_payload(seq, entries, start_color, rsta, textures):
    """entries: list of (command, value); rsta: 78 words; textures: list of (param, pltt, texel, palette, index)."""
    def pad(b):
        return b + bytes((-len(b)) % 4)
    tex = struct.pack("<I", len(textures))
    for param, pltt, texel, pal, idx in textures:
        tex += struct.pack("<5I", param, pltt, len(texel), len(pal), len(idx)) + pad(texel) + pad(pal) + pad(idx)
    out = struct.pack("<5I", MAGIC, seq, len(entries), start_color, len(tex) // 4)
    out += struct.pack("<78I", *rsta)
    for c, v in entries:
        out += struct.pack("<II", c, v)
    return out + tex


def parse_payload(payload):
    magic, seq, count, color, tex_words = struct.unpack_from("<5I", payload, 0)
    rsta = struct.unpack_from("<78I", payload, 20)
    ent = struct.unpack_from("<%dI" % (2 * count), payload, 332)
    entries = [(ent[2 * i], ent[2 * i + 1]) for i in range(count)]
    off = 332 + 8 * count
    nrec = struct.unpack_from("<I", payload, off)[0]
    off += 4
    textures = []
    for _ in range(nrec):
        param, pltt, tb, pb, ib = struct.unpack_from("<5I", payload, off)
        off += 20
        t = payload[off:off + tb]
        off += (tb + 3) & ~3
        p = payload[off:off + pb]
        off += (pb + 3) & ~3
        x = payload[off:off + ib]
        off += (ib + 3) & ~3
        textures.append((param, pltt, t, p, x))
    return {"magic": magic, "seq": seq, "start_color": color, "rsta": rsta, "entries": entries, "textures": textures}
