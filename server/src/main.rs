//! calypso-server: shows the players of Calypso's online matches to each other and brings them together. No match goes through here.
//!
//! The title's LAN mode runs over a network of all players, 10.77.0.0/16 (the game's side: ps3recomp/libs/network/np_vlan.c). This server
//! * lets in who has the right version, and gives everybody an address in that network;
//! * keeps what every host says about his room, and gives the list of them to whoever looks for one;
//! * brings two players together who want to talk (LAN_MEET): each hears where the other can be reached (LAN_PEER) and a secret for the two of them. From then on they talk directly.
//! If it goes away, matches go on. It keeps nothing but what is known of those who are banned: after a restart everybody comes back and gets the address he had.
//!
//!   calypso-server [--port 36100] [--bind ADDRESS]... [--version V | --version-file FILE] [--banned-file FILE] [--keep FOLDER]
//!   calypso-server --check HOST[:PORT] [--version V | --version-file FILE]      is one there, over TCP and UDP?
//!
//! wire.rs: the frames. banned.rs: who is kept out. players.rs: what is decided. net.rs: the sockets. sys.rs: what the standard library lacks.

mod banned;
mod check;
mod log;
mod net;
mod players;
mod sys;
#[cfg(test)]
mod tests;
mod wire;

fn main() {
    let (mut port, mut bind, mut version, mut host, mut banned, mut keep) = (36100, vec![], net::Version::default(), None, None, None);
    let stop = |code: i32, s: &str| -> ! { eprintln!("{s}"); std::process::exit(code) };
    let usage = "calypso-server [--port 36100] [--bind ADDRESS]... [--version V | --version-file FILE] [--banned-file FILE] [--keep FOLDER]\ncalypso-server --check HOST[:PORT] [--version V | --version-file FILE]";
    let mut a = std::env::args().skip(1);
    while let Some(k) = a.next() {
        let v = a.next().filter(|v| !v.is_empty()).unwrap_or_else(|| stop(2, usage));
        match k.as_str() {
            "--port" => port = v.parse().unwrap_or_else(|_| stop(2, usage)),
            "--bind" => bind.push(v.parse().unwrap_or_else(|_| stop(2, usage))),
            "--version" => version.fixed = Some(v),
            "--version-file" => version.file = Some(v.into()),
            "--banned-file" => banned = Some(v.into()),
            "--keep" => keep = Some(v.into()),
            "--check" => host = Some(v),
            _ => stop(2, usage),
        }
    }
    let file = version.file.clone();
    let wanted = version.wanted(std::time::Instant::now()).map(str::to_string);
    if wanted.as_deref() == Some("") { stop(1, &format!("there is no version in {}", file.unwrap_or_default().display())); }
    if let Some(h) = host { match check::check(&h, port, wanted) { Ok(s) => return println!("{s}"), Err(s) => stop(1, &s) } }
    let mut n = net::Net::open(port, &bind, version).unwrap_or_else(|e| stop(1, &format!("port {port}: {e}")));
    log::start();
    log::log(&format!("calypso-server {} is listening on port {port}, for {}", env!("CARGO_PKG_VERSION"), wanted.map_or("every version of the game".into(), |v| format!("version {v} of the game"))));
    n.ban(banned, keep);
    n.run()
}
