//! blink: the course's board from Rust (button GPIO1 to GND, red LED GPIO3,
//! green LED GPIO8, MPU-6050 at 0x68 on SDA GPIO4 and SCL GPIO5).
//! - checkpoint 1 (esp-hal): the red LED is lit while the button is down
//! - checkpoint 2 (the PAC): the green LED blinks, 500 ms on, 500 ms off
//! - checkpoint 3 (embedded-hal): show() drives the red LED, and
//!   who_am_i() asks 0x68 and 0x69 for their WHO_AM_I register
//! Every 500 ms it prints the PAC's reads of GPIO_OUT and GPIO_IN.
#![no_std]
#![no_main]

use drivers::{show, who_am_i};
use embedded_rust::{button, green_set, green_setup, red_led};
use esp_backtrace as _;
use esp_hal::{
    i2c::master::{Config as I2cConfig, I2c},
    main,
    time::{Duration, Instant},
};
use esp_println::println;

esp_bootloader_esp_idf::esp_app_desc!();

#[main]
fn main() -> ! {
    let p = esp_hal::init(esp_hal::Config::default());
    let mut red = red_led(p.GPIO3);
    let button = button(p.GPIO1);

    // The PAC: esp-hal owns no driver for GPIO8 here, but nothing checks that.
    let gpio = unsafe { esp32c3::GPIO::steal() };
    let io_mux = unsafe { esp32c3::IO_MUX::steal() };
    green_setup(&gpio, &io_mux);

    let mut i2c = I2c::new(p.I2C0, I2cConfig::default())
        .unwrap()
        .with_sda(p.GPIO4)
        .with_scl(p.GPIO5);

    println!("blink: red LED GPIO3 (HAL) follows the button GPIO1; green LED GPIO8 (PAC) blinks");
    for addr in [0x68, 0x69] {
        match who_am_i(&mut i2c, addr) {
            Ok(id) => println!("who_am_i(0x{:02x}): Ok(0x{:02x})", addr, id),
            Err(e) => println!("who_am_i(0x{:02x}): Err({:?})", addr, e),
        }
    }

    let mut n: u32 = 0;
    loop {
        green_set(&gpio, n % 2 == 0);
        let start = Instant::now();
        while start.elapsed() < Duration::from_millis(500) {
            show(&mut red, button.is_low()).unwrap();
        }
        println!(
            "tick {} button={} GPIO_OUT=0x{:08x} GPIO_IN bit1={}",
            n,
            if button.is_low() { "down" } else { "up" },
            gpio.out().read().bits(),
            (gpio.in_().read().bits() >> 1) & 1
        );
        n += 1;
    }
}
