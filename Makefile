# SPDX-License-Identifier: AGPL-3.0-only
.PHONY: firmware test preview fmhub
firmware: build/bank.h
	sh tools/build.sh

build/bank.h: tools/bank.py assets/field.csv $(wildcard assets/*.wav)
	mkdir -p build
	python3 tools/bank.py

HOST = $(CC) -std=c11 -Wall -Wextra -Werror -Ibuild -Isrc
test: build/bank.h
	$(HOST) -O1 -g -fsanitize=address,undefined tests/listen.c -o build/test
	build/test

preview: build/bank.h
	$(HOST) -O2 tests/listen.c -o build/listen
	build/listen preview
	python3 tools/preview.py

fmhub: firmware preview
	python3 tools/hub.py
