import struct
n = open("twlbg.cxi", "rb").read()
exh = n[0x200:0x200+0x800]
aci = exh[0x200:0x400]
irq = []
svc = {}
for i in range(28):
    v, = struct.unpack("<I", aci[0x170+4*i:0x174+4*i])
    if v == 0xFFFFFFFF: continue
    if (v >> 28) == 0xE:
        irq += [(v >> (7*k)) & 0x7F for k in range(4) if ((v >> (7*k)) & 0x7F) != 0x7F]
    elif (v >> 27) == 0x1E:
        svc[(v >> 24) & 7] = v & 0xFFFFFF
    else:
        print("other descriptor %08x" % v)
print("interrupts:", sorted(set(irq)), [hex(x) for x in sorted(set(irq))])
allowed = [32*i + b for i, m in sorted(svc.items()) for b in range(24) if m >> b & 1]
print("svc allowed (%d):" % len(allowed), [hex(x) for x in allowed])
print("resource limit / storage / service bytes:", aci[0x10:0x30].hex(), aci[0x30:0x50].hex()[:16], aci[0x50:0x70].hex())
