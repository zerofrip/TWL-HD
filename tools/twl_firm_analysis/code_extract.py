import struct, sys
n = open("twlbg.cxi", "rb").read()
ex = n[0xA00:0xA00 + 0x13b000]
files = []
for i in range(10):
    name = ex[i*16:i*16+8].rstrip(b"\0"); off, size = struct.unpack("<II", ex[i*16+8:i*16+16])
    if size: files.append((name.decode(), off, size)); print("exefs file", name, hex(off), hex(size))
code = None
for nm, off, size in files:
    if nm == ".code": code = ex[0x200 + off: 0x200 + off + size]
def blz(c):
    top, orig_bottom = struct.unpack("<II", c[-8:])
    dsize = len(c) + orig_bottom
    out = bytearray(dsize); out[:len(c)] = c
    o = dsize; idx = len(c) - (top >> 24); stop = len(c) - (top & 0xFFFFFF)
    while idx > stop:
        ctrl = c[idx - 1]; idx -= 1
        for _ in range(8):
            if idx <= stop or o <= 0: break
            if ctrl & 0x80:
                idx -= 2
                seg = c[idx] | (c[idx + 1] << 8)
                ssize = ((seg >> 12) & 15) + 3
                soff = (seg & 0xFFF) + 2
                for _ in range(ssize):
                    out[o - 1] = out[o + soff]; o -= 1
            else:
                idx -= 1; o -= 1; out[o] = c[idx]
            ctrl = (ctrl << 1) & 0xFF
    return bytes(out)
d = blz(code)
print("decompressed .code: %#x bytes (compressed %#x), expected text+ro+data = %#x" % (len(d), len(code), 0x4720c + 0x163088 + 0x4bc))
open("twlbg_code.bin", "wb").write(d)
