// Checks for the ownership lab (make test runs them).
//
// Each check makes its Strings, notes where their heap blocks are with
// as_ptr(), hands them to your function in src/lib.rs, and looks at what
// comes back: the text, and whether each block is the one it gave you.
// with_capacity(16) makes a block with room for 16 bytes, so adding one
// "!" never needs a bigger block.

#[test]
fn cp1_exclaim_adds_a_bang() {
    let out = ownership::exclaim(String::from("hello"));
    assert_eq!(out, "hello!");
}

#[test]
fn cp1_exclaim_gives_back_the_same_block() {
    let mut s = String::with_capacity(16);
    s.push_str("hi");
    let block = s.as_ptr();
    let out = ownership::exclaim(s);
    assert_eq!(out, "hi!");
    assert!(out.as_ptr() == block, "exclaim gave back a different heap block");
}

#[test]
fn cp2_both_have_the_text() {
    let (original, copy) = ownership::keep_and_clone(String::from("snake"));
    assert_eq!(original, "snake");
    assert_eq!(copy, "snake");
}

#[test]
fn cp2_original_first_then_a_new_block() {
    let s = String::from("board");
    let block = s.as_ptr();
    let (original, copy) = ownership::keep_and_clone(s);
    assert!(original.as_ptr() == block, "the first String is not the original block");
    assert!(copy.as_ptr() != block, "the clone shares the original's block");
}

#[test]
fn cp3_swap_gives_b_then_a() {
    let (first, second) = ownership::swap(String::from("left"), String::from("right"));
    assert_eq!(first, "right");
    assert_eq!(second, "left");
}

#[test]
fn cp3_swap_moves_the_blocks() {
    let a = String::from("left");
    let b = String::from("right");
    let (block_a, block_b) = (a.as_ptr(), b.as_ptr());
    let (first, second) = ownership::swap(a, b);
    assert!(first.as_ptr() == block_b, "the first String is not b's block");
    assert!(second.as_ptr() == block_a, "the second String is not a's block");
}

#[test]
fn cp4_pick_takes_first_when_true() {
    let a = String::from("yes");
    let block = a.as_ptr();
    let out = ownership::pick(a, String::from("no"), true);
    assert_eq!(out, "yes");
    assert!(out.as_ptr() == block, "pick gave back a different heap block");
}

#[test]
fn cp4_pick_takes_second_when_false() {
    let b = String::from("no");
    let block = b.as_ptr();
    let out = ownership::pick(String::from("yes"), b, false);
    assert_eq!(out, "no");
    assert!(out.as_ptr() == block, "pick gave back a different heap block");
}
