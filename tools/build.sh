#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
set -eu
: "${JIELI_TOOLCHAIN:=$HOME/.jieli/toolchain}"
: "${AC79_SDK:=$HOME/fw-AC79_AIoT_SDK}"
export AC79_SDK JIELI_TOOLCHAIN
if [ "$(uname -sm)" = 'Linux x86_64' ]; then
    sh tools/target.sh
else
    docker run --rm --network none --platform linux/amd64 \
        -v "$PWD:/src:ro" -v "$PWD/build:/src/build" -w /src \
        -v "$JIELI_TOOLCHAIN:/tc:ro" -e JIELI_TOOLCHAIN=/tc \
        debian:bookworm-slim sh tools/target.sh
fi
python3 tools/package.py
