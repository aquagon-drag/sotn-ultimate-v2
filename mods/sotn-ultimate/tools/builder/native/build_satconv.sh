#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# The builder's Saturn map converter: tools/saturn/assets as WebAssembly, one
# self-contained JS file for Node and the builder page (node/satconv.ts):
#   $MOD_WORK/builder/satconv/saturn_assets.js
# Needs emsdk 4.0.10 (as build.sh) and rustup's wasm32-unknown-emscripten
# target. Run it, and build.sh, again after tools/saturn/assets or satxa.c change.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
MOD_WORK=${MOD_WORK:-$HERE/../../../../../build/mod-work}
B=$(cd "$MOD_WORK/builder" && pwd)
set +u; source "${EMSDK:-$B/emsdk}/emsdk_env.sh" >/dev/null 2>&1; set -u
rustup target add wasm32-unknown-emscripten >/dev/null 2>&1
L=""
for a in MODULARIZE=1 EXPORT_NAME=SaturnAssets INVOKE_RUN=0 SINGLE_FILE=1 ALLOW_MEMORY_GROWTH=1 \
    ENVIRONMENT=web,node EXIT_RUNTIME=0 FORCE_FILESYSTEM=1 EXPORTED_RUNTIME_METHODS=callMain,FS,ENV; do
    L="$L -C link-arg=-s$a"
done
cd "$HERE/../../../../../tools/saturn/assets"
RUSTFLAGS="$L" cargo build --release --target wasm32-unknown-emscripten
R=target/wasm32-unknown-emscripten/release
mkdir -p "$B/satconv"
cp $R/saturn-assets.js "$B/satconv/saturn_assets.js" 2>/dev/null || cp $R/saturn_assets.js "$B/satconv/saturn_assets.js"
ls -la "$B/satconv/saturn_assets.js"
