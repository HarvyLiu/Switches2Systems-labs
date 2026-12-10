// The rust-collections lab's checks. make test runs them; do not edit this
// file. Each test is one checkpoint. cargo runs them on several threads, so
// their lines come in the order they finish, not the order below.

use rust_collections::{encode_utf8, evens, first_chars, utf8_len, words};

#[test]
fn cp1_evens_builds_a_new_vec() {
    assert_eq!(evens(&[1, 2, 3, 4, 6]), vec![2, 4, 6]);
    assert_eq!(evens(&[-4, -3, 0, 7]), vec![-4, 0]);
    assert_eq!(evens(&[1, 3, 5]), Vec::<i32>::new());
    assert_eq!(evens(&[]), Vec::<i32>::new());
    let a = [10, 11, 12, 13, 14];
    assert_eq!(evens(&a[1..4]), vec![12]);
}

#[test]
fn cp2_words_are_slices_of_the_text() {
    let text = String::from("to be  or");
    let w = words(&text);
    assert_eq!(w, vec!["to", "be", "or"]);
    // slices of text, not copies: each one points into text's bytes
    assert_eq!(w[0].as_ptr(), text.as_ptr());
    assert_eq!(w[2].as_ptr(), text[7..].as_ptr());
    assert_eq!(words(" café 🦀 "), vec!["café", "🦀"]);
    assert_eq!(words("single"), vec!["single"]);
    assert_eq!(words(""), Vec::<&str>::new());
    assert_eq!(words("   "), Vec::<&str>::new());
}

#[test]
fn cp3_utf8_len_follows_the_table() {
    assert_eq!(utf8_len(0x41), 1);
    assert_eq!(utf8_len(0xE9), 2);
    assert_eq!(utf8_len(0x20AC), 3);
    assert_eq!(utf8_len(0x1F980), 4);
    // every code point a char can hold, against the standard library
    for cp in 0..=0x10FFFF {
        if let Some(c) = char::from_u32(cp) {
            assert_eq!(utf8_len(cp), c.len_utf8(), "code point U+{:04X}", cp);
        }
    }
}

#[test]
fn cp4_first_chars_never_cuts_a_character() {
    let s = "café 🦀";
    assert_eq!(first_chars(s, 3), "caf");
    assert_eq!(first_chars(s, 4), "café");
    assert_eq!(first_chars(s, 6), "café 🦀");
    assert_eq!(first_chars(s, 100), "café 🦀");
    assert_eq!(first_chars(s, 0), "");
    assert_eq!(first_chars("🦀🦀", 1), "🦀");
    assert_eq!(first_chars("e\u{301}x", 1), "e"); // a combining accent is its own char
    assert_eq!(first_chars("", 2), "");
    // a slice of s, not a copy
    assert_eq!(first_chars(s, 2).as_ptr(), s.as_ptr());
}

#[test]
fn cp5_encode_utf8_matches_the_standard_library() {
    assert_eq!(encode_utf8(0x41), vec![0x41]);
    assert_eq!(encode_utf8(0xE9), vec![0xC3, 0xA9]);
    assert_eq!(encode_utf8(0x20AC), vec![0xE2, 0x82, 0xAC]);
    assert_eq!(encode_utf8(0x1F980), vec![0xF0, 0x9F, 0xA6, 0x80]);
    // every code point a char can hold, against the standard library
    for cp in 0..=0x10FFFF {
        if let Some(c) = char::from_u32(cp) {
            assert_eq!(encode_utf8(cp), c.to_string().into_bytes(), "code point U+{:04X}", cp);
        }
    }
}
