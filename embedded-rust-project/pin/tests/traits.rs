//! The checks of checkpoint 2, run on this computer, not on the chip:
//!   cargo test -p course-pin --target x86_64-unknown-linux-gnu --test traits
//! (make test runs it). The functions below are generic: they know only
//! embedded-hal's OutputPin and InputPin, as reaction_logic::show does.
//! That the compiler refuses an input pin where an OutputPin is wanted is
//! checked by tests/fail/input-as-output.rs, which make test builds.

mod common;

use course_pin::{regs::fake, Pin};
use embedded_hal::digital::{InputPin, OutputPin};

/// Any embedded-hal output pin.
fn light<P: OutputPin>(pin: &mut P, on: bool) -> Result<(), P::Error> {
    if on { pin.set_high() } else { pin.set_low() }
}

/// Any embedded-hal input pin: (is_high, is_low).
fn read<P: InputPin>(pin: &mut P) -> (Result<bool, P::Error>, Result<bool, P::Error>) {
    let high = pin.is_high();
    let low = pin.is_low();
    (high, low)
}

fn calls() -> Vec<String> {
    fake::take_calls()
}

fn main() {
    let mut c = common::Checks::new();

    c.check("OutputPin", "through OutputPin, set_high() on Pin<Output> 8 calls set(8) and gives Ok(())", || {
        let mut out = Pin::fake(8).into_output();
        calls();
        let r = light(&mut out, true);
        let got = calls();
        if got != ["set(8)"] || r != Ok(()) {
            return Err(format!("OutputPin::set_high() on Pin<Output> 8 made {:?} and gave {:?}; want [\"set(8)\"] and Ok(()) (checkpoint 2: impl OutputPin for Pin<Output>)", got, r));
        }
        Ok(())
    });

    c.check("OutputPin", "through OutputPin, set_low() on Pin<Output> 8 calls clear(8) and gives Ok(())", || {
        let mut out = Pin::fake(8).into_output();
        calls();
        let r = light(&mut out, false);
        let got = calls();
        if got != ["clear(8)"] || r != Ok(()) {
            return Err(format!("OutputPin::set_low() on Pin<Output> 8 made {:?} and gave {:?}; want [\"clear(8)\"] and Ok(()) (checkpoint 2: impl OutputPin for Pin<Output>)", got, r));
        }
        Ok(())
    });

    c.check("InputPin", "through InputPin, a high pad gives is_high Ok(true) and is_low Ok(false)", || {
        let mut inp = Pin::fake(1).into_input();
        fake::set_level(1, true);
        let r = read(&mut inp);
        if r != (Ok(true), Ok(false)) {
            return Err(format!("with the pad high, InputPin's is_high() and is_low() on Pin<Input> 1 gave {:?}; want (Ok(true), Ok(false)) (checkpoint 2: impl InputPin for Pin<Input>)", r));
        }
        Ok(())
    });

    c.check("InputPin", "through InputPin, a low pad gives is_high Ok(false) and is_low Ok(true)", || {
        let mut inp = Pin::fake(1).into_input();
        fake::set_level(1, false);
        let r = read(&mut inp);
        if r != (Ok(false), Ok(true)) {
            return Err(format!("with the pad low, InputPin's is_high() and is_low() on Pin<Input> 1 gave {:?}; want (Ok(false), Ok(true)) (checkpoint 2: impl InputPin for Pin<Input>)", r));
        }
        Ok(())
    });

    c.finish();
}
