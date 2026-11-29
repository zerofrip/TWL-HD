import struct, sys
d = open(sys.argv[1], "rb").read()
print("magic", d[:4], "size", len(d))
bp, e11, e9 = struct.unpack("<III", d[4:16])
print("boot priority %d  arm11 entry %#010x  arm9 entry %#010x" % (bp, e11, e9))
for i in range(4):
    off, addr, size, method = struct.unpack("<IIII", d[0x40 + i*0x30: 0x40 + i*0x30 + 16])
    if size:
        print("section %d: offset %#x  load %#010x  size %#x  copy %s  first bytes %s" % (i, off, addr, size, ("NDMA","XDMA","CPU memcpy")[method] if method < 3 else method, d[off:off+8].hex()))
