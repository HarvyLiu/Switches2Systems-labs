//! Must not compile (E0382): GPIO3 given to the course pin and then to
//! esp-hal's Output as well.
#![no_std]
#![no_main]

use course_pin::Pin;
use esp_backtrace as _;
use esp_hal::gpio::{Level, Output, OutputConfig};
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut red = Pin::new(p.GPIO3).into_output();
    let mut again = Output::new(p.GPIO3, Level::Low, OutputConfig::default()); // GPIO3 again?
    red.set_high();
    again.set_low();
    loop {}
}
