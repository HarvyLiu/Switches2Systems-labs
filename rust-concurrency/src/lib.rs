// The rust-concurrency lab. Two checkpoints, in two functions.
// make test runs the checks in tests/checkpoints.rs (do not edit that file).

use std::thread;

// Checkpoint 1: `threads` threads each add 1 to one shared counter, n times
// each; return the total, which must be threads * n on every run.
//
// This is race.c's counter, ported with a local counter and move closures.
// It compiles. Run make test to see what it returns, then make every thread
// add to the same counter: share it with Arc, guard it with a Mutex.
pub fn count_shared(threads: usize, n: u64) -> u64 {
    let mut counter: u64 = 0;
    let mut handles = Vec::new();
    for _ in 0..threads {
        handles.push(thread::spawn(move || {
            for _ in 0..n {
                counter = counter + 1;
            }
        }));
    }
    for h in handles {
        h.join().unwrap();
    }
    counter
}

// Some work that depends on the tile, in place of a real filter.
pub fn filter_tile(t: usize) -> u64 {
    let mut x = t as u64;
    for _ in 0..20_000 {
        x = x.wrapping_mul(6364136223846793005).wrapping_add(1);
    }
    x
}

// Checkpoint 2: the work queue of the concurrency project, on a channel.
// Start `workers` threads. Send the tile numbers 0 to tiles - 1 on a
// channel that holds at most qcap of them, then close it. Each worker takes
// a tile, calls filter_tile on it, notes the tile in its own list, and comes
// back for the next, until the channel is closed and empty.
//
// Return one list per worker, in the order the workers were started, each
// holding the tiles that worker did, in the order it took them.
//
//   the C queue                      here
//   queue_init(&q, qcap)             mpsc::sync_channel(qcap)
//   queue_put(&q, t)                 send(t) on the Sender
//   queue_close(&q)                  drop the Sender
//   queue_take returns -1            recv() returns Err
//   a worker's done list             a Vec the worker's closure returns,
//                                    read by main with join()
//
// A Receiver cannot be cloned. Share the one you have the way checkpoint 1
// shares its counter.
pub fn run_queue(tiles: usize, workers: usize, qcap: usize) -> Vec<Vec<usize>> {
    let _ = (tiles, workers, qcap);
    todo!("checkpoint 2")
}
