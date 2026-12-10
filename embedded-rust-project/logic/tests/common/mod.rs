//! What the check files share: run one check and print its PASS or FAIL line.
use std::panic::{self, AssertUnwindSafe};

pub struct Checks {
    pub passed: u32,
    pub failed: u32,
}

impl Checks {
    pub fn new() -> Self {
        panic::set_hook(Box::new(|_| {})); // check() prints the message itself
        Checks { passed: 0, failed: 0 }
    }

    /// Runs one check; Err(why) is a FAIL with that text, and a panic (such
    /// as todo!()) is a FAIL with the panic's message.
    pub fn check(&mut self, topic: &str, what: &str, f: impl FnOnce() -> Result<(), String>) {
        match panic::catch_unwind(AssertUnwindSafe(f)) {
            Ok(Ok(())) => {
                println!("PASS  {topic}: {what}");
                self.passed += 1;
            }
            Ok(Err(why)) => {
                println!("FAIL  {topic}: {why}");
                self.failed += 1;
            }
            Err(p) => {
                let msg = p
                    .downcast_ref::<String>()
                    .map(String::as_str)
                    .or_else(|| p.downcast_ref::<&str>().copied())
                    .unwrap_or("(no message)");
                println!("FAIL  {topic}: {what}: it panicked: {msg}");
                self.failed += 1;
            }
        }
    }

    /// The exit status: 0 if every check passed.
    pub fn finish(self) -> ! {
        let _ = panic::take_hook();
        std::process::exit(if self.failed == 0 { 0 } else { 1 })
    }
}
