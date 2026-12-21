//! One push-to-talk turn at a time. The caller serializes events and owns I/O.
use crate::provider::{Availability, Capabilities, Provider};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Phase {
    Idle,
    Listening,
    Waiting,
    Reading,
    Speaking,
    Failed,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Turn {
    pub provider: Provider,
    sequence: u64,
}

/// A replacement press must stop the previous turn before starting the new one.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Action {
    None,
    Begin {
        turn: Turn,
        cancel_first: Option<Turn>,
    },
    FinishInput(Turn),
    Cancel(Turn),
}

#[derive(Clone, Copy, Debug)]
pub enum Event<'a> {
    Heard(&'a str),
    Reply(&'a str),
    AudioStarted,
    Done,
    Failed,
}

const CAPTION_BYTES: usize = 192;

struct Caption {
    bytes: [u8; CAPTION_BYTES],
    len: usize,
}

impl Caption {
    fn new() -> Self {
        Self {
            bytes: [0; CAPTION_BYTES],
            len: 0,
        }
    }

    // Events carry a complete current caption. Keep a valid UTF-8 prefix.
    fn set(&mut self, text: &str) {
        self.len = text.floor_char_boundary(CAPTION_BYTES.min(text.len()));
        self.bytes[..self.len].copy_from_slice(&text.as_bytes()[..self.len]);
    }

    fn text(&self) -> &str {
        core::str::from_utf8(&self.bytes[..self.len]).expect("caption contains UTF-8")
    }
}

pub struct Session {
    provider: Provider,
    availability: Availability,
    sequence: u64,
    phase: Phase,
    heard: Caption,
    reply: Caption,
}

impl Session {
    pub fn new(provider: Provider) -> Self {
        Self {
            provider,
            availability: Availability::Unavailable,
            sequence: 0,
            phase: Phase::Idle,
            heard: Caption::new(),
            reply: Caption::new(),
        }
    }

    pub fn provider(&self) -> Provider {
        self.provider
    }
    pub fn phase(&self) -> Phase {
        self.phase
    }
    pub fn availability(&self) -> Availability {
        self.availability
    }
    pub fn heard(&self) -> &str {
        self.heard.text()
    }
    pub fn reply(&self) -> &str {
        self.reply.text()
    }

    fn active(&self) -> Option<Turn> {
        match self.phase {
            Phase::Idle | Phase::Failed => None,
            _ => Some(Turn {
                provider: self.provider,
                sequence: self.sequence,
            }),
        }
    }

    pub fn select(&mut self, provider: Provider) -> Action {
        if provider == self.provider {
            return Action::None;
        }
        let action = self.cancel();
        self.provider = provider;
        self.availability = Availability::Unavailable;
        self.heard.set("");
        self.reply.set("");
        action
    }

    pub fn connection(&mut self, provider: Provider, status: Availability) -> Action {
        if provider != self.provider {
            return Action::None;
        }
        self.availability = status;
        if matches!(
            status,
            Availability::Offline | Availability::NeedsPairing | Availability::Unavailable
        ) && let Some(turn) = self.active()
        {
            self.phase = Phase::Failed;
            return Action::Cancel(turn);
        }
        Action::None
    }

    pub fn press(&mut self) -> Action {
        if self.phase == Phase::Listening
            || !matches!(
                self.availability,
                Availability::Online | Availability::Ready
            )
        {
            return Action::None;
        }
        let Some(sequence) = self.sequence.checked_add(1) else {
            return Action::None;
        };
        let cancel_first = self.active();
        self.sequence = sequence;
        self.heard.set("");
        self.reply.set("");
        self.phase = Phase::Listening;
        Action::Begin {
            turn: Turn {
                provider: self.provider,
                sequence,
            },
            cancel_first,
        }
    }

    pub fn release(&mut self) -> Action {
        if self.phase != Phase::Listening {
            return Action::None;
        }
        let turn = Turn {
            provider: self.provider,
            sequence: self.sequence,
        };
        self.phase = Phase::Waiting;
        Action::FinishInput(turn)
    }

    pub fn cancel(&mut self) -> Action {
        let turn = self.active();
        self.phase = Phase::Idle;
        turn.map_or(Action::None, Action::Cancel)
    }

    /// Returns true only for events accepted for the current turn and phase.
    pub fn receive(&mut self, turn: Turn, event: Event<'_>) -> bool {
        if self.active() != Some(turn) {
            return false;
        }
        match event {
            Event::Heard(text) if matches!(self.phase, Phase::Listening | Phase::Waiting) => {
                self.heard.set(text)
            }
            Event::Reply(text) if self.phase != Phase::Listening => {
                self.reply.set(text);
                if self.phase != Phase::Speaking {
                    self.phase = Phase::Reading;
                }
            }
            Event::AudioStarted
                if self.phase != Phase::Listening
                    && self
                        .provider
                        .capabilities()
                        .contains(Capabilities::AUDIO_REPLY) =>
            {
                self.phase = Phase::Speaking;
            }
            Event::Done if self.phase != Phase::Listening => self.phase = Phase::Idle,
            Event::Failed => self.phase = Phase::Failed,
            _ => return false,
        }
        true
    }
}
