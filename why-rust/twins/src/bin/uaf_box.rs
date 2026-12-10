// uaf_box.rs: labs/heap/uaf.c again, with a pixel on the heap (Box: Part 25).
struct Pixel {
    r: u8,
    g: u8,
    b: u8,
}

fn main() {
    let p = Box::new(Pixel { r: 42, g: 0, b: 0 });
    println!("red is {}", p.r);
    drop(p);
    println!("after free: {}", p.r);
}
