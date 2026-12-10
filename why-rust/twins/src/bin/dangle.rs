// dangle.rs: the Rust twin of labs/memory-layout/dangle.c.
fn make_number() -> &i32 {
    let n = 42;
    &n
}

fn main() {
    let p = make_number();
    println!("{}", *p);
}
