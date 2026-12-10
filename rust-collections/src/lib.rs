// The rust-collections lab. Five functions, each a todo!() to replace.
// make test runs the checks in tests/checkpoints.rs (do not edit that file).
//
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.

// Checkpoint 1: a new Vec holding the even numbers of values, in order.
// [1, 2, 3, 4, 6] gives [2, 4, 6]; an empty slice gives an empty Vec.
pub fn evens(values: &[i32]) -> Vec<i32> {
    let _ = values;
    todo!("checkpoint 1")
}

// Checkpoint 2: the words of text, as slices of text (no new Strings).
// Words are separated by one or more spaces; b' ' is the byte value of a
// space. "to be  or" gives ["to", "be", "or"]; "" and "   " give [].
pub fn words(text: &str) -> Vec<&str> {
    let _ = text;
    todo!("checkpoint 2")
}

// Checkpoint 3: how many bytes UTF-8 uses for one code point, from the
// table in RFC 3629 section 3. Do not call len_utf8(): compare the number
// with the table's ranges. 0x41 ('A') gives 1, 0xE9 ('é') gives 2,
// 0x20AC ('€') gives 3, 0x1F980 (the crab) gives 4.
pub fn utf8_len(code_point: u32) -> usize {
    let _ = code_point;
    todo!("checkpoint 3")
}

// Checkpoint 4: the first n characters of s, as a slice of s. If s has
// fewer than n characters, all of s. It must never panic.
//
// The C way cuts at byte n:
//
//     &s[0..n]
//
// That compiles, but first_chars("café 🦀", 4) panics: byte 4 is inside
// the é. Find the byte where character n starts instead.
// first_chars("café 🦀", 4) is "café"; first_chars("🦀🦀", 1) is "🦀".
pub fn first_chars(s: &str, n: usize) -> &str {
    let _ = (s, n);
    todo!("checkpoint 4")
}

// Checkpoint 5 (challenge): the UTF-8 bytes of one code point, built with
// shifts (>>), masks (&) and ors (|) from the RFC 3629 table:
//
//     0000 0000-0000 007F   0xxxxxxx
//     0000 0080-0000 07FF   110xxxxx 10xxxxxx
//     0000 0800-0000 FFFF   1110xxxx 10xxxxxx 10xxxxxx
//     0001 0000-0010 FFFF   11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
//
// The x bits are the code point's bits, highest first. 0xE9 gives
// [0xC3, 0xA9]; 0x1F980 gives [0xF0, 0x9F, 0xA6, 0x80]. The checks pass
// only code points that a char can hold.
pub fn encode_utf8(code_point: u32) -> Vec<u8> {
    let _ = code_point;
    todo!("checkpoint 5")
}
