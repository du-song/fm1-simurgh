#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
set -eu
tc=$JIELI_TOOLCHAIN
cc() { "$tc/pi32v2/bin/clang" -target pi32v2 "$@"; }
link() { "$tc/pi32v2/bin/ld" --gc-sections -e _start "$@"; }
compile() {
    cc "${3:--Os}" -ffunction-sections -fno-builtin -Wall -Wno-unused-function \
        -Ibsp/chip -Ibsp/boards/fm1 -Ibuild -c "$1" -o "$2"
}
for part in crt0 fm1_vec fm1_isr; do
    cc -c "bsp/chip/$part.S" -o "build/$part.o"
done
compile src/device.c build/device.o -Oz
link -T src/app.ld build/crt0.o build/fm1_vec.o build/fm1_isr.o build/device.o -o build/app.elf
for section in text ram_text data; do
    "$tc/common/bin/objcopy" -O binary -j ".$section" build/app.elf "build/$section.bin"
done
"$tc/common/bin/objdump" -t build/app.elf > build/symbols
cc -c bsp/loader/crt0_ldr.S -o build/start.o
compile bsp/loader/loader.c build/loader.o
link -T bsp/loader/loader.ld build/start.o build/loader.o -o build/loader.elf
"$tc/common/bin/objcopy" -O binary -j .text build/loader.elf build/loader.bin
