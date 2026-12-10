//! The checks of checkpoint 3, run on this computer, not on the chip:
//!   cargo test -p drivers --target x86_64-unknown-linux-gnu --test check
//! (make test runs it). show() and who_am_i() are generic over
//! embedded-hal's traits, so they also work with the fakes below: a pin
//! that writes down every call, and an I2C bus with one target at 0x68 (an
//! MPU-6050 whose WHO_AM_I register, 0x75, holds 0x68).
//! Each check prints one PASS or FAIL line.

use drivers::{show, who_am_i};
use embedded_hal::digital::{self, OutputPin};
use embedded_hal::i2c::{self, I2c, NoAcknowledgeSource, Operation};
use std::panic::{self, AssertUnwindSafe};

// ------------------------------------------------------------- a fake pin

struct FakePin {
    calls: Vec<&'static str>,
    broken: bool, // every call fails
}

impl digital::ErrorType for FakePin {
    type Error = digital::ErrorKind;
}

impl OutputPin for FakePin {
    fn set_high(&mut self) -> Result<(), Self::Error> {
        self.calls.push("set_high");
        if self.broken { Err(digital::ErrorKind::Other) } else { Ok(()) }
    }
    fn set_low(&mut self) -> Result<(), Self::Error> {
        self.calls.push("set_low");
        if self.broken { Err(digital::ErrorKind::Other) } else { Ok(()) }
    }
}

// --------------------------------------------------------- a fake I2C bus

#[derive(Debug, PartialEq)]
enum Op {
    Write(Vec<u8>),
    Read(usize),
}

/// One target, at `addr`; reading register `r` gives 0x68 for WHO_AM_I and
/// r + 1 for any other register. It keeps the last register number it was
/// sent until another write sends a new one.
struct FakeBus {
    addr: u8,
    reg: u8,
    transactions: Vec<(u8, Vec<Op>)>,
}

impl i2c::ErrorType for FakeBus {
    type Error = i2c::ErrorKind;
}

