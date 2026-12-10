//! hello: two lines on the console, then main's result is the exit status.
#![no_std]
#![no_main]

use rust_no_std::put_str;

#[unsafe(no_mangle)]
pub extern "C" fn main() -> i32 {
    put_str("Hello from no_std Rust\n");
    put_str("on your own machine\n");
    7
}
