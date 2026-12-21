# Link a bare-metal Rust library into the native Muse product

## Context

Pocket APA needs a portable application core. The verified Mosaico baseline already supplies the display, input, audio, pairing, scheduling and recovery services. ESP32-S31 uses Espressif’s board-specific IDF revision.

## Decision

Build a Cargo static library with Rust 1.100.1 for `riscv32imafc-unknown-none-elf` and link it through an enclosing ESP-IDF project. Keep the device core allocation-free. Native callers pass fixed-width integers, C booleans, a C function pointer and a small versioned struct by value. The status callback runs synchronously on the caller’s task. C retains logging and task ownership. A Rust panic invokes IDF’s abort path.

Use the upstream product command extension for the read-only Muse provider query. The existing voice task continues owning each real turn, including mic gating, cancellation, pairing and playback. On the desktop, the Rust session owns the mock turn. The native home view uses the same Rust hint function in both builds. The enclosing project calls the stock UI startup and attaches a passive footer to the Wi-Fi profile’s first LVGL tile. It updates on native display refreshes. The desktop profile selects the same Wi-Fi face layout. The upstream simulator otherwise enables its BLE Gadget home in host builds even when Mosaico panel geometry is selected.

## Evidence and consequences

The Rust archive and Espressif C objects both identify as ELF32 RISC-V with RVC, single-float ABI and 16-byte stack alignment. The Rust ISA is a subset of the board compiler’s ISA. The host test calls from C to Rust, back to the C adapter and into the Muse status interface. The build checks for the expected functions in the final S31 ELF and compares the complete generated configuration and binary partition table to the baseline before packaging.

The portable session uses two 192-byte UTF-8 caption buffers and issues turn-scoped commands for provider I/O. It retains the latest turn in RAM. The mock can signal playback so that the desktop exercises interruption and rendering. The pinned Muse SDK supplies caption replies by default and has a registration hook for a separate TTS provider.

The C ABI, LVGL object memory, task stack usage and existing Muse behavior still need runtime measurements on the board. Review the startup, tile ordering and display configuration and rerun the simulator regression suite when upgrading the SDK. Rust’s library formats and the SDK’s product extension are documented upstream. [Rust linkage](https://doc.rust-lang.org/reference/linkage.html) · [Muse product integration](../../../esp32/docs/product-integration.md)
