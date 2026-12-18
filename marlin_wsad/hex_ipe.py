"""Make an IPE-friendly hex: upper 128 KB mirrors the lower 128 KB.
PICkit 5 / IPE reads ATmega2560 flash above 128 KB wrapped to address 0, so its
verify only passes when the upper half equals the lower half.
Usage: python -I hex_ipe.py input.hex output.hex
"""
import sys

base = 0; mem = {}
for line in open(sys.argv[1]):
    s = line.strip()
    if not s:
        continue
    b = bytes.fromhex(s[1:]); n, a, t = b[0], (b[1] << 8) | b[2], b[3]; d = b[4:4 + n]
    if t == 4: base = ((d[0] << 8) | d[1]) << 16
    elif t == 2: base = ((d[0] << 8) | d[1]) << 4
    elif t == 0:
        for i, x in enumerate(d): mem[base + a + i] = x
if max(mem) >= 0x20000:
    sys.exit("Firmware larger than 128 KB - mirroring not possible")
img = bytearray(b'\xff' * 0x20000)
for a, x in mem.items(): img[a] = x
full = img + img
out = []
for seg in range(4):
    rec = bytes([2, 0, 0, 4, seg >> 8, seg & 0xFF])
    out.append(':' + rec.hex().upper() + '%02X' % ((-sum(rec)) & 0xFF))
    for off in range(0, 0x10000, 16):
        chunk = full[seg * 0x10000 + off:seg * 0x10000 + off + 16]
        if chunk == b'\xff' * 16:
            continue
        rec = bytes([16, off >> 8, off & 0xFF, 0]) + chunk
        out.append(':' + rec.hex().upper() + '%02X' % ((-sum(rec)) & 0xFF))
out.append(':00000001FF')
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')
print('firmware bytes:', len(mem), 'max address:', hex(max(mem)))
