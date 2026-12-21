# Pocket APA development

Start from the repository root. The product uses Muse’s Wi-Fi face layout, physical AI button and existing settings. A native footer identifies the provider and shows the action beside the page dots. Silent reading gets the full page and defaults to the native Large text size. A saved size choice takes precedence.

## Run a conversation on the Mac

The host tools use Rust 1.100.1, a C/C++ compiler, CMake, Python 3 and SDL2. Install SDL2 with Homebrew if needed. The host command test also uses cJSON from the local Phase 0 cache, candidate build, or a development package discoverable as `libcjson` by pkg-config. A separate cJSON source checkout can be supplied with `CJSON_SOURCE_DIR`.

```sh
tools/pocket-apa/test-host.sh
tools/pocket-apa/simulate.sh --interactive
```

Hold **Space** to start the local mock turn, then release it for the reply. Press Space again during the reply to interrupt. The mock uses a fixed question and answer. It generates transcript and playback events entirely on the workstation. Mouse input exercises the original touch UI. Press **Esc** to close the simulator.

Run `tools/pocket-apa/simulate.sh` for a headless pass. It builds the host Rust library and the product variant of the existing Muse simulator, renders nine states under `build/pocket-simulator/turn/`, then checks the Mosaico framebuffer in the reply, offline, muted reading, settings, pairing, option picker and image views. It compares the product footer with stock pixels to catch overlaps with captions, page dots and turn progress. It also drives the interactive adapter with a scripted press and release. Set `LVGL_SOURCE_DIR` to a local LVGL 9.6.0 source tree for an offline first build. Otherwise CMake obtains the SDK’s pinned LVGL source on first configuration.

To open the interactive mock again after building, use the prior artifacts directly.

```sh
MUSE_SIM_BOARD=mosaico POCKET_APA_SIM_PROVIDER=mock POCKET_APA_LIVE_MOCK=1 \
  build/pocket-simulator/muse/muse_simulator --scenario build/pocket-simulator/turn/01-ready.txt
```

The original Muse simulator and CTest suite are also available. [Muse simulator guide](../esp32/simulator/README.md)

## Build the Mosaico firmware candidate

Complete the verified Phase 0 build and install the matching Rust standard library for the bare-metal target. Run the following commands from the fork root with rustup. A standalone installation of the same compiler and target standard library on PATH works too. [Baseline build and recovery guide](../docs/pocket-apa/README.md)

```sh
rustup toolchain install 1.100.1 --profile minimal --target riscv32imafc-unknown-none-elf
tools/pocket-apa/build-candidate.sh
```

The script builds the enclosing ESP-IDF project with the SDK’s avatar-sync overlay, checks the configuration, partition table and linked product symbols, then packages and inspects `build/phase1/firmware-my-muse/pocket-apa-system-update.irisfw`. The product exposes the read-only `pocket.provider_status` command through the existing Muse control session. It reports the provider, connection state, voice input and reply capabilities. Regular on-device push-to-talk still runs through Muse’s voice task. The Rust session and mock provider can exercise provider selection, cancellation, reconnection and interruption on the host. Mock provider selection is a desktop feature.

## Your paired Muse character

Pair with the Muse app and connect the board to Wi-Fi. On the first boot without a saved avatar preference, Pocket APA selects **My Muse**. The built-in character appears until the paired Muse’s current still image arrives. The SDK fetches the image when the device is awake and the paired session is ready. The paired credential needs `gadget.identity.read`.

Open **Settings → Avatar** to see sync status, use **Refresh now**, or switch the source to **Built-in**. A saved source choice takes priority on later boots. The Vibe Mode 0.2 layout keeps the image in RAM, so after a reboot the board needs Wi-Fi to fetch it again. **Up to date (not saved)** is expected for this layout. The desktop mock continues to use the bundled character. [SDK avatar behavior](../esp32/docs/avatar-sources.md)

## Measured firmware footprint

| Measure | Verified Muse baseline | Pocket APA with My Muse | Change |
|---|---:|---:|---:|
| Application image | 3,109,024 B | 3,291,024 B | +182,000 B |
| Internal DIRAM in linker map | 231,936 B | 233,896 B | +1,960 B |
| External RAM in linker map | 2,985,804 B | 3,167,572 B | +181,768 B |

The candidate fits the 6,291,456-byte application slot. These figures cover the linked product, including avatar sync and its decoder. Peak memory use while fetching a personal image and starting a voice turn needs an on-board measurement.

## Board acceptance

Start with the approved Phase 0 baseline and the recovery procedure for the board’s live Vibe contract. Once the baseline is known good and the owner approves the candidate, check the physical AI key and touch settings, touch targets, brightness and sleep, Wi-Fi outage and reconnection, caption legibility and pairing prompts. Check the provider status command with the paired agent. Record free internal heap, largest DMA block and voice-task stack high-water mark during a real turn. Confirm access to the retained Vibe Mode and known-good rollback bundle. Muse’s default voice response appears as captions. Audible replies need a TTS provider. [Architecture decision](../docs/pocket-apa/decisions/0001-rust-application-boundary.md) · [Muse TTS interface](../esp32/components/muse/muse_tts.h)
