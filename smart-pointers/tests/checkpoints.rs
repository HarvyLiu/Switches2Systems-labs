// The smart-pointers lab's checks. make test runs them; do not edit this
// file. Each test is one checkpoint. cargo runs them on several threads, so
// their lines come in the order they finish, not the order below.
//
// The tests build their lists node by node, so each checkpoint can pass on
// its own.

use smart_pointers::{List, Node};

// A node holding word, followed by next.
fn node(word: &str, next: Option<Box<Node>>) -> Option<Box<Node>> {
    Some(Box::new(Node { word: word.to_string(), next }))
}

// plum, fig, pear, built by hand.
fn plum_fig_pear() -> List {
    List { head: node("plum", node("fig", node("pear", None))) }
}

// The words of a list, read straight from its nodes.
fn read(list: &List) -> Vec<String> {
    let mut out = Vec::new();
    let mut cur = &list.head;
    while let Some(n) = cur {
        out.push(n.word.clone());
        cur = &n.next;
    }
    out
}

#[test]
fn cp1_push_puts_the_word_in_front() {
    let mut list = List::new();
    list.push("pear");
    assert_eq!(read(&list), ["pear"]);
    list.push("fig");
    list.push("plum");
    assert_eq!(read(&list), ["plum", "fig", "pear"]);
}

#[test]
fn cp2_words_walks_the_list() {
    let list = plum_fig_pear();
    let w = list.words();
    assert_eq!(w, ["plum", "fig", "pear"]);
    // slices of the nodes' Strings, not copies
    let first = list.head.as_ref().unwrap();
    assert_eq!(w[0].as_ptr(), first.word.as_ptr());
    assert_eq!(List::new().words(), Vec::<&str>::new());
}

#[test]
fn cp3_pop_takes_the_head_off() {
    let mut list = plum_fig_pear();
    assert_eq!(list.pop(), Some(String::from("plum")));
    assert_eq!(read(&list), ["fig", "pear"]);
    assert_eq!(list.pop(), Some(String::from("fig")));
    assert_eq!(list.pop(), Some(String::from("pear")));
    assert!(list.head.is_none(), "after the last pop the list is empty");
    assert_eq!(list.pop(), None);
}

// Checkpoint 4 needs a list of 1,000,000 nodes to be dropped. If the drop
// overflows the stack, the whole test program is stopped, so the check runs
// it in a second copy of this test program and looks at how that one ended.
const CHILD: &str = "SMART_POINTERS_DEEP_DROP";
const NODES: u32 = 1_000_000;

#[test]
fn cp4_dropping_a_million_nodes_works() {
    if std::env::var_os(CHILD).is_some() {
        // the second copy: build the list and drop it
        let mut list = List::new();
        for _ in 0..NODES {
            list.head = Some(Box::new(Node { word: String::from("w"), next: list.head.take() }));
        }
        drop(list);
        return;
    }
    let out = std::process::Command::new(std::env::current_exe().unwrap())
        .args(["cp4_dropping_a_million_nodes_works", "--exact", "--test-threads=1"])
        .env(CHILD, "1")
        .output()
        .unwrap();
    let said = String::from_utf8_lossy(&out.stderr);
    assert!(
        out.status.success(),
        "dropping a list of {} nodes did not finish: {}",
        NODES,
        said.lines().find(|l| l.contains("overflowed")).unwrap_or("the program failed")
    );
}

#[test]
fn cp5_append_puts_the_word_last() {
    let mut list = List { head: node("plum", node("fig", None)) };
    list.append("pear");
    assert_eq!(read(&list), ["plum", "fig", "pear"]);
    let mut empty = List::new();
    empty.append("kiwi");
    assert_eq!(read(&empty), ["kiwi"]);
    empty.append("lime");
    assert_eq!(read(&empty), ["kiwi", "lime"]);
}
