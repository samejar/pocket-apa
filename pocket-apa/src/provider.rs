#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u32)]
pub enum Availability {
    Unavailable = 0,
    NeedsPairing = 1,
    Offline = 2,
    Connecting = 3,
    Online = 4,
    Ready = 5,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Capabilities(u32);

impl Capabilities {
    pub const VOICE_INPUT: u32 = 1;
    pub const TEXT_REPLY: u32 = 2;
    pub const AUDIO_REPLY: u32 = 4;
    /// Two-way streaming audio on a call, separate from a voice note's reply.
    pub const LIVE_VOICE_CALL: u32 = 8;

    pub const fn contains(self, flag: u32) -> bool {
        self.0 & flag == flag
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Provider {
    Muse,
    Mock,
}

impl Provider {
    pub const fn capabilities(self) -> Capabilities {
        let common = Capabilities::VOICE_INPUT | Capabilities::TEXT_REPLY;
        Capabilities(match self {
            Self::Muse => common | Capabilities::LIVE_VOICE_CALL,
            Self::Mock => common | Capabilities::AUDIO_REPLY,
        })
    }
}

/// Version 1 of the read-only native provider query. All values cross by copy.
#[repr(C)]
pub struct ProviderSnapshot {
    pub abi_version: u32,
    pub availability: u32,
    pub capabilities: u32,
}

#[unsafe(no_mangle)]
pub extern "C" fn apa_muse_snapshot(
    read_status: Option<extern "C" fn() -> u32>,
) -> ProviderSnapshot {
    let status = read_status.map_or(0, |read| read());
    let availability = match status {
        1 => Availability::NeedsPairing,
        2 => Availability::Offline,
        3 => Availability::Connecting,
        4 => Availability::Online,
        5 => Availability::Ready,
        _ => Availability::Unavailable,
    };
    ProviderSnapshot {
        abi_version: 1,
        availability: availability as u32,
        capabilities: Provider::Muse.capabilities().0,
    }
}
