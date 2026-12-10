//! What blink and three-ways share: the course's pins, through esp-hal's
//! drivers (checkpoint 1) and through the esp32c3 PAC (checkpoint 2).
#![no_std]

use esp32c3::{GPIO, IO_MUX};
use esp_hal::gpio::{Input, Output};
use esp_hal::peripherals::{GPIO1, GPIO3};

/// Checkpoint 1: the red LED on GPIO3, an esp-hal Output that starts low.
pub fn red_led(pin: GPIO3<'static>) -> Output<'static> {
    // TODO (checkpoint 1)
    let _ = pin; // unused until you write this function
    todo!("checkpoint 1: red_led()")
}

/// Checkpoint 1: the button on GPIO1 (pressing it connects the pin to GND),
/// an esp-hal Input with the pull-up on.
pub fn button(pin: GPIO1<'static>) -> Input<'static> {
    // TODO (checkpoint 1)
    let _ = pin; // unused until you write this function
    todo!("checkpoint 1: button()")
}

/// Checkpoint 2: GPIO8 (the green LED) as a plain output, with three PAC
/// writes: IO_MUX_GPIO8, GPIO_FUNC8_OUT_SEL_CFG and GPIO_ENABLE_W1TS.
pub fn green_setup(gpio: &GPIO, io_mux: &IO_MUX) {
    // TODO (checkpoint 2)
    let _ = (gpio, io_mux); // unused until you write this function
    todo!("checkpoint 2: green_setup()")
}

/// Checkpoint 2: the green LED on (GPIO_OUT_W1TS) or off (GPIO_OUT_W1TC).
pub fn green_set(gpio: &GPIO, on: bool) {
    // TODO (checkpoint 2)
    let _ = (gpio, on); // unused until you write this function
    todo!("checkpoint 2: green_set()")
}
