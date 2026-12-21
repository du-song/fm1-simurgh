# SPDX-License-Identifier: AGPL-3.0-only
.PHONY: firmware test preview cycle idle performance themes journey fmhub
firmware: build/bank.h
	sh tools/build.sh

build/bank.h: tools/bank.py assets/field.csv $(wildcard assets/*.wav)
	mkdir -p build
	python3 tools/bank.py

HOST = $(CC) -std=c11 -Wall -Wextra -Werror -Ibuild -Isrc
test: build/bank.h
	$(HOST) -O1 -g -fsanitize=address,undefined tests/listen.c -o build/test
	build/test
	build/test music-test
	build/test theme-test
	build/test journey-test

build/listen: build/bank.h tests/listen.c $(wildcard src/*.h)
	$(HOST) -O2 tests/listen.c -o build/listen

preview: build/listen
	build/listen preview
	build/listen styles
	python3 tools/preview.py

LCD_VIDEO = ffmpeg -v error -y -f rawvideo -pix_fmt rgb24
MP4 = -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart

cycle: build/listen
	build/listen cycle | $(LCD_VIDEO) -s 720x240 -r 20 -i - \
	    -vf scale=1440:480:flags=neighbor $(MP4) build/cycle.mp4

idle: build/listen
	build/listen idle | $(LCD_VIDEO) -s 720x240 -r 100/9 -i - \
	    -vf scale=1440:480:flags=neighbor $(MP4) build/idle.mp4
	build/listen flock | $(LCD_VIDEO) -s 1440x800 -r 100/9 -i - $(MP4) build/flock.mp4

performance: build/performance.mp4
themes: build/themes.mp4 build/day-night.mp4
journey: build/journey.mp4 build/crossings.mp4

build/performance.mp4 build/themes.mp4 build/day-night.mp4 build/journey.mp4 build/crossings.mp4: build/%.mp4: build/listen
	build/listen $* | $(LCD_VIDEO) -s 240x240 -r 100/9 -i - \
	    -vf scale=720:720:flags=neighbor $(MP4) build/$*-screens.mp4
	ffmpeg -v error -y -i build/$*-screens.mp4 -f s16le -ar 44100 -ac 2 -i build/$*.pcm \
	    -c:v copy -c:a aac -b:a 192k -movflags +faststart $@

fmhub: firmware preview
	python3 tools/hub.py

.PHONY: rfm1
rfm1: build/bank.h
	python3 tools/rfm1.py
