//! rand.rs: the tiny pseudo-random generator written for this course in
//! snake-project (lcg.c) and used unchanged by Part 30's game (rand.c), in
//! Rust. The state is one number; the seed is where it starts.

pub struct Rand {
    state: u32,
}

impl Rand {
    /// course_srand(seed)
    pub fn new(seed: u32) -> Self {
        Rand { state: seed }
    }

    /// course_rand(): multiply, add, let the 32-bit result wrap around
    /// (wrapping_mul and wrapping_add say so; a plain * would panic on
    /// overflow in a debug build). Keep the top 16 bits.
    pub fn next(&mut self) -> u32 {
        self.state = self.state.wrapping_mul(1664525).wrapping_add(1013904223);
        self.state >> 16
    }
}
