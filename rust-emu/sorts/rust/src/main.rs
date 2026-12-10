// main.rs: the Part 8 sort in no_std Rust (checkpoint 4). Insertion sort
// of the same 16 numbers as the assembly sort (tests/sort in labs/emu),
// the bars drawn before the first pass and after every pass, in the same
// color, so it must leave the same screen: tests/sort.screen.bin.
// main returns 0, so start.s stores 0 to EXIT.
//
// You write insert, marked todo!(): main and draw_all are given. Until
// then, the first call to insert panics, and the panic handler at the end
// prints "panic" and stores 101 to EXIT. The `let _ = ...;` line only keeps
// the compiler from warning while the body is a todo!(). Delete it.
#![no_std]
#![no_main]

use core::panic::PanicInfo;
use core::ptr::write_volatile;

// The Part 17 startup code: set sp, zero .bss, call main, store its result to EXIT.
core::arch::global_asm!(include_str!("../../start.s"));

const CONSOLE_OUT: *mut u8 = 0xFFFF_0000 as *mut u8;
const EXIT: *mut u32 = 0xFFFF_000C as *mut u32;
/// The screen (Part 16): 32 x 32 pixels, one 0x00RRGGBB word each.
const SCREEN: *mut u32 = 0xFFFF_8000 as *mut u32;
const COLOR: u32 = 0x00ff_aa00;
const LIST: [i32; 16] = [23, 7, 30, 12, 3, 18, 27, 9, 15, 1, 21, 5, 29, 11, 25, 17];

/// One bar per item: row y is as long as item y.
#[inline(never)]
fn draw_all(a: &[i32], color: u32) {
    for (y, &len) in a.iter().enumerate().take(32) {
        for x in 0..32 {
            let c = if (x as i32) < len { color } else { 0 };
            // SAFETY: y < 32 and x < 32, so the pixel is on the screen.
            unsafe { write_volatile(SCREEN.add(y * 32 + x), c) }
        }
    }
}

/// Slide item i left into place: the Part 8 insert, with slice indexing.
#[inline(never)]
fn insert(a: &mut [i32], i: usize) {
    let _ = (a, i);
    todo!("checkpoint 4: slide a[i] left until the item before it is not bigger")
}

#[unsafe(no_mangle)]
pub extern "C" fn main() -> i32 {
    let mut list = LIST;
    draw_all(&list, COLOR);
    for i in 1..list.len() {
        insert(&mut list, i);
        draw_all(&list, COLOR);
    }
    0
}

/// A panic prints "panic" on the console, then stores 101 to EXIT.
#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    for &b in b"panic\n" {
        // SAFETY: CONSOLE_OUT is the course machine's console register.
        unsafe { write_volatile(CONSOLE_OUT, b) }
    }
    // SAFETY: EXIT is the course machine's exit register.
    unsafe { write_volatile(EXIT, 101) };
    loop {}
}
