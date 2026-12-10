//! Checkpoint 3: two small drivers written against embedded-hal 1.0's
//! traits. Nothing here names the ESP32-C3: any type that implements
//! OutputPin, or I2c, will do.
#![no_std]

use embedded_hal::digital::OutputPin;
use embedded_hal::i2c::I2c;

/// The MPU-6050's WHO_AM_I register.
pub const WHO_AM_I: u8 = 0x75;

/// Drives `pin` high when `on` is true and low when it is false.
pub fn show<P: OutputPin>(pin: &mut P, on: bool) -> Result<(), P::Error> {
    // TODO (checkpoint 3)
    let _ = (pin, on); // unused until you write this function
    todo!("checkpoint 3: show()")
}

/// Reads the WHO_AM_I register of the I2C target at `addr`: one write of
/// the register number, a repeated START, then one byte read.
pub fn who_am_i<I: I2c>(i2c: &mut I, addr: u8) -> Result<u8, I::Error> {
    // TODO (checkpoint 3)
    let _ = (i2c, addr); // unused until you write this function
    todo!("checkpoint 3: who_am_i()")
}
