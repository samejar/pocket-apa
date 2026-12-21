#!/bin/bash
# Rust application tests and the actual C adapter across the host ABI.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root/pocket-apa"
export CARGO_TARGET_DIR="${CARGO_TARGET_DIR:-$root/build/pocket-apa-host}"
export CARGO_HOME="${CARGO_HOME:-$root/build/phase1/cargo-home}"
cargo test --all-targets --offline --locked
cargo build --release --lib --offline --locked
component=firmware/components/pocket_provider
libs=()
case "$(uname -s)" in
    Darwin) libs+=(-framework Security -framework CoreFoundation -liconv) ;;
    Linux) libs+=(-ldl -lpthread -lm) ;;
esac
cc -std=c11 -Wall -Wextra -Werror -I"$component/include" -I"$root/esp32/components/muse" \
    tests/native_status.c "$component/muse_status.c" "$CARGO_TARGET_DIR/release/libpocket_apa.a" \
    "${libs[@]}" -o "$CARGO_TARGET_DIR/native-status"
"$CARGO_TARGET_DIR/native-status"
echo "Native Muse status adapter and Rust C ABI passed."

cc -std=c11 -Wall -Wextra -Werror -I"$root/esp32/tests/link_fakes" \
    -I"$root/esp32/simulator/compat" -I"$root/esp32/components/muse" \
    tests/avatar_default.c firmware/avatar_default.c -o "$CARGO_TARGET_DIR/avatar-default"
"$CARGO_TARGET_DIR/avatar-default"
echo "My Muse first-boot selection and saved preferences passed."

# cJSON comes from the Phase 0 component set or a system development package.
cjson="${CJSON_SOURCE_DIR:-$root/pocket-apa/firmware/managed_components/espressif__cjson/cJSON}"
if [[ ! -f "$cjson/cJSON.c" && -z "${CJSON_SOURCE_DIR:-}" ]]; then
    for cached in "$root"/build/phase0/component-cache/*/espressif__cjson_1.7.19~2_*/cJSON; do
        if [[ -f "$cached/cJSON.c" ]]; then cjson="$cached"; break; fi
    done
fi
json_flags=()
if [[ -f "$cjson/cJSON.c" ]]; then
    cc -std=c11 -I"$cjson" -c "$cjson/cJSON.c" -o "$CARGO_TARGET_DIR/cJSON.o"
    json_flags+=("-I$cjson" "$CARGO_TARGET_DIR/cJSON.o")
else
    # pkg-config emits compiler flags and library names for the local toolchain.
    json_options=$(pkg-config --cflags --libs libcjson) || {
        echo "Install libcjson development files or set CJSON_SOURCE_DIR to the directory containing cJSON.c." >&2
        exit 1
    }
    read -r -a json_flags <<< "$json_options"
fi
cc -std=c11 -I"$component/include" -I"$root/esp32/components/muse" -c "$component/muse_status.c" \
    -o "$CARGO_TARGET_DIR/muse_status.o"
c++ -std=c++17 -Wall -Wextra -Werror -I"$component/include" -I"$root/esp32/components/muse" \
    tests/provider_command.cpp "$CARGO_TARGET_DIR/muse_status.o" "$CARGO_TARGET_DIR/release/libpocket_apa.a" \
    "${json_flags[@]}" "${libs[@]}" -o "$CARGO_TARGET_DIR/provider-command"
"$CARGO_TARGET_DIR/provider-command"
echo "Muse product command registration and response passed."
