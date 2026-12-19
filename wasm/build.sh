#!/usr/bin/env bash
#
# Compiles the parser to WebAssembly, with wasm/rip.cpp as its way in:
# an ES module that exports createRollImageParser, and its .wasm beside it.
#
# Usage: wasm/build.sh [output directory, default bin/wasm]
# Needs Emscripten's em++ on the PATH (e.g. after `source emsdk_env.sh`).
#
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
out_dir="${1:-$root/bin/wasm}"
version="$(git -C "$root" describe --always --dirty 2>/dev/null || echo unknown)"

# The library as the Makefile builds it, from the files that start with a
# capital letter, and the MIDI library it uses.
sources=("$root"/src/[A-Z]*.cpp "$root"/external/midifile/src/*.cpp "$root/wasm/rip.cpp")

mkdir -p "$out_dir"
em++ -O3 -std=c++14 -fwasm-exceptions \
	-DROLL_IMAGE_PARSER_VERSION="\"$version\"" \
	-I"$root/include" -I"$root/external/midifile/include" \
	"${sources[@]}" \
	-sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createRollImageParser \
	-sENVIRONMENT=web,worker,node \
	-sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB \
	-sEXPORTED_RUNTIME_METHODS=HEAPU8,UTF8ToString \
	-o "$out_dir/roll-image-parser.mjs"

cp "$root/LICENSE.md" "$out_dir/LICENSE.md"
echo "Built $out_dir/roll-image-parser.{mjs,wasm} ($version)"
