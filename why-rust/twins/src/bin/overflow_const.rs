// overflow_const.rs: a write past the end, at an index the compiler can see.
fn main() {
    let mut name = [0u8; 8];
    name[9] = 74;
    println!("{:?}", name);
}
