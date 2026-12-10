//! Must not compile (E0599): a Pin<Output> has no is_high() (checkpoint 1).
#![no_std]
#![no_main]

use course_pin::Pin;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let red = Pin::new(p.GPIO3).into_output();
    let _ = red.is_high(); // read the red LED's pin as an input?
    loop {}
}
