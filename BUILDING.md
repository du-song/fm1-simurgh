# Building Simurgh

Run these commands at the repository root. The WAVs are included. Building,
testing and rendering previews are offline operations once the tools are installed.

- `make test` uses Python 3 and a host C11 compiler with AddressSanitizer and UndefinedBehaviorSanitizer.
- `make preview` writes a performance to `build/Flight.wav`, a drone study to `build/Valleys.wav`, isolated bird echoes to `build/Echoes.wav` and three flock settings to `build/Chorus.wav`. It renders the 240 × 240 screen designs to `build/flock.png` and `build/guide.png`. The key controls are shown in `build/controls.png`.
- `make firmware` writes `build/release/simurgh.fwsc` and checksums. It never contacts a device.

## The Firmware Hub

Run `make fmhub` with the toolchain below to rebuild the firmware, render the
screen and check the [card](fmhub.json) against the [Hub guide](https://thefirmwarehub.com/fmhub.md).
If the screen changes, review `build/fmhub.png` before copying it to
`doc/media/fmhub.png`. The check leaves the tracked picture alone.

Attach `build/release/simurgh.fwsc` directly to the GitHub release alongside
`build/release/SHA256SUMS` and `build/Simurgh-FM1.zip`. The ZIP includes the
recording log and notices. Nothing is uploaded by the build.

## Toolchain

Set `JIELI_TOOLCHAIN` to the root of the JieLi Linux toolchain containing
`pi32v2/bin/clang` and `common/bin/objcopy`. The tested version is
`jieli-linux-toolchains-20260730.1`. Use Linux x86-64 or Docker with the
`linux/amd64` image `debian:bookworm-slim` already available locally.

Set `AC79_SDK` to the [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK)
root (tested revision `d179b4484759423312073f5fbb232501aa491047`).
The package builder reads `uboot.boot`, `cfg_tool.bin` and `cfg/eq_cfg_hw.bin`
from `cpu/wl82/tools`. The package includes the SDK files. Keep the notices in
the release directory with it.

## Field recordings

To revisit the edits, run `python3 tools/extract.py` with NumPy, SciPy,
FFmpeg and curl. This optional step downloads the sources listed in
[the field log](assets/field.csv) and replaces the WAVs. If you change a cut,
check the corresponding syllable boundary in `tools/bank.py`.

## Listening

Simurgh starts silent in the Field Guide. PLAY/STOP switches the entire
instrument on and off. HOME toggles the guide. The physical PLAY light breathes
when stopped and stays on during playback. The bottom strip shows PRESS PLAY TO UNMUTE while stopped
and a mint keyboard during playback. Cream marks calls, gold the valley and rust a human sound.

FX cycles through five pages for K1–K4. EDIT jumps to CHORUS and back.
The four knobs run from left to right.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| MIX | Drone level | Field recordings | Echo level | Human sounds |
| DRONE | Root note | Brightness | Swell speed | Resonance after a bird call |
| WEAVE | Pulse level | Pulse speed | Pitch drift | Octave spread |
| ECHO | Minimum gap in ms | Maximum gap in ms | Repeats (1–4) | Brightness of reflections |
| CHORUS | Birds (0–6) | Call rate | Distance | Chance of a reply |

ALGORITHM selects Silk, Reed, Glass or Choir. PRESETS selects a valley, each
with a different meter, mode and flock. Turn PULSE down to zero for sustained
tones alone.

REC toggles the automatic chorus. Its light stays on while enabled, even
when stopped. Switching it on opens CHORUS. You can also use EDIT to set up
the flock in silence. Press PLAY to listen.

On CHORUS, tap any of the first fifteen white keys to add or remove a bird.
OCT switches banks. The last white key plays the selection. Elsewhere the
white keys play as usual. While editing or running the chorus, members glow
steadily and singing birds shine brighter. The display shows the selected
bird's membership and warns FULL at six if another bird would have to leave.

K1 removes the most recent additions first and draws new birds from the
current valley. A hand-picked flock stays together across valley changes,
STOP and REC toggles until power off. Set K1 to zero and turn it back up
to return to the valley's own flock.

Each bird has a perch, a pace and a rest after each phrase. Adding birds
keeps the others in place. RATE shortens the rests. FAR softens the next calls and rolls off
high frequencies. REPLY invites another bird to sing across the valley after
a short pause. With one bird, there is no answer. Louder human sounds leave
more space between calls. The ECHO page controls reflections separately.

Each bird reflection takes a fresh interval between 50 and 990 ms within
the two limits. Equal limits give a steady rhythm. The echoes trade sides
and grow softer with distance. When the ten return voices fill up, the
quietest pending echoes make way for stronger ones.

Incoming USB MIDI notes 48 through 77 address the birds in bank order.
A tap plays a phrase. Holding a note gives the bird time to answer.
