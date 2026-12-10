//! game: Part 30's reaction game, in Rust (the course's design; the rules
//! and the wiring are Part 30's). Button GPIO1 to GND, red LED GPIO3
//! (wait), green LED GPIO8 (go).
//!
//! Press the button: the red LED lights for a random 1 to 3 s, then the
//! green one. Press again as fast as you can: the time from green to your
//! press goes out on the UART, with the best time so far. A press while
//! the LED is still red is "too soon"; no press within 1 s of green is
//! "too slow".
//!   - the red LED and the button: the course's typestate Pin (pin/,
//!     checkpoints 1 and 2); the green LED: esp-hal's Output. One generic
//!     show() drives both.
//!   - a 1 ms timer interrupt (TIMG0) samples and debounces the button; it
//!     shares its state with main() through a critical-section Mutex
//!     (logic/src/shared.rs, checkpoint 4)
//!   - main() runs the game (logic/src/game.rs, checkpoint 3) and feeds
//!     TIMG1's watchdog, which resets the chip if main() stops for 2 s
#![no_std]
#![no_main]

use core::cell::RefCell;
use course_pin::{Input, Pin};
use critical_section::Mutex;
use esp_backtrace as _;
use esp_hal::{
    Blocking, handler,
    gpio::{Level, Output, OutputConfig},
    main,
    time::{Duration, Instant},
    timer::{
        PeriodicTimer,
        timg::{MwdtStage, TimerGroup},
    },
};
use esp_println::println;
use reaction_logic::{Event, Game, Shared, Slot, shared, show};

esp_bootloader_esp_idf::esp_app_desc!();

/// What the tick handler and main() share: the button and its debounce.
static SHARED: Slot<Pin<Input>> = Mutex::new(RefCell::new(None));
/// The timer, so the handler can acknowledge its interrupt.
static TIMER: Mutex<RefCell<Option<PeriodicTimer<'static, Blocking>>>> = Mutex::new(RefCell::new(None));

/// Every 1 ms: one tick of the button's debounce, then acknowledge the timer.
#[handler]
fn on_tick() {
    shared::tick(&SHARED);
    critical_section::with(|cs| {
        if let Some(t) = TIMER.borrow_ref_mut(cs).as_mut() {
            t.clear_interrupt();
        }
    });
}

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    println!("== reaction game (Rust) ==");

    let mut red = Pin::new(p.GPIO3).into_output();
    let mut green = Output::new(p.GPIO8, Level::Low, OutputConfig::default());
    let button = Pin::new(p.GPIO1).into_input();

    // The button goes into SHARED before the timer starts.
    critical_section::with(|cs| SHARED.borrow_ref_mut(cs).replace(Shared::new(button)));
    let tg0 = TimerGroup::new(p.TIMG0);
    let mut timer = PeriodicTimer::new(tg0.timer0);
    timer.set_interrupt_handler(on_tick);
    timer.start(Duration::from_millis(1)).unwrap();
    timer.listen();
    critical_section::with(|cs| TIMER.borrow_ref_mut(cs).replace(timer));

    let tg1 = TimerGroup::new(p.TIMG1);
    let mut wdt = tg1.wdt;
    wdt.set_timeout(MwdtStage::Stage0, Duration::from_millis(2000));
    wdt.enable();
    println!("press the button to start a round");
    println!("TIMG1 watchdog armed: 2000 ms, fed only by the main loop");

    let mut game = Game::new(0);
    let mut seen = 0; // the last tick the game was given
    loop {
        wdt.feed();
        let (now, press) = shared::take(&SHARED);
        let ev = if let Some(got) = press {
            println!("press: began {} ms, settled {} ms", got.began, got.settled);
            // the seed, if this is the game's first press: the time in us
            let seed = Instant::now().duration_since_epoch().as_micros() as u32;
            game.press(got.began, seed)
        } else if now != seen {
            seen = now;
            game.tick(now)
        } else {
            None
        };
        match ev {
            Some(Event::Start { round, wait }) => println!("round {}: wait {} ms", round, wait),
            Some(Event::Go) => println!("GO"),
            Some(Event::Time { round, ms, best }) => println!("round {}: {} ms (best {} ms)", round, ms, best),
            Some(Event::TooSoon { round }) => println!("round {}: too soon", round),
            Some(Event::TooSlow { round }) => println!("round {}: too slow", round),
            Some(Event::Ready) | None => {}
        }
        let lights = game.lights();
        let _ = show(&mut red, lights.wait);
        let _ = show(&mut green, lights.go);
    }
}
