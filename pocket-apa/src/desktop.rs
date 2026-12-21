//! Single-threaded desktop simulator bridge. Its input and clock are synthetic.
use crate::mock::MockProvider;
use crate::provider::{Availability, Provider};
use crate::session::{Phase, Session};
use std::cell::RefCell;

struct Preview {
    session: Session,
    mock: MockProvider,
}

impl Preview {
    fn new() -> Self {
        let mut session = Session::new(Provider::Mock);
        session.connection(Provider::Mock, Availability::Online);
        Self {
            session,
            mock: MockProvider::default(),
        }
    }
}

thread_local! {
    static PREVIEW: RefCell<Preview> = RefCell::new(Preview::new());
}

#[repr(C)]
pub struct Frame {
    mode: u32,
    caption: [u8; 193],
}

/// Native LVGL calls this on its event loop. A zero mode means no update.
#[unsafe(no_mangle)]
pub extern "C" fn apa_preview_step(input: u32) -> Frame {
    PREVIEW.with_borrow_mut(|preview| {
        let Preview { session, mock } = preview;
        let mut frame = Frame {
            mode: 0,
            caption: [0; 193],
        };
        match input {
            1 => mock.apply(session.press()),
            2 => mock.apply(session.release()),
            3 => mock.apply(session.cancel()),
            4 => {
                let Some((turn, event)) = mock.poll() else {
                    return frame;
                };
                if !session.receive(turn, event) {
                    return frame;
                }
            }
            _ => return frame,
        }
        frame.mode = match session.phase() {
            Phase::Idle => 1,
            Phase::Listening => 2,
            Phase::Waiting => 3,
            Phase::Reading | Phase::Speaking => 4,
            Phase::Failed => 5,
        };
        let caption = match session.phase() {
            Phase::Listening | Phase::Waiting => session.heard(),
            Phase::Reading | Phase::Speaking => session.reply(),
            _ => "",
        };
        frame.caption[..caption.len()].copy_from_slice(caption.as_bytes());
        frame
    })
}
