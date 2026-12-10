//! Must not compile (E0277): level() wants an InputPin, and a Pin<Output>
//! is not one (checkpoint 2).
#![no_std]
#![no_main]

use course_pin::Pin;
use embedded_hal::digital::InputPin;
use esp_backtrace as _;
use esp_hal::main;

esp_bootloader_esp_idf::esp_app_desc!();

fn level<P: InputPin>(pin: &mut P) -> bool {
    pin.is_high().unwrap_or(false)
}

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut red = Pin::new(p.GPIO3).into_output();
    let _ = level(&mut red); // read the red LED through InputPin?
    loop {}
}
