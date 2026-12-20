# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
"""Assemble Simurgh. Loader wrapper adapted from Felucca tools/build.py."""
import hashlib
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import lz4blk

LOADER_LOAD = 0x01C0A800
LOADER_NAME = b"usb_hid_ota.bin"    # the file name the SPL looks for
# ---- update loader

def crc16(d, c=0):
    for b in d:
        c ^= b << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) if c & 0x8000 else c << 1
        c &= 0xFFFF
    return c


def ldr_head(dcrc, a, b, attr, name):
    body = struct.pack("<HIIBBH16s", dcrc, a, b, attr, 0, 0, name)
    return struct.pack("<H", crc16(body)) + body


def ldr_wrap(image):
    """ota.bin = outer JLFS head (32 B) + inner head (32 B, load address) +
    blocks [clen u32][dlen u32][LZ4 block], dlen 4096 except the last"""
    blocks = bytearray()
    for i in range(0, len(image), 4096):
        raw = image[i:i + 4096]
        c = lz4blk.compress(raw)
        if len(c) > 4096 or lz4blk.decompress(c) != raw:
            raise SystemExit(f"loader: block {i // 4096} does not compress below 4096 B")
        blocks += struct.pack("<II", len(c), len(raw)) + c
    inner = ldr_head(crc16(image), len(image), LOADER_LOAD, 0, LOADER_NAME)
    body = inner + bytes(blocks)
    return ldr_head(crc16(body), 0x20, len(body), 0x41, LOADER_NAME) + body


build = Path("build")
symbols = (build / "symbols").read_text()


def address(name):
    return int(re.search(r"^([0-9a-f]+) .*\s" + name + "$", symbols, re.M)[1], 16)


start = address("_start")
assert start == 0x02000120
app = bytearray((build / "text.bin").read_bytes())
for name, loc in [("ram_text", "_rt_load"), ("data", "_data_load")]:
    offset = address(loc) - start
    assert offset >= len(app)
    app += b"\xff" * (offset - len(app)) + (build / (name + ".bin")).read_bytes()
assert 0 < len(app) <= 0x8DFBC
assert address("_bss_end") <= address("_guard0")
print(f"App {len(app)} / {0x8DFBC} bytes, RAM {address('_bss_end')-0x1c08000} / 442368 bytes")
loader = (build / "loader.bin").read_bytes()
assert 0 < len(loader) <= 0x14000 and b"FELUCCA-LOADER-1" in loader
(build / "ota.bin").write_bytes(ldr_wrap(loader))
(build / "app.bin").write_bytes(app)
release = build / "release"
release.mkdir(exist_ok=True)
product = re.search(r'#define FELUCCA_ID "(.*?)"', Path("src/device.c").read_text())[1]
assert product.encode() in app
package = release / "simurgh.fwsc"
subprocess.run([sys.executable, "bsp/tools/fm1pkg.py", build / "app.bin", build / "ota.bin",
                package, "--product", product], check=True)
data = package.read_bytes()
assert all(data[48*i+47] == ord(c)+i+1 for i,c in enumerate(product))
assert data.endswith((build / "ota.bin").read_bytes())
(release / "SHA256SUMS").write_text(hashlib.sha256(data).hexdigest() + "  simurgh.fwsc\n")
for file in ["LICENSE", "assets/field.csv", "bsp/NOTICE",
             "bsp/LICENSES/Apache-2.0.txt", "bsp/LICENSES/GPL-3.0-only.txt"]:
    shutil.copy(file, release)
shutil.copy("bsp/LICENSE", release / "MPL-2.0.txt")
# The release keeps the recording log and board notices beside the package.
credits = Path("CREDITS.md").read_text().replace("assets/field.csv", "field.csv")
(release / "CREDITS.md").write_text(credits.replace("bsp/NOTICE", "NOTICE"))

# Verify the two directory records and the on-device payload offline.
sys.path.insert(0, str(Path("bsp/tools").resolve()))
import fm1pkg

raw = b"".join(data[i:i+47] for i in range(0, 960, 48)) + data[960:]
header = bytearray(raw[:64])
fm1pkg.enc(header, 0, 64)
hcrc, dcrc, size, entries = struct.unpack_from("<HHIH", header)
assert size == len(raw) and entries == 2
assert hcrc == fm1pkg.crc16(header[2:]) and dcrc == fm1pkg.crc16(raw[64:224])
for i, filename in enumerate([b"flash.bin", b"ota.bin"]):
    entry = bytearray(raw[64+80*i:144+80*i])
    fm1pkg.enc(entry, 0, 80)
    check, _, off, size = struct.unpack_from("<HHII", entry, 4)
    assert entry[64:].rstrip(b"\x00") == filename
    payload = raw[off:off+size]
    assert len(payload) == size and check == fm1pkg.crc16(payload)
    if i == 0:
        area = bytearray(payload[0x4000:])
        fm1pkg.sfc(area, 0, len(area), 0, fm1pkg.KEY)
        assert area[0x120:0x120+fm1pkg.APP_SLOT] == app.ljust(fm1pkg.APP_SLOT, b"\xff")
    else:
        assert payload == (build / "ota.bin").read_bytes()
print("Verified the package header, directory, checksums, application and update loader.")
