//! The native home supplies its mode and eligibility for showing a turn hint.
#[repr(u32)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Hint {
    Hidden,
    Ready,
    Listening,
    Waiting,
    Reply,
    Retry,
    Connection,
}

#[unsafe(no_mangle)]
pub extern "C" fn apa_home_hint(mode: u32, visible: bool, connected: bool, can_talk: bool) -> u32 {
    use Hint::*;
    let hint = match (mode, visible, connected, can_talk) {
        (_, false, _, _) => Hidden,
        (1..=5, true, false, _) => Connection,
        (1, _, _, true) => Ready,
        (2, _, _, _) => Listening,
        (3, _, _, _) => Waiting,
        (4, _, _, _) => Reply,
        (5, _, _, true) => Retry,
        _ => Hidden,
    };
    hint as u32
}
