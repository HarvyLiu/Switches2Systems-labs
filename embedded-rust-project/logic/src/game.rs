//! game.rs: Part 30's reaction game as a state machine, in Rust (the
//! course's own rules, unchanged). Times are ms and wrap after 2^32 ms:
//! every time is used only in a wrapping_sub.
//!
//!   Idle  both LEDs off. A press starts a round: Wait.
//!   Wait  the red LED is lit for a random wait, WAIT_MIN_MS to
//!         WAIT_MIN_MS + WAIT_SPAN_MS. A press here is "too soon": Show.
//!   Go    the green LED is lit. A press gives the reaction time: Show.
//!         No press within TOO_SLOW_MS is "too slow": Show. A press that
//!         began before GO (and settled after it) is too soon as well.
//!   Show  both LEDs off for SHOW_MS; presses are ignored. Then Idle.
//!
//! main() calls press() when the debounce reports a press, with the time
//! the press BEGAN, and tick() at every new millisecond.

use crate::rand::Rand;

pub const WAIT_MIN_MS: u32 = 1000; // the shortest random wait
pub const WAIT_SPAN_MS: u32 = 2000; // the wait is WAIT_MIN_MS + (0 ..= WAIT_SPAN_MS)
pub const TOO_SLOW_MS: u32 = 1000; // no press this long after GO: "too slow"
pub const SHOW_MS: u32 = 1500; // how long a result stays before the next round

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum State {
    Idle,
    Wait,
    Go,
    Show,
}

/// What happened. Each event carries what main() prints about it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Event {
    Start { round: u32, wait: u32 },
    Go,
    Time { round: u32, ms: u32, best: u32 },
    TooSoon { round: u32 },
    TooSlow { round: u32 },
    Ready,
}

/// Which LEDs are lit.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Lights {
    pub wait: bool, // the red LED: get ready
    pub go: bool,   // the green LED: press now
}

pub struct Game {
    pub state: State,
    pub entered: u32,      // when this state began (ms)
    pub wait: u32,         // this round's random wait (ms)
    pub go: u32,           // when GO began (ms)
    pub last: u32,         // the last reaction time (ms)
    pub best: Option<u32>, // the best reaction time so far; None: none yet
    pub round: u32,        // rounds started so far
    pub rand: Option<Rand>, // None until the game's first press seeds it
}

impl Game {
    /// Idle at time now, no rounds yet, not seeded.
    pub fn new(now: u32) -> Self {
        Game { state: State::Idle, entered: now, wait: 0, go: 0, last: 0, best: None, round: 0, rand: None }
    }

    fn enter(&mut self, state: State, now: u32) {
        self.state = state;
        self.entered = now;
    }

    /// Checkpoint 3: a press that began at time t. seed is used only by the
    /// game's very first press. Some(Start), Some(Time) or Some(TooSoon),
    /// or None if the press is ignored (in Show).
    pub fn press(&mut self, t: u32, seed: u32) -> Option<Event> {
        // TODO (checkpoint 3): Part 30's game_press(), with a match on self.state
        let _ = (t, seed); // unused until you write this function
        todo!("checkpoint 3: Game::press()")
    }

    /// Checkpoint 3: a tick at time now. Some(Go), Some(TooSlow),
    /// Some(Ready) (Show is over), or None.
    pub fn tick(&mut self, now: u32) -> Option<Event> {
        // TODO (checkpoint 3): Part 30's game_tick()
        let _ = now; // unused until you write this function
        todo!("checkpoint 3: Game::tick()")
    }

    /// Checkpoint 3: the red LED in Wait, the green one in Go, none otherwise.
    pub fn lights(&self) -> Lights {
        // TODO (checkpoint 3): Part 30's game_leds()
        todo!("checkpoint 3: Game::lights()")
    }
}
