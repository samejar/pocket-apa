# Pocket APA on ESP-Mosaico V1.2

Pocket APA starts from Meta’s ESP-Mosaico firmware. The baseline uses the `mosaico` board profile, which supports the square AMOLED, touch, AI push-to-talk button, audio, battery gauge and Wi-Fi. Muse’s board driver selects the hardware pin mapping from eFuse. Espressif’s BSP supplies the reference pin assignments and panel setup. The build links Meta’s driver, Espressif’s ESP-Iris component and the app-side Vibe recovery components.

The Pocket APA product adds a Rust core and a local Mosaico simulator workflow. [Run the mock conversation or build the firmware candidate](../../pocket-apa/README.md)

## Build on macOS

Use an Apple Silicon Mac, the Xcode command-line tools, Homebrew Python 3.12 and Git 2.49 or later. The first run downloads the SDK, compiler, registry components and packaging dependencies. From a fresh shell in the fork checkout, run the following commands. The build guide and script live on the `phase-0-mosaico-baseline` branch.

```sh
brew install git python@3.12
git switch phase-0-mosaico-baseline
tools/pocket-apa/build-baseline.sh
```

The script creates a detached copy of Meta’s exact revision under `build/phase0/muse`. It runs `tools/muse/board.sh build mosaico` from that copy’s `esp32/` directory with the `esp32s31` preview target and the stock Vibe Mode 0.2 overlays. It inspects the resulting bundle with Espressif’s CLI and prints both SHA-256 hashes. All toolchain and build outputs live under the ignored `build/` directory.

On the development Mac, Homebrew Python timed out reaching the package servers. System downloads populated local caches with the published archives. Use these commands from the fork root to repeat the build with those caches.

```sh
phase="$PWD/build/phase0"
PIP_NO_INDEX=1 PIP_FIND_LINKS="$phase/idf-wheels $phase/iris-wheels" \
  IDF_COMPONENT_LOCAL_STORAGE_URL="file://$phase/component-mirror" \
  tools/pocket-apa/build-baseline.sh
```

The script’s output directory is `build/phase0/muse/esp32/build-muse-esp-mosaico-vibe2/`. Keep `muse-gadget-system-update.irisfw` for installation and `muse-gadget.elf` for debugging this specific build. The full compiler and packager log is `muse_build.log`.

## Baseline inputs

| Input | Verified revision or version |
|---|---|
| Meta Muse Gadget SDK | `dfff3ea5e2b97b493b0b6495cb290dd2221662ed`, firmware `1.0.0+gdfff3ea5` |
| ESP-IDF | `7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe` plus its pinned submodules. This master snapshot reports `v6.2.0` in a shallow checkout. |
| ESP-Mosaico Vibe | `v26.0.3` at `1872fd88c01d7807556d01fd2a19864e40a307c9` |
| ESP-Mosaico Utils | `be151ae047014e79a9c7ae0092dd203844499003`, including ESP-Iris 0.2.0 and the app-side recovery component |
| ESP-Mosaico BSP | Vibe records `5f88b91e1be055d1d3674364123b2779a1758377` as a submodule. The Muse build uses the integrated Mosaico board driver. |
| Toolchain | RISC-V GCC 16.1.0, crosstool-NG `esp-16.1.0_20260609`, CMake 4.0.3, Ninja 1.12.1 |
| Host | macOS 27.2.1 arm64, Git 2.56.1, Python 3.12.16, IDF Component Manager 3.1.3, esptool 5.7.0 |

