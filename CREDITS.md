# Field notes

The [recording log](assets/field.csv) lists each cut in bank order, its recordist,
start time, duration, sample rate and source. The first thirty are bird recordings.
The last four are Black Canyon water, forest near Lawn Lake, Gem Lake wind and a market.

The National Park Service makes the recordings in its
[Yellowstone](https://www.nps.gov/yell/learn/photosmultimedia/soundlibrary.htm)
and [Rocky Mountain](https://www.nps.gov/romo/learn/photosmultimedia/soundlibrary.htm)
sound libraries available in the public domain. Thanks to Jennifer Jerrett,
MSU Acoustic Atlas, Peter Comley, Shan Burson, David Restivo and Jacob Job.
[Market recorded audio](https://commons.wikimedia.org/wiki/File:Market_recorded_audio.ogg)
by Aishatu98 is dedicated to the public domain under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
The market combines passages starting at 4, 37, 58 and 83 seconds.
Edits include filtering, level adjustment, fades, looping and mono conversion.
Please listen on headphones away from nesting birds.

## Code

Simurgh’s original code is licensed under the [GNU Affero General Public License
version 3 only](LICENSE) (AGPL-3.0-only). The [source repository](https://github.com/du-song/fm1-simurgh)
includes build instructions and the recording log. The recordings retain the
rights described above.

- The board support files in `bsp/`, `src/device.c` and `src/app.ld` are under
  MPL-2.0. They come from or adapt [felucca-bsp](https://github.com/hugelton/felucca-bsp/tree/34a15b91507691be3cec026fb39f41b902e8379a)
  by Leo Kuroshita and contributors. See bsp/NOTICE.
- The build tools `tools/lz4blk.py` and `tools/package.py` retain GPL-3.0-only.
  The LZ4 block codec and loader wrapping routines come from
  [Felucca](https://github.com/hugelton/Felucca/tree/f5b8b5d84fa322ec662f8918d78701a7366345d9).
- Firmware packages include three AC79 SDK files from JieLi Technology under
  Apache-2.0. The SDK is external to this repository.
