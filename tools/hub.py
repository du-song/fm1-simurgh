# SPDX-License-Identifier: AGPL-3.0-only
"""Check the Simurgh card and bundle the release with its notices, offline."""
import hashlib
import json
import re
import zipfile
from pathlib import Path

build = Path("build")
release = build / "release"
card = json.loads(Path("fmhub.json").read_text())


def check(ok, message):
    if not ok:
        raise SystemExit(message)


for key, minimum, maximum in [("what", 20, 300), ("author", 2, 60), ("sounds", 1, 300)]:
    value = card[key]
    check(isinstance(value, str) and minimum <= len(value.strip()) <= maximum
          and not re.search(r"[<>{}`]|https?://|www\.", value, re.I),
          f"Check the length and plain text of {key}")
check(card["kinds"] in [[k] for k in ("synth", "groove", "drums", "chords", "tracker", "other")],
      "Choose one Hub category")
check(re.fullmatch(r"#[0-9a-fA-F]{6}", card["color"]), "Expected a hex colour")
check(card["sounds"].startswith(("public domain: ", "licensed: ", "CC0: ")),
      "Credit the field recordings")
if "verify" in card:
    check(re.fullmatch(r"hub-[a-f0-9]{8}", card["verify"]), "Check the submission code")

# This is the exact 240 x 240 capture from the host build, without scaling.
picture = Path(card["image"])
check(picture.resolve().is_relative_to(Path.cwd()) and picture.is_file(),
      "Card image must be in the repository")
check(picture.stat().st_size <= 300000 and picture.read_bytes() == (build / "fmhub.png").read_bytes(),
      "Review build/fmhub.png and update the card image if needed")

package = release / "simurgh.fwsc"
digest = hashlib.sha256(package.read_bytes()).hexdigest()
check((release / "SHA256SUMS").read_text().strip() == f"{digest}  {package.name}",
      "Firmware checksum mismatch")
files = ("simurgh.fwsc", "SHA256SUMS", "CREDITS.md", "field.csv",
         "LICENSE", "NOTICE", "MPL-2.0.txt", "Apache-2.0.txt", "GPL-3.0-only.txt")
archive = build / "Simurgh-FM1.zip"
with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as out:
    for name in files:
        out.write(release / name, name)
with zipfile.ZipFile(archive) as out:
    check(out.testzip() is None and out.read(package.name) == package.read_bytes(),
          "Check the ZIP and firmware")
print(f"Card checked. Release assets are {package}, {release / 'SHA256SUMS'} and {archive}.")
