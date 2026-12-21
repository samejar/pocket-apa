#!/bin/bash
# Build Meta's unmodified S31 firmware and inspect its ESP-Iris bundle on macOS.
set -euo pipefail
umask 077
pins=$(cd "$(dirname "$0")" && pwd)
root=$(git -C "$pins" rev-parse --show-toplevel)
phase="$root/build/phase0"
muse=dfff3ea5e2b97b493b0b6495cb290dd2221662ed
idf=7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe
vibe=1872fd88c01d7807556d01fd2a19864e40a307c9
utils=be151ae047014e79a9c7ae0092dd203844499003
mkdir -p "$phase"
export PATH="$(brew --prefix python@3.12)/libexec/bin:$PATH"
python3 -c 'import sys; assert sys.version_info[:2] == (3,12), "install Homebrew python@3.12"'

# git clone --revision checks out a detached commit directly.
checkout() {
    local url=$1 path=$2 revision=$3
    if [[ ! -d "$path/.git" ]]; then
        git clone --depth 1 --revision="$revision" "$url" "$path"
    fi
    if [[ "$(git -C "$path" rev-parse HEAD)" != "$revision" ]]; then
        echo "Expected $revision in $path" >&2
        exit 1
    fi
}

checkout https://github.com/espressif/esp-idf.git "$phase/esp-idf" "$idf"
git -C "$phase/esp-idf" submodule update --init --recursive --depth 1 --jobs 8
checkout https://github.com/esp-mosaico/esp-mosaico-vibe.git "$phase/vibe" "$vibe"
git -C "$phase/vibe" submodule update --init --depth 1 submodule/esp-mosaico-utils
export MOSAICO_UTILS="$phase/vibe/submodule/esp-mosaico-utils"
[[ "$(git -C "$MOSAICO_UTILS" rev-parse HEAD)" == "$utils" ]]

# Build a separate checkout of the upstream commit, including on newer fork branches.
checkout "file://$root" "$phase/muse" "$muse"
for tree in "$phase/muse" "$phase/esp-idf" "$phase/vibe" "$MOSAICO_UTILS"; do
    if ! git -C "$tree" diff --quiet HEAD --; then
        echo "Tracked source changes in $tree" >&2
        exit 1
    fi
done

export IDF_TOOLS_PATH="$phase/espressif"
export IDF_EXPORT_S31="$phase/esp-idf/export.sh"
export MOSAICO_IRIS_VENV="$phase/iris-python"
export IDF_COMPONENT_CACHE_PATH="$phase/component-cache"
mkdir -p "$IDF_TOOLS_PATH"
# The IDF installer reads its dated constraint cache here.
cp "$pins/espidf.constraints.v6.2.txt" "$IDF_TOOLS_PATH/"
idf_tools="$phase/esp-idf/tools/idf_tools.py"
python3 "$idf_tools" install --targets esp32s31 required cmake ninja
PIP_CONSTRAINT="$pins/python-requirements.txt" python3 "$idf_tools" install-python-env
idf_python="$IDF_TOOLS_PATH/python_env/idf6.2_py3.12_env/bin/python"
export PATH="$IDF_TOOLS_PATH/tools/cmake/4.0.3/CMake.app/Contents/bin:$IDF_TOOLS_PATH/tools/ninja/1.12.1:$PATH"
python3 -m venv "$MOSAICO_IRIS_VENV"
iris_tools="$MOSAICO_UTILS/ESP-Iris/components/esp_iris/tools"
"$MOSAICO_IRIS_VENV/bin/python" -m pip install -r "$iris_tools/requirements.lock"

# board.sh clears dependencies.lock on each build. Feed the recorded solution
# to the component manager through its public constraints interface.
export IDF_COMPONENT_CONSTRAINT_FILES="$phase/mosaico-components.txt"
"$idf_python" - "$pins/mosaico.dependencies.lock" > "$IDF_COMPONENT_CONSTRAINT_FILES" <<'PY'
import sys
import yaml
with open(sys.argv[1]) as lock:
    for name, dep in yaml.safe_load(lock)['dependencies'].items():
        if dep['source']['type'] == 'service':
            print(f"{name}=={dep['version']}")
PY
unset IDF_COMPONENT_CONSTRAINTS MUSE_VIDEO MUSE_CAMERA MUSE_WAKEWORD MUSE_HID MUSE_APPS MUSE_CJK MUSE_MIRROR MUSE_BENCH MUSE_POWER_TEST
export MUSE_SDK_TOKEN_FRAGMENT=
SOURCE_DATE_EPOCH=$(git -C "$phase/muse" show -s --format=%ct HEAD)
export SOURCE_DATE_EPOCH
cd "$phase/muse/esp32"
tools/muse/board.sh build mosaico
output=$(tools/muse/board.sh dir mosaico)
printf '%s  %s\n' b075fd95f1171cf570b42165faf11cef454454e1cfb248d46f818ac3943151cc \
    "$output/sdkconfig" | shasum -a 256 --check
bundle="$output/muse-gadget-system-update.irisfw"
"$MOSAICO_IRIS_VENV/bin/python" "$iris_tools/esp_iris.py" bundle inspect "$bundle"
shasum -a 256 "$output/muse-gadget.bin" "$bundle"
