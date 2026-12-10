//! The checks of checkpoint 1, run on this computer, not on the chip:
//!   cargo test -p course-pin --target x86_64-unknown-linux-gnu --test typestate
//! (make test runs it). Here src/regs.rs writes down each register
//! function a pin calls (make_output(3), set(3), ...) instead of storing to
//! the chip's registers; each check compares that list with what it wants.
//! What the compiler must refuse (set_high on an input pin, is_high on an
//! output pin) is checked by
//! the programs in tests/fail/, which make test builds for the chip.

mod common;

use course_pin::{regs::fake, Pin};

fn calls() -> Vec<String> {
    fake::take_calls()
}

fn main() {
    let mut c = common::Checks::new();

    c.check("into_output", "Pin::fake(3).into_output() calls make_output(3) once, and the pin keeps its number", || {
        calls();
        let out = Pin::fake(3).into_output();
        let got = calls();
        if got != ["make_output(3)"] || out.number() != 3 {
            return Err(format!("Pin::fake(3).into_output() made the calls {:?} and gave a pin numbered {}; want [\"make_output(3)\"] and 3 (checkpoint 1: into_output())", got, out.number()));
        }
        Ok(())
    });

    c.check("set_high", "set_high() on an output pin calls set(3); set_low() calls clear(3)", || {
        let mut out = Pin::fake(3).into_output();
        calls();
        out.set_high();
        let high = calls();
        out.set_low();
        let low = calls();
        if high != ["set(3)"] || low != ["clear(3)"] {
            return Err(format!("on Pin<Output> number 3, set_high() made {:?} and set_low() made {:?}; want [\"set(3)\"] and [\"clear(3)\"] (checkpoint 1: set_high() and set_low())", high, low));
        }
        Ok(())
    });

    c.check("into_input", "Pin::fake(1).into_input() calls make_input(1) once, and the pin keeps its number", || {
        calls();
        let inp = Pin::fake(1).into_input();
        let got = calls();
        if got != ["make_input(1)"] || inp.number() != 1 {
            return Err(format!("Pin::fake(1).into_input() made the calls {:?} and gave a pin numbered {}; want [\"make_input(1)\"] and 1 (checkpoint 1: into_input())", got, inp.number()));
        }
        Ok(())
    });

    c.check("is_high", "is_high() on an input pin reads level(1): true when the pad is high, false when it is low", || {
        let inp = Pin::fake(1).into_input();
        fake::set_level(1, true);
        calls();
        let up = inp.is_high();
        let read = calls();
        fake::set_level(1, false);
        let down = inp.is_high();
        calls();
        if read != ["level(1)"] || !up || down {
            return Err(format!("on Pin<Input> number 1, is_high() made {:?} and gave {} with the pad high, {} with it low; want [\"level(1)\"], true, false (checkpoint 1: is_high())", read, up, down));
        }
        Ok(())
    });

    c.check("modes", "a pin can change mode both ways: into_output().into_input() and into_input().into_output()", || {
        calls();
        let inp = Pin::fake(8).into_output().into_input();
        let got = calls();
        if got != ["make_output(8)", "make_input(8)"] || inp.number() != 8 {
            return Err(format!("Pin::fake(8).into_output().into_input() made the calls {:?} and gave a pin numbered {}; want [\"make_output(8)\", \"make_input(8)\"] and 8 (checkpoint 1)", got, inp.number()));
        }
        let out = Pin::fake(1).into_input().into_output();
        let got = calls();
        if got != ["make_input(1)", "make_output(1)"] || out.number() != 1 {
            return Err(format!("Pin::fake(1).into_input().into_output() made the calls {:?} and gave a pin numbered {}; want [\"make_input(1)\", \"make_output(1)\"] and 1 (checkpoint 1: into_output() on every mode)", got, out.number()));
        }
        Ok(())
    });

    c.check("size", "a Pin<Output> is one byte: the mode takes no memory", || {
        let size = core::mem::size_of::<Pin<course_pin::Output>>();
        if size != 1 {
            return Err(format!("size_of::<Pin<Output>>() is {size}; want 1 (the u8 pin number; the mode is a zero-sized marker)"));
        }
        Ok(())
    });

    c.finish();
}
