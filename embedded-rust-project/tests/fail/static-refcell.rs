//! Must not compile (E0277): a RefCell in a static, with no Mutex around
//! it. The tick handler and main() could both borrow it at once.
#![no_std]
#![no_main]

use core::cell::RefCell;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

static TICKS: RefCell<u32> = RefCell::new(0);

#[main]
fn main() -> ! {
    let _ = esp_hal::init(esp_hal::Config::default());
    *TICKS.borrow_mut() += 1;
    loop {}
}
