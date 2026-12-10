// race_static.rs: race.c's static counter, as a Rust static (threads: Part 25).
use std::thread;

static mut COUNTER: u64 = 0;
const N: u64 = 10_000_000;

fn worker() {
    for _ in 0..N {
        COUNTER = COUNTER + 1;
    }
}

fn main() {
    let a = thread::spawn(worker);
    let b = thread::spawn(worker);
    a.join().unwrap();
    b.join().unwrap();
    println!("counter = {} (expected {})", unsafe { COUNTER }, 2 * N);
}
