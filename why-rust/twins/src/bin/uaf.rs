// uaf.rs: the Rust twin of labs/heap/uaf.c, with a String.
fn main() {
    let name = String::from("Harvy");
    println!("name is {name}");
    drop(name);
    println!("after free: {name}");
}
