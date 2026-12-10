//! Must not compile (E0277): show() wants an OutputPin, and a Pin<Input>
//! is not one (checkpoint 2).
#![no_std]
#![no_main]

use course_pin::Pin;
use esp_backtrace as _;
use esp_hal::main;
use reaction_logic::show;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut button = Pin::new(p.GPIO1).into_input();
    let _ = show(&mut button, true); // light the button?
    loop {}
}
