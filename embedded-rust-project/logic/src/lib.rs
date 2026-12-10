//! reaction-logic: the reaction game without its chip (Part 30's rules, in
//! Rust). Nothing here touches a register, so make test runs it on this
//! computer, and under Miri.
//!   rand.rs      course_rand from snake-project, unchanged (given)
//!   debounce.rs  crossing-project's quiet-time rule with the press's first
//!                edge, as in Part 30 (given)
//!   game.rs      the game's state machine (checkpoint 3)
//!   shared.rs    what the 1 ms tick handler and main() share (checkpoint 4)
#![no_std]

pub mod debounce;
pub mod game;
pub mod rand;
pub mod shared;

pub use debounce::{Debounce, QUIET_MS};
pub use game::{Event, Game, Lights, State, SHOW_MS, TOO_SLOW_MS, WAIT_MIN_MS, WAIT_SPAN_MS};
pub use rand::Rand;
pub use shared::{Press, Shared, Slot};

use embedded_hal::digital::OutputPin;

/// Any embedded-hal output pin on or off: esp-hal's Output and the course's
/// Pin<Output> both qualify.
pub fn show<P: OutputPin>(pin: &mut P, on: bool) -> Result<(), P::Error> {
    if on { pin.set_high() } else { pin.set_low() }
}
