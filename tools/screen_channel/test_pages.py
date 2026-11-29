#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Tests for tools/screen_channel: page codec, payload layout, grab decoding and the v2 converter.

Everything is synthetic (no game data): a payload is built from made-up commands and textures, cut into pages, drawn,
and read back -- directly, and through a model of the capture board's picture (the 256 x 192 screen resampled
bilinearly by 1.25 and placed at x = 40 of a 400 x 240 picture; that model is an approximation, the real board was
measured in docs/reports/eq5o), shifted by the 1 pixel offset that was measured on the real board (the decoder's
dx, dy). Skips with a visible reason when PIL or gcc is missing.

    PYTHONDONTWRITEBYTECODE=1 python3 -B -I -m unittest discover -s tools/screen_channel -p 'test_pages.py'
"""

import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))

import pages  # noqa: E402

try:
    from PIL import Image
    HAVE_PIL = True
except ImportError:  # pragma: no cover
    Image = None
    HAVE_PIL = False


# Pinned, not taken from pages.py: the 5-bit colour of each cell level as the recorder in the game draws it, and the position of
# the screen picture on the capture board's crop (the decoder's offset of -1, -1 against the nominal x = 40, y = 0; measured on
# one board, 45 of 45 grabs with it and 29 of 45 without it).
RECORDER_LEVELS = (0, 4, 8, 13, 17, 22, 26, 31)
BOARD_SHIFT = (39, -1)


def write_file(path, data):
    with open(path, "wb") as f:
        f.write(data)


def read_file(path):
    with open(path, "rb") as f:
        return f.read()


def synthetic_payload(seed=1, count=3000):
    rnd = random.Random(seed)
    entries = [(0x10, 1), (0x15, 0), (0x29, 0x1F0000), (0x40, 0)]
    while len(entries) < count - 2:
        entries += [(0x23, rnd.getrandbits(32)), (0x23, rnd.getrandbits(32))]
    entries = entries[:count - 2] + [(0x41, 0), (0x50, 0)]
    widths = [2] + [2] * 8 + [2, 4, 2, 4, 2] + [1] * 32 + [2] * 32          # the registers of the render state, in order
    rsta = [rnd.getrandbits(8 * w if w < 4 else 31) & (0x7FFF if w == 2 else 0xFFFFFFFF if w == 4 else 0xFF) for w in widths]
    texel = bytes(rnd.getrandbits(8) for _ in range(32))      # 8 x 8, 4 bits a texel
    pal = bytes(rnd.getrandbits(8) for _ in range(32))        # 16 colours
    param = (3 << 26)                                          # format 3, 8 x 8, offset 0
    return pages.build_payload(77, entries, 0x7E80, rsta, [(param, 5, texel, pal, b"")])


@unittest.skipUnless(HAVE_PIL, "PIL is not installed")
class PageCodec(unittest.TestCase):
    def test_pages_cover_the_payload_and_have_a_crc(self):
        payload = synthetic_payload()
        ps = pages.make_pages(payload)
        self.assertEqual(len(ps), (len(payload) + pages.PAGE_DATA - 1) // pages.PAGE_DATA)
        for n, p in enumerate(ps):
            number, count, data, ok = pages.check_page(p)
            self.assertEqual((number, count, ok), (n, len(ps), True))
        flipped = bytearray(ps[1])
        flipped[100] ^= 1
        self.assertFalse(pages.check_page(bytes(flipped))[3])

    def test_direct_round_trip(self):
        payload = synthetic_payload(2)
        got = {}
        for n, p in enumerate(pages.make_pages(payload)):
            im = pages.page_image(p, n)
            self.assertEqual(pages.page_number(im, pages.DIRECT), n)
            back = pages.decode_page(im, pages.DIRECT)
            self.assertEqual(back, p)
            number, count, data, ok = pages.check_page(back)
            self.assertTrue(ok)
            got[number] = data
        self.assertEqual(pages.assemble(got), payload)

    def test_header_row_missing_is_not_a_page(self):
        im = Image.new("RGB", (400, 240), (30, 60, 90))
        self.assertIsNone(pages.page_number(im, pages.CAPTURE))

    def test_through_a_model_of_the_capture_board(self):
        payload = synthetic_payload(3, count=1200)
        got = {}
        for n, p in enumerate(pages.make_pages(payload)):
            screen = pages.page_image(p, n)
            canvas = Image.new("RGB", (400, 240), (0, 0, 0))
            canvas.paste(screen.resize((320, 240), Image.BILINEAR), BOARD_SHIFT)
            self.assertEqual(pages.page_number(canvas, pages.CAPTURE), n)
            number, count, data, ok = pages.check_page(pages.decode_page(canvas, pages.CAPTURE))
            self.assertTrue(ok, "page %d failed its CRC" % n)
            got[number] = data
        self.assertEqual(pages.assemble(got), payload)

    def test_levels_are_those_of_the_recorder(self):
        self.assertEqual(pages.LEVEL5, RECORDER_LEVELS)
        self.assertEqual(pages.LEVEL8, tuple((v << 3) | (v >> 2) for v in RECORDER_LEVELS))
        self.assertEqual((pages.PAGE_BYTES, pages.PAGE_DATA, pages.CELLS), (3168, 3160, 2816))

    def test_missing_page_gives_no_payload(self):
        payload = synthetic_payload(4, count=1200)
        got = {n: pages.check_page(p)[2] for n, p in enumerate(pages.make_pages(payload))}
        del got[1]
        self.assertIsNone(pages.assemble(got))

    def test_payload_parse(self):
        payload = synthetic_payload(5, count=100)
        info = pages.parse_payload(payload)
        self.assertEqual((info["magic"], info["seq"], info["start_color"]), (pages.MAGIC, 77, 0x7E80))
        self.assertEqual(len(info["entries"]), 100)
        self.assertEqual(info["entries"][-1], (0x50, 0))
        self.assertEqual(len(info["textures"]), 1)
        self.assertEqual(len(info["textures"][0][2]), 32)


@unittest.skipUnless(HAVE_PIL, "PIL is not installed")
class GrabDecoder(unittest.TestCase):
    def test_decode_grabs_cli(self):
        payload = synthetic_payload(6, count=900)
        with tempfile.TemporaryDirectory() as tmp:
            n = 0
            for number, p in enumerate(pages.make_pages(payload)):
                screen = pages.page_image(p, number)
                canvas = Image.new("RGB", (400, 240), (0, 0, 0))
                canvas.paste(screen.resize((320, 240), Image.BILINEAR), BOARD_SHIFT)
                for _ in range(2):                           # the board shows a page for several grabs
                    canvas.save(os.path.join(tmp, "g_%05d.png" % n))
                    n += 1
            Image.new("RGB", (400, 240), (9, 9, 9)).save(os.path.join(tmp, "g_99999.png"))   # a grab without a page
            out = os.path.join(tmp, "payload.bin")
            r = subprocess.run([sys.executable, "-B", "-I", os.path.join(HERE, "decode_grabs.py"), tmp, out],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertEqual(read_file(out), payload)


@unittest.skipUnless(shutil.which("gcc"), "gcc is not installed")
class V2Converter(unittest.TestCase):
    def test_payload_to_v2(self):
        import twlhd_v2_dump as v2
        payload = synthetic_payload(7, count=500)
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "payload_to_v2")
            r = subprocess.run(["gcc", "-I" + os.path.join(ROOT, "common"), os.path.join(HERE, "payload_to_v2.c"),
                                os.path.join(ROOT, "common", "twlhd_v2_write.c"), os.path.join(ROOT, "common", "twlhd_v2_parse.c"),
                                "-o", exe], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            src = os.path.join(tmp, "p.bin")
            dst = os.path.join(tmp, "f.bin")
            write_file(src, payload)
            r = subprocess.run([exe, src, dst], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            view = v2.parse(read_file(dst))
            info = pages.parse_payload(payload)
            gx = list(view.gxcm)
            self.assertEqual(len(gx), len(info["entries"]) + 1)
            self.assertEqual((gx[0][0] & 0xFF, gx[0][1]), (0x20, 0x7E80))
            self.assertEqual([(c & 0xFF, v) for c, v in gx[1:]], info["entries"])
            self.assertEqual(len(view.rsta), 78)
            self.assertEqual([r_[1] for r_ in view.rsta], list(info["rsta"]))
            self.assertEqual(len(view.tex_records), 1)
            t = view.tex_records[0]
            self.assertEqual(view.txdt[t.texel_offset:t.texel_offset + t.texel_size], info["textures"][0][2])
            self.assertEqual(view.pldt[t.palette_offset:t.palette_offset + t.palette_size], info["textures"][0][3])

    def test_bad_input_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "payload_to_v2")
            subprocess.run(["gcc", "-I" + os.path.join(ROOT, "common"), os.path.join(HERE, "payload_to_v2.c"),
                            os.path.join(ROOT, "common", "twlhd_v2_write.c"), os.path.join(ROOT, "common", "twlhd_v2_parse.c"),
                            "-o", exe], check=True, capture_output=True)
            src = os.path.join(tmp, "bad.bin")
            write_file(src, bytes(400))
            r = subprocess.run([exe, src, os.path.join(tmp, "o.bin")], capture_output=True, text=True)
            self.assertNotEqual(r.returncode, 0)


if __name__ == "__main__":
    unittest.main()
