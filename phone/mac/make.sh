# Makes `web/mac/launcher`, the program inside a game for a Mac, for both kinds of processors.
# Needs zig (pip install ziglang).
set -e
cd "$(dirname "$0")"
OUT=${1:-out}; ZIG=${ZIG:-python3 -m ziglang}
mkdir -p "$OUT"
for a in x86_64 aarch64; do $ZIG cc -target $a-macos.11.0 -O2 -s -Wall -Wno-unused-parameter -o /tmp/launcher.$a app.c; done
python3 - "$OUT/launcher" <<'P'
import struct, sys
parts = [(0x01000007, 3, 12, open("/tmp/launcher.x86_64", "rb").read()), (0x0100000C, 0, 14, open("/tmp/launcher.aarch64", "rb").read())]
head, body, at = struct.pack(">II", 0xCAFEBABE, len(parts)), b"", 16384
for cpu, sub, align, data in parts:
    head += struct.pack(">IIIII", cpu, sub, at, len(data), align)
    body += data + b"\0" * (-len(data) % 16384)
    at += len(data) + -len(data) % 16384
open(sys.argv[1], "wb").write(head + b"\0" * (16384 - len(head)) + body)
P
rm -f /tmp/launcher.x86_64 /tmp/launcher.aarch64
