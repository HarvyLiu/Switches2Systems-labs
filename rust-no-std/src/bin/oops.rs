//! oops: an index one past the end of an array, so the bounds check fails
//! and calls the panic handler.
#![no_std]
#![no_main]

use core::ptr::read_volatile;
use rust_no_std::put_str;

/// The keyboard's status register (Part 16): 0 when no key is waiting.
const KEY_STATUS: *const u32 = 0xFFFF_0004 as *const u32;

#[unsafe(no_mangle)]
pub extern "C" fn main() -> i32 {
    let table = [10, 20, 30, 40];
    // The compiler cannot know what the device will say, so the bounds
    // check stays in. With no key waiting, i is 4: one past the end.
    let i = unsafe { read_volatile(KEY_STATUS) } as usize + 4;
    put_str("about to read table[4]\n");
    table[i]
}
