// leak.rs: the Rust twin of labs/heap/leak.c.
fn main() {
    let mut name = String::from("first pixel");
    println!("{name}");
    name = String::from("second pixel");
    println!("{name}");
}