The component lock records all 30 registry dependencies, including LVGL 9.6.0, Espressif’s LVGL adapter 0.6.4, codec driver 1.5.11 and TinyUSB wrapper 2.4.0. Meta’s helper clears the working lock during each build. The script supplies exact version constraints derived from the saved lock. Python versions and the original ESP-IDF constraint snapshot are checked in alongside it. ESP-Iris uses its own Python environment and the lock in the pinned Utils tree. [Build inputs](../../tools/pocket-apa/) · [ESP-IDF tool manifest](https://github.com/espressif/esp-idf/blob/7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe/tools/tools.json)

## Verified output

ESP-Iris inspected the unsigned development bundle as schema `esp-iris-system-update/0.2`, chip ID 32, 16 MiB flash and minimum recovery version 0.2.0. The two component digests match the built partition table (padded to its 4 KiB sector) and application. The table starts at `0x8000` and the application at `0x210000`. The bootloader and retained Vibe Mode image are absent from the bundle.

The application occupies 3,109,024 bytes of the 6,291,456-byte `main_app` slot, leaving 3,182,432 bytes free. ESP-IDF also warns that the app exceeds the size of the retained maintenance slot. The upstream helper checks the actual destination separately. Linker-map usage was 231,936 bytes of internal DIRAM and 2,985,804 bytes mapped to external RAM. Runtime heap availability and battery life require device measurements.

The first build in the fork root and the separate checkout used an identical generated `sdkconfig` and dependency lock. The configuration SHA-256 was `b075fd95f1171cf570b42165faf11cef454454e1cfb248d46f818ac3943151cc`. The binaries differed only in the 32-byte ELF digest and the resulting 33-byte image footer. The upstream configuration embeds an ELF built with path-dependent debugging information. The build script fixes the compilation timestamp to the upstream commit time with `SOURCE_DATE_EPOCH`.

Two clean builds at the script’s output path on the same Mac produced byte-identical ELF, application and ESP-Iris bundle files. The inspected bundle is 1,910,663 bytes. These hashes identify that local build. The hardware installation and phone-independent voice test are pending.

| File | SHA-256 |
|---|---|
| `muse-gadget.bin` | `c44e04d193a16a61b71df9ce0e8273fcfc29043faf2c1df41dac0d0c6d1a7aa1` |
| `muse-gadget-system-update.irisfw` | `d28ec3901665d99c9a6c4119df3ddb5760fc47c541d51be02e12a0564a691c46` |

## Installation workspace

From the fork root in a shell after building, prepare the project selection for the vendor CLI.

```sh
phase="$PWD/build/phase0"
export PATH="$phase/iris-python/bin:$PATH"
cd "$phase/vibe"
test -e projects/muse_gadget || ln -s "$phase/muse/esp32" projects/muse_gadget
```

## Install and test on the board

Get the owner’s approval for the identified device and image before installation. Use a USB data cable. Record the installed app version and identify a compatible known-good System Update bundle for rollback before replacing it.

1. From power-off, hold **AI** while powering on. Release it once Vibe Mode appears.
2. Run `python mosaico.py iris list --project projects/muse_gadget`, then `python mosaico.py iris device-status --project projects/muse_gadget --device-id DEVICE_ID --inventory --json`. Substitute the live device ID. This baseline requires `esp-mosaico/v2`, recovery ABI 2 and layout `mosaico-retained-test-2m-v2`. Hardware revision V1.2 alone does not establish compatibility. An older 0.1 base uses the `v26.0.2` workspace and a separately built v1 bundle.
3. After approval, run `python mosaico.py iris system-update --project projects/muse_gadget --device-id DEVICE_ID --bundle /absolute/path/to/muse-gadget-system-update.irisfw`. Keep the cable connected through the Gateway’s post-reboot health check. Use the `.irisfw` with Vibe Mode. Raw `idf.py flash` and esptool writes can overwrite the retained maintenance firmware.
4. Read device status again and check the running project, version, boot identity and health. Test screen, touch, buttons, microphone and speaker. Muse pairing requires the owner’s SDK token, acceptance of Meta’s SDK terms and initial setup in the Muse app. The build script deliberately sets an empty SDK token. Use Meta’s supported provisioning flow with the owner when testing a fresh device. Keep credentials outside Git. After provisioning, disconnect the phone, power-cycle and test push-to-talk and a captioned reply over Wi-Fi. Test the speaker with a native sound. Spoken replies require a registered TTS provider. Record the on-board results separately from a successful build. [Muse TTS interface](../../esp32/components/muse/muse_tts.h)

## Rollback and recovery

- **Working Vibe Mode.** Hold AI at power-on if the application fails to start. Reinstall the saved compatible known-good System Update bundle using the same `iris system-update` command. Check its identity and health after reboot. This layout has one `main_app` slot, so rolling back requires another copy of the previous application.
- **Missing or unusable base firmware.** Check the cable, device selection and Gateway ownership first. Preserve available logs, crash data and required settings. With separate approval, use `python mosaico.py recover` in the matching Espressif workspace to restore the reviewed base firmware. If it requests manual ROM entry, power off, hold **BOOT** next to USB-C and power on. Follow the CLI prompts, verify Vibe Mode readiness, then reinstall the desired compatible bundle. Base recovery restores the maintenance environment. A previous custom app and its data need their own recovery copies.

[Meta’s Mosaico notes](https://github.com/meta/muse-gadget-sdk/blob/dfff3ea5e2b97b493b0b6495cb290dd2221662ed/esp32/devices/README.md#espressif-esp-mosaico-experimental) · [Espressif device modes](https://github.com/esp-mosaico/esp-mosaico-vibe/blob/v26.0.3/docs/device-modes.md) · [Espressif update and recovery commands](https://github.com/esp-mosaico/esp-mosaico-vibe/blob/v26.0.3/docs/mosaico-cli.md) · [Muse provisioning](../../esp32/README.md#2-build)

## Licences and attribution

Meta publishes the SDK under Apache-2.0 with separate notices for third-party assets and libraries. ESP-IDF and ESP-Iris have Apache-2.0 licences. Meta credits Espressif for the Mosaico display initialization. Espressif’s Utils licensing note identifies a missing repository-wide grant for the migrated recovery and host tools. Consult the individual notices before redistributing those components. This fork fetches the vendor tools at build time. [Meta’s attribution](../../README.md#license) · [Espressif’s Utils licensing note](https://github.com/esp-mosaico/esp-mosaico-utils/blob/be151ae047014e79a9c7ae0092dd203844499003/LICENSES.md)
