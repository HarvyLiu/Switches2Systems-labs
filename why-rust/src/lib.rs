//! The test helper for the why-rust lab. You do not need to change this file.
//!
//! Each test in tests/twins.rs calls `check` on one program of twins/src/bin/:
//! it builds that program with cargo (into target/twins, so it never waits for
//! the cargo that runs the tests) and, if that worked, runs it.

use std::path::Path;
use std::process::Command;

/// What happened to one program.
pub struct Outcome {
    /// Did the program compile?
    pub built: bool,
    /// Its exit status (None if it did not build or was killed by a signal).
    pub status: Option<i32>,
    /// What it printed (empty if it did not build).
    pub stdout: String,
    /// The compiler's messages, or what the program printed to stderr.
    pub stderr: String,
}

/// Build twins/src/bin/<name>.rs, then run it.
pub fn build_and_run(name: &str) -> Outcome {
    let lab = Path::new(env!("CARGO_MANIFEST_DIR"));
    let target = lab.join("target").join("twins");
    let cargo = std::env::var("CARGO").unwrap_or_else(|_| String::from("cargo"));
    let build = Command::new(cargo)
        .current_dir(lab.join("twins"))
        .args(["build", "-q", "--bin", name, "--target-dir"])
        .arg(&target)
        .output()
        .expect("could not start cargo");
    if !build.status.success() {
        return Outcome {
            built: false,
            status: None,
            stdout: String::new(),
            stderr: String::from_utf8_lossy(&build.stderr).into_owned(),
        };
    }
    let run = Command::new(target.join("debug").join(name))
        .output()
        .expect("could not start the program");
    Outcome {
        built: true,
        status: run.status.code(),
        stdout: String::from_utf8_lossy(&run.stdout).into_owned(),
        stderr: String::from_utf8_lossy(&run.stderr).into_owned(),
    }
}

/// Fail the test with a short message unless the program built, exited 0
/// and printed exactly `want`.
pub fn check(name: &str, want: &str) {
    let o = build_and_run(name);
    if !o.built {
        let first = o.stderr.lines().find(|l| l.starts_with("error")).unwrap_or("");
        panic!("twins/src/bin/{name}.rs does not compile yet: {first}\n(see it all with: cd twins; cargo build --bin {name})");
    }
    if o.status != Some(0) {
        let why = o.stderr.lines().find(|l| !l.is_empty() && !l.starts_with("thread") && !l.starts_with("note")).unwrap_or("");
        panic!("twins/src/bin/{name}.rs builds, but it stopped with status {:?}: {why}", o.status);
    }
    assert_eq!(o.stdout, want, "twins/src/bin/{name}.rs runs, but prints something else");
}
