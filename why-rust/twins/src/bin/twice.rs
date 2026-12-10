// twice.rs: the Rust twin of labs/heap/twice.c.
fn main() {
    let name = String::from("Harvy");
    drop(name);
    println!("freed once");
    drop(name);
    println!("freed twice");
}
