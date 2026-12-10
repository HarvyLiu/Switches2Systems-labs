//! Must not compile (E0599): a Pin<Input> has no set_high() (checkpoint 1).
#![no_std]
#![no_main]

use course_pin::Pin;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut button = Pin::new(p.GPIO1).into_input();
    button.set_high(); // drive the button's pin high?
    loop {}
}
