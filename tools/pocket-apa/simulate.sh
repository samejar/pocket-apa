#!/bin/bash
# Build Pocket APA's native 480x480 UI and render the Rust mock conversation.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
out="$root/build/pocket-simulator"
cd "$root/pocket-apa"
export CARGO_TARGET_DIR="${CARGO_TARGET_DIR:-$root/build/pocket-apa-host}"
export CARGO_HOME="${CARGO_HOME:-$root/build/phase1/cargo-home}"
cargo build --release --lib --bin pocket-demo --offline --locked
args=(-DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF)
if [[ -n "${LVGL_SOURCE_DIR:-}" ]]; then args+=("-DFETCHCONTENT_SOURCE_DIR_LVGL=$LVGL_SOURCE_DIR"); fi
cmake -S simulator -B "$out" \
    "-DPOCKET_RUST_ARCHIVE=$CARGO_TARGET_DIR/release/libpocket_apa.a" "${args[@]}"
cmake --build "$out" --parallel 8 --target muse_simulator
export MUSE_SIM_BOARD=mosaico
export POCKET_APA_SIM_PROVIDER=mock
scenes="$out/turn"
"$CARGO_TARGET_DIR/release/pocket-demo" "$scenes"
sim="$out/muse/muse_simulator"
for scene in "$scenes"/[0-9][0-9]-*.txt; do
    SDL_VIDEODRIVER=dummy "$sim" --headless --scenario "$scene" --run-ms 250 --screenshot "${scene%.txt}.ppm"
done
python3 "$root/pocket-apa/tests/check_frames.py" "$sim" "$scenes"
echo "Conversation frames: $scenes"
if [[ "${1:-}" == --interactive ]]; then
    export POCKET_APA_LIVE_MOCK=1
    exec "$sim" --scenario "$scenes/01-ready.txt"
fi
