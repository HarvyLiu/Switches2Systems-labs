// race.rs: the Rust twin of labs/races/race.c (threads: Part 25).
use std::thread;

fn main() {
    let n: u64 = 10_000_000;
    let mut counter: u64 = 0;
    thread::scope(|s| {
        s.spawn(|| {
            for _ in 0..n {
                counter = counter + 1;
            }
        });
        s.spawn(|| {
            for _ in 0..n {
                counter = counter + 1;
            }
        });
    });
    println!("counter = {} (expected {})", counter, 2 * n);
}
