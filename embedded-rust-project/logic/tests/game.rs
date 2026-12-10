//! The checks of checkpoint 3, run on this computer, not on the chip:
//!   cargo test -p reaction-logic --target x86_64-unknown-linux-gnu --test game
//! (make test runs it, and then again under Miri). They are Part 30's
//! tests/test_game.c, in Rust, with the same numbers: presses and ticks go
//! into the state machine and the checks look at what comes out. The ticks
//! here come every 10 ms, as in Part 30's tests (the chip ticks every 1 ms).
//! The waits come from course_rand (rand.rs): with seed 1 its first numbers
//! are 15496 and 24200, so the first two waits are
//! 1000 + 15496 % 2001 = 2489 ms and 1000 + 24200 % 2001 = 1188 ms.

mod common;

use reaction_logic::{Event, Game, Lights, State};

/// Ticks every 10 ms from `from` up to `to` (wrapping); the time of the
/// first tick that gives `want`, and stops there; None if no tick does.
fn tick_until(g: &mut Game, from: u32, to: u32, want: Event) -> Option<u32> {
    let mut t = from;
    while t.wrapping_sub(from) <= to.wrapping_sub(from) {
        if g.tick(t) == Some(want) {
            return Some(t);
        }
        t = t.wrapping_add(10);
    }
    None
}

/// A started round: Game::new(0), the first press at 101 with seed 1, so
/// that 101 + 2489 = 2590 is a tick: GO must come at that very tick.
fn start(g: &mut Game) -> Option<Event> {
    *g = Game::new(0);
    g.press(101, 1)
}

const OFF: Lights = Lights { wait: false, go: false };
const RED: Lights = Lights { wait: true, go: false };
const GREEN: Lights = Lights { wait: false, go: true };

