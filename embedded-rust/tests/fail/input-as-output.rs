//! Must not compile (E0277): show() wants an OutputPin, and an Input is not one.
#![no_std]
#![no_main]

use drivers::show;
use embedded_rust::button;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut b = button(p.GPIO1);
    let _ = show(&mut b, true); // light the button?
    loop {}
}
