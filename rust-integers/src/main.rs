// The rust-integers lab: four small functions that each add or convert
// numbers. Each one is written here the way a C programmer might first write
// it. Run it two ways and compare:
//
//     cargo run              (a debug build: overflow is checked)
//     cargo run --release    (a release build: overflow is not checked)
//
// Then fix each function so that it says what it means, and run make test.
// The checks are at the bottom of this file; you do not need to change them.

// Checkpoint 1: a one-byte checksum. Add the four bytes and keep only the
// low 8 bits of the sum, so the result goes round past 255 on purpose.
fn checksum(a: u8, b: u8, c: u8, d: u8) -> u8 {
    a + b + c + d
}

// Checkpoint 2: a health bar from 0 to 255. A potion adds to it, but the bar
// stops at 255: it never goes round to a small number.
fn add_health(health: u8, potion: u8) -> u8 {
    health + potion
}

// Checkpoint 3: add two 64-bit numbers on a machine with 32-bit registers.
// Each number comes as two halves, (hi, lo). Add the low halves, carry 1 into
// the high halves when the low add goes past u32::MAX, and return (hi, lo).
// Like a 64-bit add on RV32, the whole sum goes round past the top of 64 bits.
fn add_halves(a_hi: u32, a_lo: u32, b_hi: u32, b_lo: u32) -> (u32, u32) {
    (a_hi + b_hi, a_lo + b_lo)
}

// Checkpoint 4: what lb does. Read the byte as a signed number, -128 to 127,
// and widen it to an i32 that keeps the same value (0xF0 is -16).
fn sign_extend(b: u8) -> i32 {
    b as i32
}

fn main() {
    println!("checksum(200, 100, 7, 1) = {}", checksum(200, 100, 7, 1));
    println!("add_health(250, 10) = {}", add_health(250, 10));
    let (hi, lo) = add_halves(0, 0xFFFF_FFFF, 0, 1);
    println!("add_halves(0, 0xFFFF_FFFF, 0, 1) = ({hi:#x}, {lo:#x})");
    println!("sign_extend(0xF0) = {}", sign_extend(0xF0));
}

// ---------------------------------------------------------------- checks
// make test runs these. Each #[test] function is one check, and assert_eq!
// stops the check when its two values differ. You meet them properly in the
// Snake project at the end of Part 24.

#[test]
fn cp1_checksum_small() {
    assert_eq!(checksum(1, 2, 3, 4), 10);
}

#[test]
fn cp1_checksum_goes_round() {
    assert_eq!(checksum(200, 100, 7, 1), 52);
    assert_eq!(checksum(255, 255, 255, 255), 252);
}

#[test]
fn cp2_health_small() {
    assert_eq!(add_health(100, 20), 120);
}

#[test]
fn cp2_health_stops_at_255() {
    assert_eq!(add_health(250, 10), 255);
    assert_eq!(add_health(255, 255), 255);
}

#[test]
fn cp3_halves_no_carry() {
    assert_eq!(add_halves(1, 2, 3, 4), (4, 6));
}

#[test]
fn cp3_halves_carry() {
    assert_eq!(add_halves(0, 0xFFFF_FFFF, 0, 1), (1, 0));
    assert_eq!(add_halves(2, 0x8000_0000, 3, 0x8000_0001), (6, 1));
}

#[test]
fn cp3_halves_top_goes_round() {
    assert_eq!(add_halves(0xFFFF_FFFF, 0xFFFF_FFFF, 0, 1), (0, 0));
}

#[test]
fn cp4_sign_extend_positive() {
    assert_eq!(sign_extend(0x7F), 127);
    assert_eq!(sign_extend(5), 5);
}

#[test]
fn cp4_sign_extend_negative() {
    assert_eq!(sign_extend(0xF0), -16);
    assert_eq!(sign_extend(0x80), -128);
    assert_eq!(sign_extend(0xFF), -1);
}
