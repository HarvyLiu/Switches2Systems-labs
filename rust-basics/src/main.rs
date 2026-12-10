// rust-basics: five small Part 10 programs, ported to Rust.
// Replace each todo!(...) with the function's body, then run:
//   cargo run                     to see what main prints (make only builds it)
//   cargo test    (or make test)  to check every function
// todo!() stops the program with "not yet implemented" and its message.

// for-sum.c: add the numbers from `from` to `to`, both included.
// sum_range(1, 5) is 15. When `from` is bigger than `to`, the sum is 0.
fn sum_range(from: i32, to: i32) -> i32 {
    todo!("add the numbers from {from} to {to} with a for loop")
}

// if-else.c: a score of 50 or more passes.
fn passed(score: i32) -> bool {
    todo!("say whether {score} passes")
}

// sum-to.c: n + (n - 1) + ... + 1, written as a function that calls itself.
// sum_to(0) is 0.
fn sum_to(n: i32) -> i32 {
    todo!("add {n} and every number below it, calling sum_to")
}

// The smallest n (counting 1, 2, 3, ...) whose square is bigger than limit.
// Use loop, and give the answer to break.
fn first_square_over(limit: i32) -> i32 {
    todo!("find the first n with n * n > {limit}")
}

// Divide a by b (both positive): the quotient and the remainder, as a tuple.
fn div_rem(a: i32, b: i32) -> (i32, i32) {
    todo!("divide {a} by {b}")
}

fn main() {
    println!("sum = {}", sum_range(1, 5));

    let score = 63;
    if passed(score) {
        println!("{score}: pass");
    } else {
        println!("{score}: fail");
    }

    println!("sum_to(3) = {}", sum_to(3));
    println!("first n with n * n > 50: {}", first_square_over(50));

    let (q, r) = div_rem(17, 5);
    println!("17 / 5 = {q} remainder {r}");
}

// ---- Tests. cargo test runs every function marked #[test]; assert_eq!
// stops a test, and marks it failed, when its two values differ.
// Leave the tests as they are.

#[test]
fn sum_range_one_to_five() {
    assert_eq!(sum_range(1, 5), 15);
}

#[test]
fn sum_range_backwards_is_zero() {
    assert_eq!(sum_range(5, 1), 0);
}

#[test]
fn passed_at_63() {
    assert_eq!(passed(63), true);
}

#[test]
fn passed_edges() {
    assert_eq!(passed(50), true);
    assert_eq!(passed(49), false);
}

#[test]
fn sum_to_three() {
    assert_eq!(sum_to(3), 6);
}

#[test]
fn sum_to_zero() {
    assert_eq!(sum_to(0), 0);
}

#[test]
fn first_square_over_50() {
    assert_eq!(first_square_over(50), 8);
}

#[test]
fn first_square_over_99_and_0() {
    assert_eq!(first_square_over(99), 10);
    assert_eq!(first_square_over(0), 1);
}

#[test]
fn div_rem_17_by_5() {
    assert_eq!(div_rem(17, 5), (3, 2));
}

#[test]
fn div_rem_exact() {
    assert_eq!(div_rem(12, 4), (3, 0));
}
