#!/bin/bash
# Build and inspect the Pocket APA product using the verified Phase 0 tools.
set -eo pipefail
umask 077
root=$(cd "$(dirname "$0")/../.." && pwd)
phase="$root/build/phase0"
out="$root/build/phase1/firmware-muse-voice"
project="$root/pocket-apa/firmware"
export IDF_TOOLS_PATH="$phase/espressif"
export PATH="$IDF_TOOLS_PATH/tools/cmake/4.0.3/CMake.app/Contents/bin:$IDF_TOOLS_PATH/tools/ninja/1.12.1:$(brew --prefix python@3.12)/libexec/bin:$PATH"
export IDF_COMPONENT_CONSTRAINT_FILES="$phase/mosaico-components.txt"
export IDF_COMPONENT_CONSTRAINTS="joltwallet/littlefs==1.23.4"
export IDF_COMPONENT_CACHE_PATH="$phase/component-cache"
if [[ -d "$phase/component-mirror" ]]; then
    export IDF_COMPONENT_LOCAL_STORAGE_URL="file://$phase/component-mirror"
fi
SOURCE_DATE_EPOCH=$(git -C "$root" show -s --format=%ct HEAD)
export SOURCE_DATE_EPOCH
source "$phase/esp-idf/export.sh"
set -u
cd "$root/pocket-apa"
triple=riscv32imafc-unknown-none-elf
[[ "$(rustc --version)" == "rustc 1.100.1 "* ]] || { echo 'Install Rust 1.100.1 for this build.' >&2; exit 1; }
[[ -d "$(rustc --print target-libdir --target "$triple")" ]] || { echo "Install rust-std for $triple." >&2; exit 1; }
utils="$phase/vibe/submodule/esp-mosaico-utils"
export CARGO_HOME="${CARGO_HOME:-$root/build/phase1/cargo-home}"
sdk="$root/esp32"
defaults="$sdk/sdkconfig.defaults;$sdk/devices/sdkconfig.muse;$sdk/devices/sdkconfig.muse-esp-mosaico;$sdk/devices/sdkconfig.muse-esp-mosaico-iris;$sdk/devices/sdkconfig.muse-esp-mosaico-vibe2"
defaults="$defaults;$sdk/devices/sdkconfig.muse-avatar-sync;$project/sdkconfig.spoken-calls"
idf.py --preview -C "$project" -B "$out" -DIDF_TARGET=esp32s31 -DMOSAICO_UTILS="$utils" \
    -DSDKCONFIG="$out/sdkconfig" -DSDKCONFIG_DEFAULTS="$defaults" reconfigure build
# Only the retained v2 layout verified in Phase 0 is supported by this product.
baseline="$phase/muse/esp32/build-muse-esp-mosaico-vibe2"
cmp "$baseline/partition_table/partition-table.bin" "$out/partition_table/partition-table.bin"
python="$phase/iris-python/bin/python"
"$python" - "$baseline/config/sdkconfig.json" "$out/config/sdkconfig.json" <<'PYCONFIG'
import json
import sys
with open(sys.argv[1]) as first, open(sys.argv[2]) as second:
    baseline, candidate = json.load(first), json.load(second)
expected = {
    **baseline, "MUSE_AVATAR_SYNC": True, "MUSE_AVATAR_DEPS": "y",
    "MUSE_AVATAR_ANIMATIONS": False, "MUSE_AVATAR_WHITE_MATTE": False, "MUSE_PIXEL_AVATAR": False,
    "MUSE_REALTIME_VOICE": True, "MUSE_STATIC_BUFFERS_IN_PSRAM": True,
    "MUSE_REALTIME_VOICE_APP_ID": "hatch-web", "MUSE_REALTIME_VOICE_IDLE_S": 45,
    "MUSE_REALTIME_VOICE_MAX_S": 900, "MUSE_REALTIME_VOICE_GREETING": False,
    "MUSE_REALTIME_VOICE_CALL_HOOKS": False, "MUSE_REALTIME_VOICE_CALL_REGISTER": False,
    "MUSE_REALTIME_VOICE_SAVED_CALL": False,
}
# Kconfig hides the two-press voice note option in a live-call build.
expected.pop("MUSE_VOICE_NOTE_TOGGLE")
changed = [key for key in expected if candidate.get(key) != expected[key]]
# The pinned sync component introduces LittleFS settings even on this RAM-only board.
changed.extend(key for key in candidate.keys() - expected.keys() if not key.startswith("LITTLEFS_"))
if changed or candidate.get("GADGET_SDK_TOKEN") != "":
    raise SystemExit(f"Unexpected deviation from the Mosaico voice profile: {sorted(changed)}")
PYCONFIG
riscv32-esp-elf-nm --defined-only "$out/pocket-apa.elf" > "$out/pocket-symbols.txt"
for symbol in apa_muse_snapshot apa_home_hint pocket_ui_start pocket_avatar_start muse_avatar_start muse_avatar_select muse_voice_call_start muse_voice_call_read_paced; do
    grep -Eq " T ${symbol}$" "$out/pocket-symbols.txt" || { echo "Missing product symbol: $symbol" >&2; exit 1; }
done
iris="$utils/ESP-Iris/components/esp_iris/tools/esp_iris.py"
release=$("$python" -c 'import json,sys; print(json.load(open(sys.argv[1]))["project_version"])' "$out/project_description.json")
"$python" "$utils/mosaico-tools/tools/prepare_system_update.py" \
    --partition-csv "$project/partitions_mosaico_vibe2.csv" --partition-table "$out/partition_table/partition-table.bin" \
    --application "$out/pocket-apa.bin" --stage-dir "$out/system-update" --release "$release"
bundle="$out/pocket-apa-system-update.irisfw"
"$python" "$iris" bundle build "$out/system-update/manifest.json" --component-root "$out/system-update" --output "$bundle"
"$python" "$iris" bundle inspect "$bundle"
shasum -a 256 "$out/pocket-apa.bin" "$bundle"
