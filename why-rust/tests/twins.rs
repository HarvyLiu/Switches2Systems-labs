// The lab's checkpoints: fix each program in twins/src/bin/ so that it
// compiles, runs to the end (exit status 0) and prints what its C twin was
// meant to print. leak.rs already builds; uaf_box.rs and the two race
// programs use Part 25's ideas (Box, threads) and are not checked here.

use why_rust::check;

// uaf: use the name only while it is alive (drop it after its last use).
// That print now runs before the free, so its label must say so: before free.
#[test]
fn uaf_reads_the_name_while_it_is_alive() {
    check("uaf", "name is Harvy\nbefore free: Harvy\n");
}

// twice: drop the name once, and delete the line that says it was freed twice.
// (A clone would build too: it makes a second String just to free it.)
#[test]
fn twice_drops_the_name_once() {
    check("twice", "freed once\n");
}

#[test]
fn dangle_returns_the_number_itself() {
    check("dangle", "42\n");
}

#[test]
fn scope_reads_n_while_it_lives() {
    check("scope", "42\n");
}

#[test]
fn overflow_copies_only_what_fits() {
    check("overflow", "[65, 66, 67, 68, 69, 70, 71, 72]\n");
}

#[test]
fn overflow_const_writes_the_last_byte() {
    check("overflow_const", "[0, 0, 0, 0, 0, 0, 0, 74]\n");
}
