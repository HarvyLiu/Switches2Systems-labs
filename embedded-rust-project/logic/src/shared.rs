//! shared.rs: what the 1 ms tick handler and main() share (checkpoint 4).
//!
//! The handler can run between any two instructions of main(), so the
//! shared state lives in one static of type Slot<B>:
//!   critical_section::Mutex  makes the static allowed (it is Sync when its
//!                            contents are Send) and opens only with a
//!                            CriticalSection token;
//!   RefCell                  lets the code that holds the token change it
//!                            (the borrow is checked at run time);
//!   Option                   None until main() has the button to put in it.
//! critical_section::with(|cs| ...) turns interrupts off, runs the closure
//! with the token cs, and turns them back on as they were: Part 29's
//! "disable interrupts around shared data", which the compiler now checks.

use core::cell::RefCell;
use critical_section::Mutex;
use embedded_hal::digital::InputPin;

use crate::debounce::Debounce;

/// A press the handler found and main() has not taken yet.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Press {
    pub began: u32,   // its first edge (ms)
    pub settled: u32, // the tick that saw it settle (ms)
}

/// The handler's state: the button, its debounce, the clock and the news.
pub struct Shared<B> {
    pub button: B,
    pub debounce: Debounce,
    pub high: bool,           // the level the last tick read
    pub ticks: u32,           // ms since the timer started
    pub press: Option<Press>, // waiting for main()
}

impl<B: InputPin> Shared<B> {
    /// At tick 0, with the button's level now.
    pub fn new(mut button: B) -> Self {
        let high = button.is_high().unwrap_or(true);
        Shared { button, debounce: Debounce::new(0, high), high, ticks: 0, press: None }
    }
}

pub type Slot<B> = Mutex<RefCell<Option<Shared<B>>>>;

/// Checkpoint 4: the tick handler's work, once every ms. In one critical
/// section: count the tick; read the button, and if its level changed,
/// that is an edge (debounce.edge); then debounce.tick, and a press it
/// finds goes into `press` for main().
pub fn tick<B: InputPin>(slot: &Slot<B>) {
    // TODO (checkpoint 4): critical_section::with(|cs| { ... slot.borrow_ref_mut(cs) ... })
    let _ = slot; // unused until you write this function
    todo!("checkpoint 4: shared::tick()")
}

/// Checkpoint 4: main()'s side, in one critical section: the time now (the
/// tick count) and the waiting press, which is taken (left as None), so
/// each press reaches main() once. (0, None) while the slot is empty.
pub fn take<B>(slot: &Slot<B>) -> (u32, Option<Press>) {
    // TODO (checkpoint 4): one critical section; Option::take() leaves None behind
    let _ = slot; // unused until you write this function
    todo!("checkpoint 4: shared::take()")
}
