// The ownership lab: four functions that take Strings and give Strings back.
// Each one is a move in, then a move out. Replace each todo!() with your
// code, then run make test. The checks are in tests/checkpoints.rs.
//
// A check can see where a String's heap block is (its as_ptr() address),
// so it can tell a String you moved from a copy you made with clone().
//
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). It does not move anything:
// the `_` pattern binds no name. Delete it when you write the body.

// Checkpoint 1: take ownership of text, add "!" to its end, and give it back.
// Keep the same String: the check wants the same heap block back.
pub fn exclaim(text: String) -> String {
    let _ = text;
    todo!("add \"!\" and give the String back")
}

// Checkpoint 2: give back two Strings with the same text: first the
// original (the block you were given), then a clone (a block of its own).
pub fn keep_and_clone(text: String) -> (String, String) {
    let _ = text;
    todo!("give back the original and a clone")
}

// Checkpoint 3: give the two Strings back the other way round: b first,
// then a. No new blocks: each String keeps its own.
pub fn swap(a: String, b: String) -> (String, String) {
    let _ = a;
    let _ = b;
    todo!("give back b, then a")
}

// Checkpoint 4: give back first if take_first is true, else second.
// The one you do not give back is dropped when the function ends.
pub fn pick(first: String, second: String, take_first: bool) -> String {
    let _ = first;
    let _ = second;
    let _ = take_first;
    todo!("give back one of the two")
}
