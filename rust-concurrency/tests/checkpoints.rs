// The rust-concurrency lab's checks. make test runs them; do not edit this
// file. cargo runs the tests on several threads, so their lines come in the
// order they finish, not the order below.

use rust_concurrency::{count_shared, run_queue};

#[test]
fn cp1_two_threads_count_every_add() {
    for _ in 0..5 {
        assert_eq!(count_shared(2, 200_000), 400_000);
    }
}

#[test]
fn cp1_any_number_of_threads() {
    assert_eq!(count_shared(1, 7), 7);
    assert_eq!(count_shared(3, 0), 0);
    for _ in 0..3 {
        assert_eq!(count_shared(4, 50_000), 200_000);
        assert_eq!(count_shared(8, 1_000), 8_000);
    }
}

// Checks one result of run_queue: one list per worker, every tile done by
// exactly one worker, and each worker's tiles in the order the channel gave
// them out (increasing).
fn check_lists(lists: &Vec<Vec<usize>>, tiles: usize, workers: usize) {
    assert_eq!(lists.len(), workers, "one list per worker");
    let mut count = vec![0; tiles];
    for list in lists {
        for i in 0..list.len() {
            let t = list[i];
            assert!(t < tiles, "tile {} does not exist", t);
            count[t] += 1;
            if i > 0 {
                assert!(list[i - 1] < t, "a worker took tile {} after tile {}", t, list[i - 1]);
            }
        }
    }
    for t in 0..tiles {
        assert_eq!(count[t], 1, "tile {} was done {} times", t, count[t]);
    }
}

#[test]
fn cp2_every_tile_done_once() {
    for _ in 0..5 {
        check_lists(&run_queue(60, 4, 8), 60, 4);
    }
    check_lists(&run_queue(100, 3, 1), 100, 3);
}

#[test]
fn cp2_one_worker_takes_them_in_order() {
    let lists = run_queue(10, 1, 2);
    assert_eq!(lists, vec![vec![0, 1, 2, 3, 4, 5, 6, 7, 8, 9]]);
}

#[test]
fn cp2_no_tiles_and_idle_workers() {
    check_lists(&run_queue(0, 4, 8), 0, 4);
    check_lists(&run_queue(2, 6, 8), 2, 6);
}
