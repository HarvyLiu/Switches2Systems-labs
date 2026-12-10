//! The checks of checkpoint 4, run on this computer, not on the chip:
//!   cargo test -p reaction-logic --target x86_64-unknown-linux-gnu --test shared
//! (make test runs it, and then again under Miri). Here the button is a
//! fake InputPin that plays a list of levels, one per tick, and the
//! critical section is the critical-section crate's own "std" one (a lock)
//! instead of esp-hal's (interrupts off). shared::tick() is called as the
//! timer's handler calls it on the chip, once per ms.

mod common;

use core::cell::RefCell;
use core::convert::Infallible;
use critical_section::Mutex;
use embedded_hal::digital::{ErrorType, InputPin};
use reaction_logic::{shared, Press, Shared, Slot};

/// A button that reads `levels[k]` at its k-th read (true: up), and stays
/// at the last level after the list ends.
struct FakeButton {
    levels: Vec<bool>,
    reads: usize,
}

impl ErrorType for FakeButton {
    type Error = Infallible;
}

impl InputPin for FakeButton {
    fn is_high(&mut self) -> Result<bool, Infallible> {
        let k = self.reads.min(self.levels.len() - 1);
        self.reads += 1;
        Ok(self.levels[k])
    }
    fn is_low(&mut self) -> Result<bool, Infallible> {
        self.is_high().map(|h| !h)
    }
}

/// A slot whose button reads up at Shared::new, then up for ticks 1 to 99,
/// down for 100, up 101, down 102, up 103, then down from 104 on: one
/// bouncy press. Its last edge is at tick 104, so it settles at tick
/// 104 + 20 = 124, and it began at tick 100.
fn bouncy() -> Slot<FakeButton> {
    let mut levels = vec![true; 100]; // Shared::new's read, then ticks 1-99
    levels.extend([false, true, false, true, false]); // ticks 100-104
    let s = Shared::new(FakeButton { levels, reads: 0 });
    Mutex::new(RefCell::new(Some(s)))
}

/// Calls shared::tick() n times and gives every press take() returned
/// along the way (taking after every tick), with the tick count then.
fn run(slot: &Slot<FakeButton>, n: u32) -> Vec<(u32, Press)> {
    let mut got = Vec::new();
    for _ in 0..n {
        shared::tick(slot);
        if let (now, Some(p)) = shared::take(slot) {
            got.push((now, p));
        }
    }
    got
}

fn main() {
    let mut c = common::Checks::new();

    c.check("tick", "every call of tick() is one ms: after 50 calls, take() gives the time 50", || {
        let slot = bouncy();
        for _ in 0..50 {
            shared::tick(&slot);
        }
        let (now, press) = shared::take(&slot);
        if now != 50 || press.is_some() {
            return Err(format!("after 50 calls of tick() with the button up, take() gave ({now}, {press:?}); want (50, None) (checkpoint 4: tick() adds 1 to ticks)"));
        }
        Ok(())
    });

    c.check("tick", "a bouncy press (edges at ticks 100-104) is one press: began 100, settled 124", || {
        let slot = bouncy();
        let got = run(&slot, 200);
        let want = vec![(124, Press { began: 100, settled: 124 })];
        if got != want {
            return Err(format!("200 ticks with edges at 100, 101, 102, 103 and 104 gave the presses {got:?} (time, press); want {want:?} (checkpoint 4: an edge is a change of level since the last tick: debounce.edge(ticks); then debounce.tick(ticks, level))"));
        }
        Ok(())
    });

    c.check("take", "take() hands each press over once: a second take() gives None", || {
        let slot = bouncy();
        for _ in 0..130 {
            shared::tick(&slot);
        }
        let first = shared::take(&slot);
        let second = shared::take(&slot);
        let want = (130, Some(Press { began: 100, settled: 124 }));
        if first != want || second != (130, None) {
            return Err(format!("after 130 ticks, take() gave {first:?} and then {second:?}; want {want:?} and then (130, None) (checkpoint 4: press.take() leaves None)"));
        }
        Ok(())
    });

    c.check("tick", "a release is not a press, and a 3 ms glitch is ignored", || {
        // down from the start (settled down), up from tick 10 (a release),
        // then down for ticks 50-52 only (a glitch: up again before 20 ms of quiet)
        let mut levels = vec![false; 10];
        levels.extend(vec![true; 40]); // ticks 10-49
        levels.extend([false, false, false]); // ticks 50-52
        levels.push(true); // tick 53 on
        let slot: Slot<FakeButton> = Mutex::new(RefCell::new(Some(Shared::new(FakeButton { levels, reads: 0 }))));
        let got = run(&slot, 200);
        if !got.is_empty() {
            return Err(format!("a release at tick 10 and a glitch at ticks 50-52 gave the presses {got:?}; want none (checkpoint 4: use debounce.tick()'s answer as it is)"));
        }
        Ok(())
    });

    c.check("take", "an empty slot (before main() fills it): tick() does nothing and take() gives (0, None)", || {
        let slot: Slot<FakeButton> = Mutex::new(RefCell::new(None));
        shared::tick(&slot);
        let got = shared::take(&slot);
        if got != (0, None) {
            return Err(format!("with the slot still None, tick() then take() gave {got:?}; want (0, None) (checkpoint 4)"));
        }
        Ok(())
    });

    c.finish();
}
