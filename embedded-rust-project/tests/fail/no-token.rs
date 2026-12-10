//! Must not compile (E0061): borrow_ref_mut() needs the CriticalSection
//! token that only critical_section::with hands out.
#![no_std]
#![no_main]

use core::cell::RefCell;
use critical_section::Mutex;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

static TICKS: Mutex<RefCell<u32>> = Mutex::new(RefCell::new(0));

#[main]
fn main() -> ! {
    let _ = esp_hal::init(esp_hal::Config::default());
    *TICKS.borrow_ref_mut() += 1; // no critical section?
    loop {}
}
