"""Prints peak(a) / peak(b) of two WAV files (16/24/32-bit PCM or 32-bit float).

Used by the script case "param" (P38, T-RUN-08).
"""
import struct
import sys


def peak(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise SystemExit(f"{path}: not a WAV file")
    pos, fmt, bits, samples = 12, None, 0, b""
    while pos + 8 <= len(data):
        cid, size = data[pos:pos + 4], struct.unpack("<I", data[pos + 4:pos + 8])[0]
        body = data[pos + 8:pos + 8 + size]
        if cid == b"fmt ":
            fmt, bits = struct.unpack("<H", body[:2])[0], struct.unpack("<H", body[14:16])[0]
            if fmt == 0xFFFE:  # WAVE_FORMAT_EXTENSIBLE: the sub-format's first two bytes
                fmt = struct.unpack("<H", body[24:26])[0]
        elif cid == b"data":
            samples = body
        pos += 8 + size + (size & 1)
    best = 0.0
    if fmt == 3 and bits == 32:
        for (v,) in struct.iter_unpack("<f", samples[: len(samples) // 4 * 4]):
            best = max(best, abs(v))
    elif fmt == 1 and bits in (16, 24, 32):
        n = bits // 8
        full = float(1 << (bits - 1))
        for i in range(0, len(samples) - n + 1, n):
            best = max(best, abs(int.from_bytes(samples[i:i + n], "little", signed=True)) / full)
    else:
        raise SystemExit(f"{path}: format {fmt} / {bits} bits not handled")
    return best


a, b = peak(sys.argv[1]), peak(sys.argv[2])
if b == 0:
    raise SystemExit(f"{sys.argv[2]}: silent")
print(f"{a / b:.4f}")
