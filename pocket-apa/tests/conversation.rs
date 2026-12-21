use pocket_apa::provider::{Availability::*, Provider};
use pocket_apa::session::{Action, Event, Phase, Session, Turn};

fn online(provider: Provider) -> Session {
    let mut session = Session::new(provider);
    assert_eq!(session.connection(provider, Online), Action::None);
    session
}
fn begin(session: &mut Session) -> Turn {
    let Action::Begin {
        turn,
        cancel_first: None,
    } = session.press()
    else {
        panic!("expected a fresh turn")
    };
    turn
}

#[test]
fn mock_voice_turn_keeps_final_transcript_and_reply() {
    let mut s = online(Provider::Mock);
    let t = begin(&mut s);
    assert_eq!(s.press(), Action::None);
    assert!(s.receive(t, Event::Heard("part")));
    assert_eq!(s.release(), Action::FinishInput(t));
    assert_eq!(s.release(), Action::None);
    assert!(s.receive(t, Event::Heard("complete")));
    assert!(s.receive(t, Event::Reply("one")));
    assert_eq!(s.phase(), Phase::Reading);
    assert!(s.receive(t, Event::AudioStarted));
    assert!(s.receive(t, Event::Reply("one two")));
    assert_eq!(s.phase(), Phase::Speaking);
    assert!(s.receive(t, Event::Done));
    assert_eq!(
        (s.phase(), s.heard(), s.reply()),
        (Phase::Idle, "complete", "one two")
    );
    assert!(!s.receive(t, Event::Failed));
}

#[test]
fn muse_advertises_caption_replies_and_ignores_audio_start() {
    let mut s = online(Provider::Muse);
    let t = begin(&mut s);
    assert!(!s.receive(t, Event::Done));
    assert!(!s.receive(t, Event::Reply("early")));
    s.release();
    assert!(s.receive(t, Event::Reply("Here it is.")));
    assert!(!s.receive(t, Event::AudioStarted));
    assert_eq!(s.phase(), Phase::Reading);
    assert!(s.receive(t, Event::Done));
}

#[test]
fn disconnect_cancels_once_and_reconnect_allows_a_fresh_turn() {
    let mut s = online(Provider::Mock);
    let first = begin(&mut s);
    assert_eq!(s.connection(Provider::Mock, Offline), Action::Cancel(first));
    assert_eq!(s.phase(), Phase::Failed);
    assert_eq!(s.connection(Provider::Mock, Offline), Action::None);
    assert_eq!(s.press(), Action::None);
    s.connection(Provider::Mock, Online);
    let next = begin(&mut s);
    assert_ne!(first, next);
    assert!(!s.receive(first, Event::Heard("late")));
}

#[test]
fn provider_switch_cancels_and_forgets_previous_captions_and_connection() {
    let mut s = online(Provider::Mock);
    let first = begin(&mut s);
    s.receive(first, Event::Heard("old"));
    assert_eq!(s.select(Provider::Muse), Action::Cancel(first));
    assert_eq!(s.heard(), "");
    assert_eq!(s.connection(Provider::Mock, Online), Action::None);
    assert_eq!(s.press(), Action::None);
    s.connection(Provider::Muse, Online);
    let next = begin(&mut s);
    assert_eq!(s.select(Provider::Muse), Action::None);
    assert!(!s.receive(first, Event::Failed));
    assert_eq!(s.cancel(), Action::Cancel(next));
    assert_eq!(s.cancel(), Action::None);
}

#[test]
fn barge_in_replaces_waiting_or_playing_turn_and_drops_late_result() {
    for playing in [false, true] {
        let mut s = online(Provider::Mock);
        let t = begin(&mut s);
        s.release();
        if playing {
            s.receive(t, Event::AudioStarted);
        }
        let Action::Begin {
            turn: next,
            cancel_first,
        } = s.press()
        else {
            panic!()
        };
        assert_eq!(cancel_first, Some(t));
        assert_ne!(next, t);
        assert!(!s.receive(t, Event::Done));
        assert_eq!(s.phase(), Phase::Listening);
    }
}

#[test]
fn failed_or_cancelled_turn_accepts_no_more_events() {
    let mut s = online(Provider::Mock);
    let t = begin(&mut s);
    assert!(s.receive(t, Event::Failed));
    assert!(!s.receive(t, Event::Heard("late")));
    let next = begin(&mut s);
    assert_eq!(s.cancel(), Action::Cancel(next));
    assert!(!s.receive(next, Event::Done));
}

#[test]
fn captions_are_bounded_at_a_unicode_boundary_and_can_shrink() {
    let mut s = online(Provider::Mock);
    let t = begin(&mut s);
    let text = format!("{}🦀", "x".repeat(191));
    assert!(s.receive(t, Event::Heard(&text)));
    assert_eq!(s.heard(), "x".repeat(191));
    assert!(s.receive(t, Event::Heard("短")));
    assert_eq!(s.heard(), "短");
}

#[test]
fn every_non_online_connection_blocks_a_press() {
    let mut s = Session::new(Provider::Muse);
    for status in [NeedsPairing, Offline, Connecting, Unavailable] {
        s.connection(Provider::Muse, status);
        assert_eq!(s.press(), Action::None);
        assert_eq!(s.release(), Action::None);
    }
}

#[test]
fn muse_can_start_before_the_first_connection_probe() {
    let mut s = Session::new(Provider::Muse);
    s.connection(Provider::Muse, Ready);
    begin(&mut s);
    assert_eq!(s.connection(Provider::Muse, Connecting), Action::None);
    assert_eq!(s.connection(Provider::Muse, Online), Action::None);
    assert_eq!(s.phase(), Phase::Listening);
}

#[test]
fn mock_stream_waits_for_release_and_drops_cancelled_work() {
    use pocket_apa::mock::MockProvider;
    let mut s = online(Provider::Mock);
    let mut mock = MockProvider::default();
    let action = s.press();
    mock.apply(action);
    let (first, heard) = mock.poll().unwrap();
    assert!(s.receive(first, heard));
    assert!(mock.poll().is_none());
    mock.apply(s.release());
    let (first, reply) = mock.poll().unwrap();
    assert!(s.receive(first, reply));
    assert_eq!(s.reply(), "The studio opens at nine.");
    mock.apply(s.press());
    mock.apply(Action::Cancel(first));
    let (next, _) = mock.poll().unwrap();
    assert_ne!(next, first);
    mock.apply(s.cancel());
    assert!(mock.poll().is_none());
}
