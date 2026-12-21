# Pocket APA

Pocket APA is a Wi-Fi voice terminal for the ESP-Mosaico V1.2. Remote agents own reasoning, long-term memory and tool execution.

- Start from the verified Muse baseline in [the macOS build guide](docs/pocket-apa/README.md). The ESP32-S31 requires the board-specific ESP-IDF revision. Read `esp32/AGENTS.md` and the Mosaico section of `esp32/devices/README.md` before firmware work.
- Keep native ESP-IDF, FreeRTOS, Muse, LVGL, drivers and ESP-Iris recovery working. New application logic should be host-testable Rust once the C ABI spike passes. Record significant design choices as short MADR decisions.
- Keep generated firmware, SDK tokens, pairing data and Wi-Fi settings outside source control. Use small commits and retain upstream attribution.
- Get the owner’s approval before installing firmware or changing a physical device. Match its live Vibe Mode contract to the bundle and use Espressif’s product CLI.
