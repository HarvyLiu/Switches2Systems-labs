// rand.rs (provided): the same numbers as glibc's srand and rand on Ubuntu
// 24.04, so a seed puts the food where the C version put it. This is glibc's
// default generator: 31 numbers made from the seed, then each new number is
// the sum of the ones 31 and 3 places back, with the first 310 thrown away.
// The course checked it against glibc's rand for a few seeds, not every one.

pub struct Rand {
    r: [u32; 34], // the last 34 numbers: number n is kept in r[n % 34]
    n: usize,     // how many numbers have been made so far
}

impl Rand {
    pub fn new(seed: u32) -> Rand {
        let mut r = [0u32; 34];
        r[0] = if seed == 0 { 1 } else { seed };
        for i in 1..31 {
            // r[i] = (16807 * r[i - 1]) % 2147483647, without overflowing 32 bits
            let prev = r[i - 1] as i32;
            let hi = prev / 127773;
            let lo = prev % 127773;
            let mut word = 16807 * lo - 2836 * hi;
            if word < 0 {
                word += 2147483647;
            }
            r[i] = word as u32;
        }
        for i in 31..34 {
            r[i] = r[i - 31];
        }
        let mut g = Rand { r, n: 34 };
        for _ in 0..310 {
            g.next_raw();
        }
        g
    }

    fn next_raw(&mut self) -> u32 {
        // The sum may pass 2^32 - 1: wrapping_add wraps, as C's unsigned sum does.
        let v = self.r[(self.n - 31) % 34].wrapping_add(self.r[(self.n - 3) % 34]);
        self.r[self.n % 34] = v;
        self.n += 1;
        v
    }

    /// The next number, from 0 to 2147483647, like C's rand().
    pub fn next(&mut self) -> u32 {
        self.next_raw() >> 1
    }
}
