import struct, sys
fw = open(sys.argv[1], "rb").read()
ncch = fw[0x200:0x200 + 0x13ba00]
assert ncch[0x100:0x104] == b"NCCH"
size_units, = struct.unpack("<I", ncch[0x104:0x108])
tid, = struct.unpack("<Q", ncch[0x108:0x110])
print("content size %#x, title id %016x, product code %s" % (size_units*0x200, tid, ncch[0x150:0x160].rstrip(b"\0")))
exh_size, = struct.unpack("<I", ncch[0x180:0x184])
flags = ncch[0x188:0x190]
print("exheader size %#x, flags %s" % (exh_size, flags.hex()))
for name, off in (("plain", 0x190), ("logo", 0x198), ("exefs", 0x1A0), ("romfs", 0x1B0)):
    o, s = struct.unpack("<II", ncch[off:off+8])
    print("%s offset %#x size %#x" % (name, o*0x200, s*0x200))
exh = ncch[0x200:0x200 + 0x800]
print("exheader name %r" % exh[:8].rstrip(b"\0"))
print("flags/sci: compress code = %d, sd app = %d" % (exh[0xD] & 1, (exh[0xD] >> 1) & 1))
text = struct.unpack("<III", exh[0x10:0x1C]); ro = struct.unpack("<III", exh[0x20:0x2C]); data = struct.unpack("<III", exh[0x30:0x3C])
print("text addr %#x pages %#x size %#x | ro %#x pages %#x size %#x | data %#x pages %#x size %#x" % (*text, *ro, *data))
print("bss size %#x, stack size %#x" % struct.unpack("<II", exh[0x3C:0x44]) if False else "bss %#x" % struct.unpack("<I", exh[0x3C:0x40])[0])
print("stack size %#x" % struct.unpack("<I", exh[0x1C:0x20])[0])
# ARM11 local system caps at +0x200 of exheader (access control info): title id, core version, flags, ...
aci = exh[0x200:0x400]
tid2, = struct.unpack("<Q", aci[0:8])
print("ACI title id %016x, flag %s, priority %d, affinity mask %#x" % (tid2, aci[0x8:0xC].hex(), aci[0xE], aci[0xD] if False else aci[0xD]))
print("ARM11 kernel caps (descriptors):")
for i in range(28):
    v, = struct.unpack("<I", aci[0x170 + 4*i:0x174 + 4*i])
    if v != 0xFFFFFFFF:
        print("  %02d: %08x" % (i, v))
srv = aci[0x50:0x50 + 34*8]
names = [srv[i*8:(i+1)*8].rstrip(b"\0").decode("ascii", "replace") for i in range(34)]
print("service access:", [n for n in names if n])
open("twlbg.cxi", "wb").write(ncch)
