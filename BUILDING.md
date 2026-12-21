# Building Simurgh

Run these commands at the repository root. The WAVs are included. Building,
testing and rendering previews are offline operations once the tools are installed.

- `make test` uses Python 3 and a host C11 compiler with AddressSanitizer and UndefinedBehaviorSanitizer.
- `make preview` writes a performance to `build/Flight.wav`, a drone study to `build/Valleys.wav`, isolated bird echoes to `build/Echoes.wav` and three flock settings to `build/Chorus.wav`. It renders the 240 × 240 screen designs to `build/flock.png` and `build/guide.png`. The key controls are shown in `build/controls.png`. The README panorama in `build/github.png` uses the same drawing code as the LCD.
- `make preview` also captures the flock at midnight in `build/night.png` and four times of day in every valley in `build/cycle.png`. Compare the landscapes without birds at dusk and midnight in `build/landscapes.png`. With FFmpeg installed, `make cycle` renders a silent 8× time-lapse to `build/cycle.mp4`.
- `make idle` uses FFmpeg to show the woodpecker, hummingbird and mallard side by side in `build/idle.mp4` and all 30 species in `build/flock.mp4`. Both silent previews use the display's 90 ms frame interval.
- `make preview` also writes `build/Styles.wav`. Listen for Drone at 0 seconds, Song at 5, Harp at 17, Bells at 29 and the return to Drone at 41.
- `make performance` uses FFmpeg to capture all 30 portraits with their calls and a full Roam cycle in `build/performance.mp4`. Screen and stereo sound come from the same playback run.
- `make themes` uses FFmpeg to compare the opening of each valley's Song at noon and midnight in `build/themes.mp4`. It also records Quest for a full two minutes in `build/day-night.mp4`, with the music and sky running together at normal speed.
- `make journey` records a complete fourteen-minute circuit in Song with two chorus birds, plus six seconds back in Quest, to `build/journey.mp4`. For a shorter listen, `make build/crossings.mp4` renders just the seven transitions at different times of day. Both use FFmpeg and run at normal speed.
- `make firmware` writes `build/release/simurgh.fwsc` and checksums. It never contacts a device.

## RemoteFM1

Run `make rfm1` in a Git checkout with Python 3, a native C compiler and Zig 0.13.0.
Set `ZIG` to the executable if needed. The build fetches the FM1VST revision
pinned in [tools/rfm1.py](tools/rfm1.py), or uses a matching checkout at
`FM1VST`. It checks `build/rfm1/simurgh-1.1.1.rfm1` and exercises audio, the
screen, MIDI, Journey and page labels in the wasm3 runner. The module embeds
the recording log, credits, licenses and Git revision.

The host starts in the silent guide. The first white key outside the chorus
editor or a MIDI note from 48 to 77 can also start playback. After STOP, use
PLAY to resume. The hardware still requires PLAY from power-on.

## The Firmware Hub

