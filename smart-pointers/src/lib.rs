// The smart-pointers lab: the Part 14 word list, rebuilt with Box.
// Five checkpoints, four of them a todo!() to replace. make test runs the
// checks in tests/checkpoints.rs (do not edit that file).
//
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.

// One node: a word, and the rest of the list after it. None plays the part
// of C's NULL: nothing follows.
pub struct Node {
    pub word: String,
    pub next: Option<Box<Node>>,
}

// The list itself only holds the first node, like C's head pointer.
pub struct List {
    pub head: Option<Box<Node>>,
}

impl List {
    // An empty list (given).
    pub fn new() -> List {
        List { head: None }
    }

    // Checkpoint 1: put a new node holding word in front of the others,
    // like Part 14's push. Pushing "pear", "fig", "plum" in that order
    // gives the list plum, fig, pear.
    pub fn push(&mut self, word: &str) {
        let _ = word;
        todo!("checkpoint 1")
    }

    // Checkpoint 2: the words from the head to the end, as slices of the
    // nodes' Strings (no new Strings). An empty list gives an empty Vec.
    pub fn words(&self) -> Vec<&str> {
        todo!("checkpoint 2")
    }

    // Checkpoint 3: take the first node off the list and give back its
    // word; the second node becomes the head. An empty list gives None.
    pub fn pop(&mut self) -> Option<String> {
        todo!("checkpoint 3")
    }

    // Checkpoint 5 (challenge): put a new node holding word after the last
    // one, like Part 14's append. Appending "pear" to plum, fig gives plum,
    // fig, pear; appending to an empty list gives a list of one word.
    pub fn append(&mut self, word: &str) {
        let _ = word;
        todo!("checkpoint 5")
    }
}

// Checkpoint 4: write `impl Drop for List` here, so that dropping a list of
// 1,000,000 nodes works. The check builds such a list and drops it.
