// The borrowing lab. Six functions, each a todo!() to replace.
// make test runs the checks in tests/checkpoints.rs (do not edit that file).
//
// Checkpoints 1, 5 and 6 are ports of C bugs from Part 14. The comment above
// each one shows the C-shaped Rust that the compiler refuses: try it first if
// you like, read the error, then write the version that compiles.
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.

// Checkpoint 1: memory-layout's dangle.c returned the address of a local.
//
//     fn make_greeting(name: &String) -> &String {
//         let mut s = String::from("hello, ");
//         s.push_str(name);
//         &s
//     }
//
// Return the String itself instead, so its ownership moves to the caller.
// make_greeting(&String::from("Harvy")) is "hello, Harvy".
pub fn make_greeting(name: &String) -> String {
    let _ = name;
    todo!("checkpoint 1")
}

// Checkpoint 2: add one "!" to the end of the caller's String.
pub fn shout(text: &mut String) {
    let _ = text;
    todo!("checkpoint 2")
}

// Checkpoint 3: the first word of s, as a slice of s (no new String).
// Words are separated by spaces; b' ' is the byte value of a space.
// "hello world" gives "hello"; a text with no space gives the whole text.
pub fn first_word(s: &str) -> &str {
    let _ = s;
    todo!("checkpoint 3")
}

// Checkpoint 4: the sum of the numbers in a slice (0 for an empty slice).
pub fn sum(values: &[i32]) -> i32 {
    let _ = values;
    todo!("checkpoint 4")
}

// Checkpoint 5: vector-project's stale.c kept a pointer into the block, grew
// it, then read through the old pointer.
//
//     let first = &s.as_bytes()[0];
//     s.push_str(more);
//     *first
//
// Return the first byte of s (s is never empty), and leave s with more added
// at its end. first_then_grow on "hi" with "!!" returns b'h' (104), and s is
// then "hi!!".
pub fn first_then_grow(s: &mut String, more: &str) -> u8 {
    let _ = (&s, more);
    todo!("checkpoint 5")
}

// Checkpoint 6 (challenge): swap the first and the last number of the slice.
// A slice with fewer than 2 numbers stays as it is. The C way holds two
// pointers into the array at once:
//
//     let first = &mut values[0];
//     let last = &mut values[values.len() - 1];
//
// [1, 2, 3] becomes [3, 2, 1].
pub fn swap_ends(values: &mut [i32]) {
    let _ = values;
    todo!("checkpoint 6")
}
