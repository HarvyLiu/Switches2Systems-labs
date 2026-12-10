//! Must not compile (E0599): an Input has no set_high().
#![no_std]
#![no_main]

use embedded_rust::button;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut b = button(p.GPIO1);
    b.set_high(); // drive the button's pin high?
    loop {}
}
