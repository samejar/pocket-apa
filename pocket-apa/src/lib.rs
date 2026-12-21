//! Hardware-independent Pocket APA logic. The device build uses only core.
#![cfg_attr(target_os = "none", no_std)]

pub mod provider;

#[cfg(target_os = "none")]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo<'_>) -> ! {
    unsafe extern "C" {
        fn abort() -> !;
    }
    // Hand a fatal failure to the existing ESP-IDF panic policy.
    unsafe { abort() }
}
#[cfg(not(target_os = "none"))]
mod desktop;
pub mod home;
pub mod mock;
pub mod session;
