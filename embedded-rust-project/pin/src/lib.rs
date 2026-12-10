//! course-pin: the course's own typestate pin (esp-hal 1.x has no pin
//! typestate of its own; this one is the course's design).
//!
//! A `Pin<MODE>` is a pin number plus a mode. The mode is a zero-sized
//! marker type (Unconfigured, Output or Input), so it takes no memory at
//! all: it exists only for the compiler, which uses it to decide which
//! methods a pin has.
//!
//! As given, this pin is Part 30's C pin in Rust clothes: every method is
//! in one `impl<MODE> Pin<MODE>` block, so an input pin has set_high() and
//! an output pin has is_high(). The two checkpoints move each method to
//! where it belongs:
//!   - checkpoint 1: set_high and set_low only on Pin<Output>, is_high only
//!     on Pin<Input>; into_output and into_input on every mode
//!   - checkpoint 2: embedded-hal's OutputPin for Pin<Output> and InputPin
//!     for Pin<Input>, so generic code such as reaction_logic::show takes
//!     the course pin as it takes esp-hal's Output
#![cfg_attr(target_arch = "riscv32", no_std)]

use core::convert::Infallible;
use embedded_hal::digital::{ErrorType, InputPin, OutputPin};

pub mod regs;

/// The modes: zero-sized marker types.
pub struct Unconfigured;
pub struct Output;
pub struct Input;

pub struct Pin<MODE> {
    n: u8,       // the GPIO number
    _mode: MODE, // zero-sized: Unconfigured, Output or Input
}

impl<MODE> Pin<MODE> {
    /// The GPIO number.
    pub fn number(&self) -> u8 {
        self.n
    }
}

#[cfg(target_arch = "riscv32")]
impl Pin<Unconfigured> {
    /// Takes esp-hal's singleton for this pin (for example `p.GPIO3`) and
    /// keeps only its number. Taking it by value moves it in here, so
    /// nothing else can have that pin.
    pub fn new(pin: impl esp_hal::gpio::Pin + 'static) -> Self {
        // TODO (checkpoint 1): a Pin<Unconfigured> with pin.number()
        let _ = pin; // unused until you write this function
        todo!("checkpoint 1: Pin::new()")
    }
}

/// On this computer there are no singletons: the checks make pins from a number.
#[cfg(not(target_arch = "riscv32"))]
impl Pin<Unconfigured> {
    pub fn fake(n: u8) -> Self {
        Pin { n, _mode: Unconfigured }
    }
}

// ------------------------------------------------------------ checkpoint 1

// TODO (checkpoint 1): give each method the mode it belongs to. Keep
// into_output and into_input here, for every mode; move set_high and
// set_low into an `impl Pin<Output>` block and is_high into an
// `impl Pin<Input>` block. Then write each body: one call to a function in
// regs.rs, and for into_output and into_input the new Pin.
impl<MODE> Pin<MODE> {
    pub fn into_output(self) -> Pin<Output> {
        todo!("checkpoint 1: into_output()")
    }

    pub fn into_input(self) -> Pin<Input> {
        todo!("checkpoint 1: into_input()")
    }

    pub fn set_high(&mut self) {
        todo!("checkpoint 1: set_high()")
    }

    pub fn set_low(&mut self) {
        todo!("checkpoint 1: set_low()")
    }

    pub fn is_high(&self) -> bool {
        todo!("checkpoint 1: is_high()")
    }
}

// ------------------------------------------------------------ checkpoint 2

/// The course pin's register writes cannot fail: Infallible is a type with
/// no values, so a Result<(), Infallible> is always Ok.
impl<MODE> ErrorType for Pin<MODE> {
    type Error = Infallible;
}

// TODO (checkpoint 2): OutputPin only for Pin<Output> and InputPin only for
// Pin<Input>; each method calls the pin's own method from checkpoint 1 and
// returns Ok. In InputPin's methods, write Pin::<Input>::is_high(self): the
// trait's is_high takes &mut self and yours &self, so self.is_high() would
// find the trait's method first and call itself forever. (For set_high both
// take &mut self and Rust picks your own; Pin::<Output>::set_high(self) does
// no harm there.)
impl<MODE> OutputPin for Pin<MODE> {
    fn set_high(&mut self) -> Result<(), Infallible> {
        todo!("checkpoint 2: OutputPin::set_high()")
    }
    fn set_low(&mut self) -> Result<(), Infallible> {
        todo!("checkpoint 2: OutputPin::set_low()")
    }
}

impl<MODE> InputPin for Pin<MODE> {
    fn is_high(&mut self) -> Result<bool, Infallible> {
        todo!("checkpoint 2: InputPin::is_high()")
    }
    fn is_low(&mut self) -> Result<bool, Infallible> {
        todo!("checkpoint 2: InputPin::is_low()")
    }
}