Run `make fmhub` with the toolchain below to rebuild the firmware, render the
screen and check the [card](fmhub.json) against the [Hub guide](https://thefirmwarehub.com/fmhub.md).
When the artwork changes, run `make preview` and review `build/fmhub.png` and
`build/github.png` before copying them to `doc/media/`. The build leaves the
tracked pictures alone.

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

Each valley passes from dawn through daylight, dusk and moonlight every two
minutes. All seven follow the same clock from power-on, even while silent.
Switching valleys preserves the time of day. The next beat introduces the
new theme while the last notes of the old one ring out.

To hear the cycle, select **Song** and stay in one valley. Harp notes
fill the gaps as the sun rises. Around dusk the accompaniment recedes,
then bells begin to answer the melody. By midnight the tempo is slower,
the strings are darker and the notes ring longer. The harp and bell styles
keep their own lead part. When that instrument would normally accompany
the tune, the Song part answers instead.

Each portrait moves even when the instrument is stopped. Watch for three quick
taps from the woodpecker, a hover and dart from the hummingbird, or a slow
tail lift from the magpie. The loon, mallard, goose and coot paddle against
the current. During a call, each bird opens its bill with the recorded
syllables. The head follows a little more slowly. Echoes, other birds and
the music leave its bill still. The LCD updates every 90 ms, so very fast
trills can span a single frame.

| Valley | Landscape | Listen for |
| --- | --- | --- |
| Quest | Mountain lake framed by cypresses | A climb in 7/8 grouped 3+2+2 |
| Love | Flowering tree over a poppy meadow | A swaying, descending line in 6/8 |
| Knowledge | Forest clearing with drifting lights | A five-note pulse with a repeated question, each time a step higher |
| Detachment | Sandstone mesas above dunes | Long pauses and a semitone falling home in 9/8 |
| Unity | Two waterfalls feeding one pool | Paired phrases that turn back toward one another in 8/8 |
| Wonder | Snow falling on alpine peaks | Leaps around a raised fourth in 11/8 |
| Vanishing | Stone spires fading into fog | A descending figure in 4/8 that loses a note on each return |

### Journey

Press **SEQ** to begin in the current valley at the current time of day.
The SEQ light comes on and a gold star under the valley name marks your
place among the seven valleys above. After two minutes of playback you
reach the next one. Vanishing leads back to Quest, and the fourteen-minute
circuit repeats. You can also arm Journey while stopped and press PLAY to
begin. STOP pauses travel while the sky keeps moving.

Each crossing takes eight seconds, four on either side of the change of
name. As the landscapes dissolve, the wind, stream and forest recordings
blend together. The low strings hold a root and fifth while the upper
strings fade, retune and return. The new theme enters on the next beat,
with the previous phrase still ringing.

Journey works with any music style, including Roam. REC adds the local
flock after each crossing. If you picked the birds yourself, they travel
with you. Press **SEQ** again to stay in the named valley. Turning
**PRESETS** or pressing **black keys 1–7** ends Journey and goes straight
to your choice.

### Music styles

Tap the **last black key** to move down this list, then back to Drone.
SELECT still browses the birds. You can choose a style while stopped.
During playback the parts fade across one another over about two seconds.

| Style | What you hear |
| --- | --- |
| Drone | Sustained strings with the valley's melody traced slowly in the upper pulse |
| Song | A connected melody with a slight vibrato on held notes |
| Harp | Plucked broken chords alternating across the stereo field |
| Bells | Spaced strikes with long, overlapping tails |
| Roam | Drone, Song, Harp and Bells in sequence, 20 seconds each |

The style appears beside the tone colour. A gold star marks Roam, which
starts on Drone each time you press PLAY. The melodic parts share a beat
and follow the valley's scale. Turning PRESETS or changing ROOT lets notes
already ringing finish at their original pitch. The melody softens when
a bird calls and comes forward again in the gaps.

### Playing the instrument

FX cycles through five pages for K1–K4. EDIT jumps to CHORUS and back.
The four knobs run from left to right.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| MIX | Overall music level | Field recordings | Echo level | Human sounds |
| TONE | Root note | Brightness | Swell speed | Resonance after a bird call |
| WEAVE | Pulse or melody level | Pulse or melody tempo | Pitch drift | Octave spread |
| ECHO | Minimum gap in ms | Maximum gap in ms | Repeats (1–4) | Brightness of reflections |
| CHORUS | Birds (0–6) | Call rate | Distance | Chance of a reply |

ALGORITHM selects Silk, Reed, Glass or Choir for the underlying drone.
PRESETS selects a valley, each with a different meter, mode and flock.
Turn PULSE down to zero to leave just the sustained backing. In the melodic
styles, RATE sets the underlying tempo from 48 to 148 beats per minute.
The sky gradually speeds that pulse up by about 7% at noon and slows it
down by about 21% at midnight.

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
