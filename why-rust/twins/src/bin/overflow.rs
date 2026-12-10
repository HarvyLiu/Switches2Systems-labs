// overflow.rs: the Rust twin of labs/strings/trample.c: ten letters, eight bytes.
fn main() {
    let text = "ABCDEFGHIJ".as_bytes();
    let mut name = [0u8; 8];
    for i in 0..text.len() {
        name[i] = text[i];
    }
    println!("{:?}", name);
}