impl I2c for FakeBus {
    fn transaction(&mut self, address: u8, operations: &mut [Operation<'_>]) -> Result<(), Self::Error> {
        let mut seen = Vec::new();
        for op in operations.iter_mut() {
            match op {
                Operation::Write(bytes) => {
                    seen.push(Op::Write(bytes.to_vec()));
                    if address == self.addr {
                        if let Some(&r) = bytes.first() {
                            self.reg = r;
                        }
                    }
                }
                Operation::Read(buf) => {
                    seen.push(Op::Read(buf.len()));
                    for (i, b) in buf.iter_mut().enumerate() {
                        let r = self.reg.wrapping_add(i as u8);
                        *b = if r == 0x75 { 0x68 } else { r.wrapping_add(1) };
                    }
                }
            }
        }
        self.transactions.push((address, seen));
        if address == self.addr {
            Ok(())
        } else {
            Err(i2c::ErrorKind::NoAcknowledge(NoAcknowledgeSource::Address))
        }
    }
}

fn describe(t: &[(u8, Vec<Op>)]) -> String {
    let one = |(a, ops): &(u8, Vec<Op>)| {
        let ops: Vec<String> = ops
            .iter()
            .map(|o| match o {
                Op::Write(b) => format!("write [{}]", b.iter().map(|x| format!("0x{x:02x}")).collect::<Vec<_>>().join(", ")),
                Op::Read(n) => format!("read {} byte(s)", n),
            })
            .collect();
        format!("0x{:02x} [{}]", a, ops.join(", "))
    };
    if t.is_empty() {
        "no transaction".to_string()
    } else {
        t.iter().map(one).collect::<Vec<_>>().join(" then ")
    }
}

/// A who_am_i() result as the checks print it: Ok(0x68) or Err(...).
fn res(r: &Result<u8, i2c::ErrorKind>) -> String {
    match r {
        Ok(v) => format!("Ok(0x{v:02x})"),
        Err(e) => format!("Err({e:?})"),
    }
}

// ----------------------------------------------------------------- checks

/// Runs one check; a panic (such as todo!()) is a FAIL with its message.
fn check(passed: &mut u32, failed: &mut u32, topic: &str, what: &str, f: impl FnOnce() -> Result<(), String>) {
    match panic::catch_unwind(AssertUnwindSafe(f)) {
        Ok(Ok(())) => {
            println!("PASS  {topic}: {what}");
            *passed += 1;
        }
        Ok(Err(why)) => {
            println!("FAIL  {topic}: {why}");
            *failed += 1;
        }
        Err(p) => {
            let msg = p
                .downcast_ref::<String>()
                .map(String::as_str)
                .or_else(|| p.downcast_ref::<&str>().copied())
                .unwrap_or("(no message)");
            println!("FAIL  {topic}: {what}: it panicked: {msg}");
            *failed += 1;
        }
    }
}

fn main() {
    panic::set_hook(Box::new(|_| {})); // check() prints the message itself
    let (mut passed, mut failed) = (0, 0);
    let (p, f) = (&mut passed, &mut failed);

    check(p, f, "show", "show(&mut pin, true) calls set_high() once and gives Ok(())", || {
        let mut pin = FakePin { calls: vec![], broken: false };
        let r = show(&mut pin, true);
        if pin.calls != ["set_high"] || r.is_err() {
            return Err(format!("show(&mut pin, true) made the calls {:?} and gave {:?}; want [\"set_high\"] and Ok(())", pin.calls, r));
        }
        Ok(())
    });

    check(p, f, "show", "show(&mut pin, false) calls set_low() once and gives Ok(())", || {
        let mut pin = FakePin { calls: vec![], broken: false };
        let r = show(&mut pin, false);
        if pin.calls != ["set_low"] || r.is_err() {
            return Err(format!("show(&mut pin, false) made the calls {:?} and gave {:?}; want [\"set_low\"] and Ok(())", pin.calls, r));
        }
        Ok(())
    });

    check(p, f, "show", "a pin's error comes back out of show()", || {
        let mut pin = FakePin { calls: vec![], broken: true };
        let r = show(&mut pin, true);
        if r != Err(digital::ErrorKind::Other) {
            return Err(format!("with a pin whose set_high() gives Err(Other), show() gave {:?}; want Err(Other)", r));
        }
        Ok(())
    });

    check(p, f, "who_am_i", "who_am_i(&mut bus, 0x68) gives Ok(0x68)", || {
        let mut bus = FakeBus { addr: 0x68, reg: 0, transactions: vec![] };
        let r = who_am_i(&mut bus, 0x68);
        if r != Ok(0x68) {
            return Err(format!("who_am_i(&mut bus, 0x68) gave {} after {}; want Ok(0x68)", res(&r), describe(&bus.transactions)));
        }
        Ok(())
    });

    check(p, f, "who_am_i", "one transaction: write [0x75], repeated START, read 1 byte (write_read)", || {
        let mut bus = FakeBus { addr: 0x68, reg: 0, transactions: vec![] };
        let _ = who_am_i(&mut bus, 0x68);
        let want = vec![(0x68u8, vec![Op::Write(vec![0x75]), Op::Read(1)])];
        if bus.transactions != want {
            return Err(format!("the bus saw {}; want {} (one write_read)", describe(&bus.transactions), describe(&want)));
        }
        Ok(())
    });

    check(p, f, "who_am_i", "with no target at 0x69, the NACK comes back as Err", || {
        let mut bus = FakeBus { addr: 0x68, reg: 0, transactions: vec![] };
        let r = who_am_i(&mut bus, 0x69);
        let want = Err(i2c::ErrorKind::NoAcknowledge(NoAcknowledgeSource::Address));
        if r != want {
            return Err(format!("who_am_i(&mut bus, 0x69), with nobody at 0x69, gave {}; want {}", res(&r), res(&want)));
        }
        Ok(())
    });

    let _ = panic::take_hook();
    std::process::exit(if failed == 0 { 0 } else { 1 });
}
