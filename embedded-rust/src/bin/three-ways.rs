//! three-ways: checkpoint 4. The LEDs turned on three ways: with esp-hal
//! (hal_on), with the PAC (pac_on) and with a raw volatile store (raw_on).
//! make dump disassembles the three functions; make test compares them.
#![no_std]
#![no_main]

use core::ptr::read_volatile;
use embedded_rust::{green_set, green_setup, red_led};
use esp_backtrace as _;
use esp_hal::{gpio::Output, main};
use esp_println::println;

esp_bootloader_esp_idf::esp_app_desc!();

/// Way 1 (esp-hal): the red LED (GPIO3) on, with the Output driver.
#[inline(never)]
fn hal_on(led: &mut Output<'_>) {
    // TODO (checkpoint 4)
    let _ = led; // unused until you write this function
    todo!("checkpoint 4: hal_on()")
}

/// Way 2 (the PAC): the green LED (GPIO8) on, with GPIO_OUT_W1TS.
#[inline(never)]
fn pac_on(gpio: &esp32c3::GPIO) {
    // TODO (checkpoint 4)
    let _ = gpio; // unused until you write this function
    todo!("checkpoint 4: pac_on()")
}

/// Way 3 (raw): both LEDs (GPIO3 and GPIO8) on with one write_volatile to
/// GPIO_OUT_W1TS, which is at 0x6000_4008.
#[inline(never)]
fn raw_on() {
    // TODO (checkpoint 4)
    todo!("checkpoint 4: raw_on()")
}

/// GPIO_OUT (0x6000_4004): one bit per pin, 1 = driven high.
fn gpio_out() -> u32 {
    unsafe { read_volatile(0x6000_4004 as *const u32) }
}

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut red = red_led(p.GPIO3);
    let gpio = unsafe { esp32c3::GPIO::steal() };
    let io_mux = unsafe { esp32c3::IO_MUX::steal() };
    green_setup(&gpio, &io_mux);

    println!("three-ways: GPIO_OUT=0x{:08x} at the start", gpio_out());
    hal_on(&mut red);
    println!("hal_on():  GPIO_OUT=0x{:08x}", gpio_out());
    pac_on(&gpio);
    println!("pac_on():  GPIO_OUT=0x{:08x}", gpio_out());
    red.set_low();
    green_set(&gpio, false);
    println!("both off:  GPIO_OUT=0x{:08x}", gpio_out());
    raw_on();
    println!("raw_on():  GPIO_OUT=0x{:08x}", gpio_out());
    loop {}
}
