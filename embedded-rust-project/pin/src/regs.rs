//! regs.rs: the GPIO registers the course pin uses (given; nothing to
//! change here). The addresses are the ones Part 30's labs use in C
//! (c3.h): GPIO at 0x6000_4000 and IO MUX at 0x6000_9000.
//!
//! On the chip (target_arch "riscv32") each function is a volatile store
//! or load. On this computer there are no such registers: each function
//! writes down its own name and pin number instead (see `fake`), and the
//! checks in tests/ read that list.

#[cfg(target_arch = "riscv32")]
mod chip {
    use core::ptr::{read_volatile, write_volatile};

    const GPIO_OUT_W1TS: *mut u32 = 0x6000_4008 as *mut u32;
    const GPIO_OUT_W1TC: *mut u32 = 0x6000_400C as *mut u32;
    const GPIO_ENABLE_W1TS: *mut u32 = 0x6000_4024 as *mut u32;
    const GPIO_ENABLE_W1TC: *mut u32 = 0x6000_4028 as *mut u32;
    const GPIO_IN: *const u32 = 0x6000_403C as *const u32;
    const fn func_out_sel_cfg(n: u8) -> *mut u32 {
        (0x6000_4554 + 4 * n as usize) as *mut u32
    }
    const fn io_mux(n: u8) -> *mut u32 {
        (0x6000_9004 + 4 * n as usize) as *mut u32
    }

    /// Pin n as a plain output: IO MUX function 1 (GPIO) with MCU_SEL = 1,
    /// drive strength FUN_DRV = 2 and the input buffer FUN_IE on (so GPIO_IN
    /// still sees the pad); the GPIO matrix's simple output (0x80); then
    /// the output enable.
    pub fn make_output(n: u8) {
        unsafe {
            write_volatile(io_mux(n), (1 << 12) | (2 << 10) | (1 << 9));
            write_volatile(func_out_sel_cfg(n), 0x80);
            write_volatile(GPIO_ENABLE_W1TS, 1 << n);
        }
    }

    /// Pin n as an input with the pull-up on: the output enable off, then
    /// IO MUX MCU_SEL = 1 (GPIO), FUN_IE = 1 (input buffer), FUN_PU = 1.
    pub fn make_input(n: u8) {
        unsafe {
            write_volatile(GPIO_ENABLE_W1TC, 1 << n);
            write_volatile(io_mux(n), (1 << 12) | (1 << 9) | (1 << 8));
        }
    }

    /// Drive pin n high (GPIO_OUT_W1TS: write 1 to set).
    pub fn set(n: u8) {
        unsafe { write_volatile(GPIO_OUT_W1TS, 1 << n) }
    }

    /// Drive pin n low (GPIO_OUT_W1TC: write 1 to clear).
    pub fn clear(n: u8) {
        unsafe { write_volatile(GPIO_OUT_W1TC, 1 << n) }
    }

    /// The level of pin n now (GPIO_IN): true is high.
    pub fn level(n: u8) -> bool {
        unsafe { read_volatile(GPIO_IN) & (1 << n) != 0 }
    }
}

#[cfg(target_arch = "riscv32")]
pub use chip::*;

/// On this computer: every call is written down, and the pins' levels are
/// whatever a check sets.
#[cfg(not(target_arch = "riscv32"))]
pub mod fake {
    use std::sync::Mutex;

    static CALLS: Mutex<Vec<String>> = Mutex::new(Vec::new());
    static LEVELS: Mutex<u32> = Mutex::new(0);

    fn note(s: String) {
        CALLS.lock().unwrap().push(s);
    }

    pub fn make_output(n: u8) {
        note(format!("make_output({n})"));
    }
    pub fn make_input(n: u8) {
        note(format!("make_input({n})"));
    }
    pub fn set(n: u8) {
        note(format!("set({n})"));
    }
    pub fn clear(n: u8) {
        note(format!("clear({n})"));
    }
    pub fn level(n: u8) -> bool {
        note(format!("level({n})"));
        *LEVELS.lock().unwrap() & (1 << n) != 0
    }

    /// The calls so far, and forget them.
    pub fn take_calls() -> Vec<String> {
        core::mem::take(&mut *CALLS.lock().unwrap())
    }

    /// What level(n) will read from now on.
    pub fn set_level(n: u8, high: bool) {
        let mut l = LEVELS.lock().unwrap();
        if high { *l |= 1 << n } else { *l &= !(1 << n) }
    }
}

#[cfg(not(target_arch = "riscv32"))]
pub use fake::{clear, level, make_input, make_output, set};
