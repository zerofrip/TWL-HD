#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Decodes the pages of a recording from screen grabs and writes the payload.

    python3 tools/screen_channel/decode_grabs.py <dir with g_*.png (400x240 crops)> <payload out>

Grabs without the header row are skipped, a page counts once its CRC is right. Exit status 0 when every page was found.
"""

import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pages  # noqa: E402


def main(argv):
    if len(argv) != 3:
        print(__doc__)
        return 2
    from PIL import Image
    found = {}
    seen = set()
    stat = {"no_header": 0, "crc_ok": 0, "crc_bad": 0}
    for f in sorted(glob.glob(os.path.join(argv[1], "g_*.png"))):
        im = Image.open(f).convert("RGB")
        n = pages.page_number(im, pages.CAPTURE)
        if n is None:
            stat["no_header"] += 1
            continue
        key = hash(im.tobytes())
        if key in seen:
            continue
        seen.add(key)
        number, count, data, ok = pages.check_page(pages.decode_page(im, pages.CAPTURE))
        stat["crc_ok" if ok else "crc_bad"] += 1
        if ok and number == n and number not in found:
            found[number] = data
    print(stat, "pages found:", len(found))
    payload = pages.assemble(found)
    if payload is None:
        print("pages missing or no payload header")
        return 1
    with open(argv[2], "wb") as f:
        f.write(payload)
    info = pages.parse_payload(payload)
    print("payload %d bytes: swap %d, %d entries, %d textures" % (len(payload), info["seq"], len(info["entries"]), len(info["textures"])))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
