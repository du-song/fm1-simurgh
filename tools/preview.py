# SPDX-License-Identifier: AGPL-3.0-only
"""Write previews from the C engine without additional audio or graphics libraries."""
import struct
import wave
import zlib
from pathlib import Path


def chunk(kind, data):
    return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data))


def png(path, width, height, scans, zoom):
    data = bytearray()
    for scan in scans:
        line = b"".join(scan[x:x+3]*zoom for x in range(0,len(scan),3))
        data.extend((b"\0"+line)*zoom)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n"
        +chunk(b"IHDR",struct.pack(">2I5B",width*zoom,height*zoom,8,2,0,0,0))
        +chunk(b"IDAT",zlib.compress(data,9))+chunk(b"IEND",b""))


def picture(path, ids, columns, zoom, rows=240):
    frames = [Path(f"build/lcd{i:02}.rgb").read_bytes() for i in ids]
    scans = (b"".join(frame[y*720:y*720+720] for frame in frames[row:row+columns])
             for row in range(0,len(ids),columns) for y in range(rows))
    png(path,240*columns,rows*len(ids)//columns,scans,zoom)


cover = Path("build/cover.rgb").read_bytes()
stride = 402*3
png("build/github.png",402,134,(cover[i:i+stride] for i in range(0,len(cover),stride)),4)
picture("build/simurgh.png",[0,17,14],3,2)
picture("build/flock.png",range(30),6,1)
picture("build/night.png",range(40,70),6,1)
picture("build/cycle.png",range(70,98),4,1)
picture("build/landscapes.png",range(100,114),2,2,138)
picture("build/guide.png",[30],1,2)
picture("build/conference.png",[31],1,2)
picture("build/controls.png",[30,0,33,34],2,2)
picture("build/chorus.png",[35,36],2,2)
picture("build/fmhub.png",[35],1,1)
for filename in ("Flight", "Valleys", "Echoes", "Chorus", "Styles"):
    with wave.open(f"build/{filename}.wav","wb") as wav:
        wav.setparams((2,2,44100,0,"NONE","PCM"))
        wav.writeframes(Path(f"build/{filename.lower()}.pcm").read_bytes())
