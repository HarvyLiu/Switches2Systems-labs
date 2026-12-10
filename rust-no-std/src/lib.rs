//! What every program in this lab shares: the Part 17 start code, the
//! console and the panic handler. There is no operating system and no
//! standard library, only core.
#![no_std]

use core::panic::PanicInfo;

// Your Part 17 start code (start.s): set sp, zero .bss, call main, and
// store main's result to EXIT.
core::arch::global_asm!(include_str!("../start.s"));

/// The console's output register (Part 16): a byte stored here is printed.
const CONSOLE_OUT: *mut u8 = 0xFFFF_0000 as *mut u8;
/// The exit device (Part 17): a word stored here stops the machine, and
/// its low 8 bits are the exit status.
const EXIT: *mut u32 = 0xFFFF_000C as *mut u32;

/// Print text on the console, one byte at a time.
pub fn put_str(text: &str) {
    for b in text.bytes() {
        // TODO (checkpoint 1): store b to the console register so that
        // every byte reaches it.
        unsafe { *CONSOLE_OUT = b }
    }
}

/// The panic handler: a failed bounds check, an overflow check or a
/// panic! call ends up here.
#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    // TODO (checkpoint 2): the course's rule for a panic: print "panic"
    // and a newline, then store 101 to EXIT.
    loop {}
}