fn main() {
    let mut c = common::Checks::new();

    c.check("press", "the first press (seed 1, at 101 ms) starts round 1 with a wait of 2489 ms", || {
        let mut g = Game::new(0);
        let ev = start(&mut g);
        if ev != Some(Event::Start { round: 1, wait: 2489 }) || g.state != State::Wait || g.rand.is_none() {
            return Err(format!("press() in Idle (seed 1, at 101 ms) gave {:?}, {:?}, round {}, wait {} ms, seeded {}; want Some(Start {{ round: 1, wait: 2489 }}), Wait, seeded true (checkpoint 3: seed once, then WAIT_MIN_MS + next() % (WAIT_SPAN_MS + 1))",
                ev, g.state, g.round, g.wait, g.rand.is_some()));
        }
        Ok(())
    });

    c.check("lights", "in Wait only the red LED is lit", || {
        let mut g = Game::new(0);
        start(&mut g);
        if g.lights() != RED {
            return Err(format!("lights() in Wait gave {:?}; want {:?} (checkpoint 3)", g.lights(), RED));
        }
        Ok(())
    });

    c.check("tick", "GO comes at the first tick at least 2489 ms after the start at 101 ms: 2590 ms; then only the green LED", || {
        let mut g = Game::new(0);
        start(&mut g);
        let go = tick_until(&mut g, 110, 4000, Event::Go);
        if go != Some(2590) || g.state != State::Go || g.go != 2590 || g.lights() != GREEN {
            return Err(format!("tick() gave Some(Go) at {:?}, go {}, lights {:?}; want Some(2590) (the first tick with now - entered >= wait), go 2590, {:?} (checkpoint 3)",
                go, g.go, g.lights(), GREEN));
        }
        Ok(())
    });

    c.check("press", "a press that began at 2877 ms is a time of 287 ms, the best so far; Show, both LEDs off", || {
        let mut g = Game::new(0);
        start(&mut g);
        tick_until(&mut g, 110, 4000, Event::Go);
        let ev = g.press(2877, 99);
        if ev != Some(Event::Time { round: 1, ms: 287, best: 287 }) || g.best != Some(287) || g.state != State::Show || g.lights() != OFF {
            return Err(format!("press() at 2877 ms in Go gave {:?}, best {:?}, {:?}, lights {:?}; want Some(Time {{ round: 1, ms: 287, best: 287 }}), Some(287), Show, {:?} (checkpoint 3)",
                ev, g.best, g.state, g.lights(), OFF));
        }
        Ok(())
    });

    c.check("tick", "a press in Show is ignored, and Show ends at the first tick 1500 ms after the press: 4380 ms", || {
        let mut g = Game::new(0);
        start(&mut g);
        tick_until(&mut g, 110, 4000, Event::Go);
        g.press(2877, 99);
        let ev = g.press(3000, 99);
        let ready = tick_until(&mut g, 2880, 6000, Event::Ready);
        if ev.is_some() || ready != Some(4380) || g.state != State::Idle {
            return Err(format!("a press in Show gave {:?} (want None); Some(Ready) came at {:?} (want Some(4380): the first tick with now - entered >= SHOW_MS), then {:?} (want Idle) (checkpoint 3)",
                ev, ready, g.state));
        }
        Ok(())
    });

    c.check("press", "round 2 does not seed again: its wait is course_rand's next number, 1188 ms", || {
        let mut g = Game::new(0);
        start(&mut g);
        tick_until(&mut g, 110, 4000, Event::Go);
        g.press(2877, 99);
        tick_until(&mut g, 2880, 6000, Event::Ready);
        let ev = g.press(5000, 1);
        if ev != Some(Event::Start { round: 2, wait: 1188 }) {
            return Err(format!("the second round's press gave {:?}; want Some(Start {{ round: 2, wait: 1188 }}) (checkpoint 3: Rand::new only on the game's first press)", ev));
        }
        Ok(())
    });

    c.check("press", "a press in Wait is too soon: Show, best unchanged", || {
        let mut g = Game::new(0);
        start(&mut g);
        tick_until(&mut g, 110, 4000, Event::Go);
        g.press(2877, 99);
        tick_until(&mut g, 2880, 6000, Event::Ready);
        g.press(5000, 1);
        let ev = g.press(5500, 1);
        if ev != Some(Event::TooSoon { round: 2 }) || g.state != State::Show || g.best != Some(287) {
            return Err(format!("press() in Wait gave {:?}, {:?}, best {:?}; want Some(TooSoon {{ round: 2 }}), Show, Some(287) (checkpoint 3)", ev, g.state, g.best));
        }
        let (early, end) = (g.tick(5500 + 1499), g.tick(5500 + 1500));
        if early.is_some() || end != Some(Event::Ready) {
            return Err(format!("after the too-soon press at 5500 ms, tick(6999) gave {:?} and tick(7000) gave {:?}; want None and Some(Ready) (checkpoint 3: Show starts at the press that ended the round)", early, end));
        }
        Ok(())
    });

    c.check("press", "times 300, 251, 400 ms: best goes 300, 251 and stays 251", || {
        let mut g = Game::new(0);
        start(&mut g);
        tick_until(&mut g, 110, 4000, Event::Go); // GO at 2590
        let first = g.press(2590 + 300, 1);
        tick_until(&mut g, 2900, 6000, Event::Ready);
        g.press(5000, 1); // round 2: wait 1188
        let go2 = tick_until(&mut g, 5010, 8000, Event::Go); // 5000 + 1188 -> 6190
        let second = g.press(go2.unwrap_or(0) + 251, 1);
        tick_until(&mut g, 6450, 9000, Event::Ready);
        g.press(9000, 1);
        let go3 = tick_until(&mut g, 9010, 13000, Event::Go);
        let third = g.press(go3.unwrap_or(0) + 400, 1);
        let want = (
            Some(Event::Time { round: 1, ms: 300, best: 300 }),
            Some(6190),
            Some(Event::Time { round: 2, ms: 251, best: 251 }),
            Some(Event::Time { round: 3, ms: 400, best: 251 }),
        );
        if (first, go2, second, third) != want {
            return Err(format!("times 300, 251 and 400 ms gave {:?}, {:?} (round 2's GO), {:?}, {:?}; want {:?}, {:?}, {:?}, {:?} (checkpoint 3: keep the smallest; None means none yet)",
                first, go2, second, third, want.0, want.1, want.2, want.3));
        }
        Ok(())
    });

    c.check("press", "a press that began 5 ms before GO (reported after GO) is too soon, not a time", || {
        let mut g = Game::new(0);
        start(&mut g);
        tick_until(&mut g, 110, 4000, Event::Go); // GO at 2590
        let ev = g.press(2585, 1);
        if ev != Some(Event::TooSoon { round: 1 }) || g.state != State::Show || g.best.is_some() {
            return Err(format!("a press that began at 2585 ms, with GO at 2590, gave {:?}, last {}, best {:?}; want Some(TooSoon {{ round: 1 }}) and no time (checkpoint 3: t.wrapping_sub(go) read as an i32 is negative)",
                ev, g.last, g.best));
        }
        let (early, end) = (g.tick(2585 + 1499), g.tick(2585 + 1500));
        if early.is_some() || end != Some(Event::Ready) {
            return Err(format!("after the press that began at 2585 ms, tick(4084) gave {:?} and tick(4085) gave {:?}; want None and Some(Ready) (checkpoint 3: Show starts at the press that ended the round)", early, end));
        }
        Ok(())
    });

    c.check("tick", "no press: too slow at 3590 ms, 1000 ms after GO; Show ends at 5090 ms, 1500 ms later", || {
        let mut g = Game::new(0);
        start(&mut g);
        tick_until(&mut g, 110, 4000, Event::Go);
        let slow = tick_until(&mut g, 2600, 5000, Event::TooSlow { round: 1 });
        let (state, lights) = (g.state, g.lights());
        let ready = tick_until(&mut g, 3600, 7000, Event::Ready);
        if slow != Some(3590) || state != State::Show || lights != OFF || ready != Some(5090) {
            return Err(format!("with no press after GO at 2590, Some(TooSlow) came at {:?}, then {:?} with lights {:?}, and Some(Ready) at {:?}; want Some(3590) (now - go >= TOO_SLOW_MS), Show, {:?}, Some(5090) (checkpoint 3)",
                slow, state, lights, ready, OFF));
        }
        Ok(())
    });

    c.check("tick", "ticks alone never start a round; the LEDs are off in Idle", || {
        let mut g = Game::new(0);
        let mut any = None;
        let mut t = 10;
        while t <= 5000 {
            any = any.or(g.tick(t));
            t += 10;
        }
        if any.is_some() || g.state != State::Idle || g.lights() != OFF {
            return Err(format!("ticks in Idle gave {:?}, state {:?}, lights {:?}; want None, Idle, {:?} (checkpoint 3)", any, g.state, g.lights(), OFF));
        }
        Ok(())
    });

    c.check("tick", "across the clock's wrap: GO at 4294967290 ms, a press at 5 ms is 11 ms; too slow at 994 ms", || {
        let mut g = Game::new(0);
        g.state = State::Go;
        g.go = 4294967290;
        g.entered = g.go;
        let ev = g.press(5, 1);
        let mut h = Game::new(0);
        h.state = State::Go;
        h.go = 4294967290;
        h.entered = h.go;
        let slow = tick_until(&mut h, 4294967290, 2000, Event::TooSlow { round: 0 });
        if ev != Some(Event::Time { round: 0, ms: 11, best: 11 }) || slow != Some(994) {
            return Err(format!("GO at 4294967290 ms: a press at 5 ms gave {:?} (want Some(Time {{ round: 0, ms: 11, best: 11 }})); too slow at {:?} (want Some(994)) (checkpoint 3: subtract times with wrapping_sub, never compare them)",
                ev, slow));
        }
        Ok(())
    });

    c.check("tick", "across the clock's wrap: Wait entered at 4294967000 ms with a wait of 2489 ends at 2194 ms; Show ends at 1204 ms", || {
        let mut g = Game::new(0);
        g.state = State::Wait;
        g.entered = 4294967000;
        g.wait = 2489;
        let go = tick_until(&mut g, 4294967000, 5000, Event::Go);
        let go_at = g.go;
        let mut h = Game::new(0);
        h.state = State::Show;
        h.entered = 4294967000;
        let ready = tick_until(&mut h, 4294967000, 5000, Event::Ready);
        if go != Some(2194) || go_at != 2194 || ready != Some(1204) {
            return Err(format!("entered at 4294967000 ms: a wait of 2489 gave Some(Go) at {:?}, go {} (want Some(2194), 2194); Show gave Some(Ready) at {:?} (want Some(1204)) (checkpoint 3: subtract times with wrapping_sub, never compare them)",
                go, go_at, ready));
        }
        Ok(())
    });

    c.finish();
}
