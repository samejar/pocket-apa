//! Deterministic provider for development. AudioStarted is a playback event fixture.
use crate::provider::Provider;
use crate::session::{Action, Event, Turn};

#[derive(Default)]
pub struct MockProvider {
    active: Option<Turn>,
    next: usize,
    released: bool,
}

impl MockProvider {
    pub fn apply(&mut self, action: Action) {
        match action {
            Action::Begin { turn, .. } if turn.provider == Provider::Mock => {
                self.active = Some(turn);
                self.next = 0;
                self.released = false;
            }
            Action::FinishInput(t) if self.active == Some(t) => self.released = true,
            Action::Cancel(t) if self.active == Some(t) => self.active = None,
            _ => {}
        }
    }

    pub fn poll(&mut self) -> Option<(Turn, Event<'static>)> {
        let turn = self.active?;
        let event = match self.next {
            0 => Event::Heard("When does the studio open?"),
            _ if !self.released => return None,
            1 => Event::Reply("The studio opens at nine."),
            2 => Event::AudioStarted,
            3 => {
                self.active = None;
                Event::Done
            }
            _ => return None,
        };
        self.next += 1;
        Some((turn, event))
    }
}
