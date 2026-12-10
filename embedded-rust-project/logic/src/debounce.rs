//! debounce.rs: Part 30's debounce.c in Rust (the course's own rule, from
//! crossing-project): every edge restarts the quiet time. Once the button
//! has been quiet, with no edge at all, for at least QUIET_MS, its level is
//! settled: if it settled at a new level, and that level is low (pressed:
//! the switch connects the pin to ground), that is one press. A press is
//! reported with the time its burst of edges BEGAN, so the quiet time does
//! not add to a reaction time. Times are ms; they wrap after 2^32 ms, and
//! every use is a wrapping_sub.

pub const QUIET_MS: u32 = 20;

pub struct Debounce {
    last_edge: u32,  // the time of the last edge
    first_edge: u32, // the time of the first edge of this burst
    settled_high: bool, // the last settled level: true up, false pressed
}

impl Debounce {
    /// Start with the button settled at `high`, as if its last edge were
    /// QUIET_MS ago.
    pub fn new(now: u32, high: bool) -> Self {
        let last = now.wrapping_sub(QUIET_MS);
        Debounce { last_edge: last, first_edge: last, settled_high: high }
    }

    /// An edge of the button at time now. An edge after a quiet time starts
    /// a new burst; every edge restarts the quiet time.
    pub fn edge(&mut self, now: u32) {
        if now.wrapping_sub(self.last_edge) >= QUIET_MS {
            self.first_edge = now;
        }
        self.last_edge = now;
    }

    /// A tick at time now, with the button's level now. Some(began) if this
    /// tick finds a press (began: its burst's first edge), None if not.
    pub fn tick(&mut self, now: u32, high: bool) -> Option<u32> {
        if now.wrapping_sub(self.last_edge) < QUIET_MS {
            return None; // still bouncing
        }
        if high == self.settled_high {
            return None; // nothing new
        }
        self.settled_high = high;
        if high {
            return None; // a release
        }
        Some(self.first_edge) // a press
    }
}
