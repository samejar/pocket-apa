//! Export a deterministic sequence of real Rust state transitions to Muse's simulator.
use pocket_apa::{
    mock::MockProvider,
    provider::{Availability, Provider},
    session::{Phase, Session},
};
use std::{env, fs, io, path::Path};

fn frame(out: &Path, name: &str, s: &Session) -> io::Result<()> {
    let face = match s.phase() {
        Phase::Idle => "idle",
        Phase::Listening => "listening",
        Phase::Waiting => "thinking",
        Phase::Reading | Phase::Speaking => "speaking",
        Phase::Failed => "error",
    };
    let online = s.availability() == Availability::Online;
    let caption = match s.phase() {
        Phase::Failed if !online => "Wi-Fi disconnected",
        Phase::Listening | Phase::Waiting => s.heard(),
        Phase::Reading | Phase::Speaking => s.reply(),
        _ => "",
    };
    let wifi = if online { "connected" } else { "failed" };
    let link = if online { "online" } else { "offline" };
    // A scenario value occupies one line. The simulator uses these as plain text.
    let caption = caption.replace(['\r', '\n'], " ");
    let level = if matches!(s.phase(), Phase::Listening | Phase::Speaking) {
        "0.65"
    } else {
        "0"
    };
    let scene = format!(
        "paired=true\nwifi={wifi}\nlink={link}\nface={face}\ncaption={caption}\nlevel={level}\nadvance=1200\n"
    );
    fs::write(out.join(format!("{name}.txt")), scene)?;
    println!("{name:16} {caption}");
    Ok(())
}

fn run(out: &Path) -> io::Result<()> {
    fs::create_dir_all(out)?;
    let mut session = Session::new(Provider::Mock);
    let mut mock = MockProvider::default();
    mock.apply(session.connection(Provider::Mock, Availability::Online));
    frame(out, "01-ready", &session)?;
    mock.apply(session.press());
    let (turn, heard) = mock.poll().expect("the mock heard a question");
    assert!(session.receive(turn, heard));
    frame(out, "02-listening", &session)?;
    mock.apply(session.release());
    frame(out, "03-waiting", &session)?;
    for name in ["04-reply", "05-playback", "06-complete"] {
        let (turn, event) = mock.poll().expect("mock response");
        assert!(session.receive(turn, event));
        frame(out, name, &session)?;
    }
    mock.apply(session.press());
    mock.apply(session.connection(Provider::Mock, Availability::Offline));
    assert!(mock.poll().is_none());
    frame(out, "07-offline", &session)?;
    mock.apply(session.connection(Provider::Mock, Availability::Online));
    mock.apply(session.press());
    assert!(mock.poll().is_some());
    frame(out, "08-retry", &session)?;
    mock.apply(session.cancel());
    frame(out, "09-cancelled", &session)
}

fn main() -> std::process::ExitCode {
    let mut args = env::args_os().skip(1);
    if let Some(out) = args.next()
        && args.next().is_none()
    {
        return match run(Path::new(&out)) {
            Ok(()) => std::process::ExitCode::SUCCESS,
            Err(error) => {
                eprintln!("{error}");
                std::process::ExitCode::FAILURE
            }
        };
    }
    eprintln!("Usage: pocket-demo <output-directory>");
    std::process::ExitCode::from(2)
}
