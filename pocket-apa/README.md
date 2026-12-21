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

The script builds the My Muse and live-call configuration, checks the partition table and linked audio functions, then packages and inspects `build/phase1/firmware-muse-voice/pocket-apa-system-update.irisfw`. The read-only `pocket.provider_status` command reports the provider and connection state. For Muse, `live_voice_call` is true. The existing `audio_reply` flag describes individual voice notes and remains false. The Rust session and mock provider exercise provider selection, cancellation, reconnection and interruption on the host.

## Hear Muse speak

Pair the board with Muse and connect it to Wi-Fi. With the screen awake, tap the physical **AI** button, wait for the call to connect, then speak. Muse streams its reply to the speaker. You can continue the conversation until you press **AI** again to hang up. The paired Muse service must allow gadget voice calls. Check **Settings → Sound** for the speaker and volume. If you selected screen-only input, enable the button under **Settings → Talk**.

Hold **AI** and release to send a voice note with a captioned reply. Live calls use the SDK’s existing Wi-Fi voice connection and the streaming voice supplied by Muse. The SDK ends a call after 45 seconds of inactivity or 15 minutes total. [Muse call design](../docs/pocket-apa/decisions/0002-muse-spoken-replies.md)

## Your paired Muse character

Pair with the Muse app and connect the board to Wi-Fi. On the first boot without a saved avatar preference, Pocket APA selects **My Muse**. The built-in character appears until the paired Muse’s current still image arrives. The SDK fetches the image when the device is awake and the paired session is ready. The paired credential needs `gadget.identity.read`.

Open **Settings → Avatar** to see sync status, use **Refresh now**, or switch the source to **Built-in**. A saved source choice takes priority on later boots. The Vibe Mode 0.2 layout keeps the image in RAM, so after a reboot the board needs Wi-Fi to fetch it again. **Up to date (not saved)** is expected for this layout. The desktop mock continues to use the bundled character. [SDK avatar behavior](../esp32/docs/avatar-sources.md)

## Measured firmware footprint

| Measure | Verified Muse baseline | Pocket APA with My Muse and live calls | Change |
|---|---:|---:|---:|
| Application image | 3,109,024 B | 3,342,880 B | +233,856 B |
| Internal DIRAM in linker map | 231,936 B | 215,120 B | −16,816 B |
| External RAM in linker map | 2,985,804 B | 3,248,892 B | +263,088 B |

The candidate fits the 6,291,456-byte application slot. The live-call configuration moves static audio and avatar buffers to PSRAM. Peak memory use while fetching a personal image and starting a call needs an on-board measurement.

## Board acceptance

Start with the approved Phase 0 baseline and the recovery procedure for the board’s live Vibe contract. Once the owner approves the candidate, pair and disconnect the phone. Tap AI and check that a spoken question receives an audible reply, the speaker setting controls playback and a second press ends the call. Hold AI for a captioned note, and try another call after a Wi-Fi outage. Check the personal avatar, touch settings, brightness, sleep and provider status. Record free internal heap, largest DMA block and voice-task stack high-water mark during a call. Confirm access to the retained Vibe Mode and known-good rollback bundle. [Architecture decision](../docs/pocket-apa/decisions/0001-rust-application-boundary.md)
