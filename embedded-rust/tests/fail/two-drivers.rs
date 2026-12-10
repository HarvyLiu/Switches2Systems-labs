//! Must not compile (E0382): one pin, two drivers.
#![no_std]
#![no_main]

use embedded_rust::red_led;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut red = red_led(p.GPIO3);
    let mut again = red_led(p.GPIO3); // a second driver for GPIO3?
    red.set_high();
    again.set_low();
    loop {}
}
