// The closures lab. Five functions, each a todo!() to replace.
// make test runs the checks in tests/checkpoints.rs (do not edit that file).
//
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.

// One pixel, as in Part 15's pixel.h: three color bytes.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Pixel {
    pub r: u8,
    pub g: u8,
    pub b: u8,
}

// Given: Part 15's brightness, the Rec. 601 weights as whole numbers.
pub fn brightness(p: Pixel) -> u32 {
    (299 * p.r as u32 + 587 * p.g as u32 + 114 * p.b as u32) / 1000
}

// Checkpoint 1: Part 15's apply_to_pixels, with a closure instead of a
// function pointer. Call f on every pixel and store what it returns.
pub fn apply_to_pixels<F: FnMut(Pixel) -> Pixel>(img: &mut [Pixel], mut f: F) {
    let _ = img;
    let _ = &mut f;
    todo!("checkpoint 1")
}

// Checkpoint 2: Part 15's threshold with any level, not only 128. A pixel
// becomes white (255, 255, 255) if brightness(p) >= level, else black
// (0, 0, 0). Call apply_to_pixels with a closure that uses level.
pub fn threshold(img: &mut [Pixel], level: u32) {
    let _ = img;
    let _ = level;
    todo!("checkpoint 2")
}

// Checkpoint 3: how many pixels have brightness(p) >= level. This is the
// loop the C way. Write it as one iterator chain instead.
//
//     let mut n = 0;
//     for i in 0..img.len() {
//         if brightness(img[i]) >= level {
//             n += 1;
//         }
//     }
//     n
pub fn count_bright(img: &[Pixel], level: u32) -> usize {
    let _ = img;
    let _ = level;
    todo!("checkpoint 3")
}

// Checkpoint 4: a new image in which every channel of each pixel is
// brightness(p). img itself does not change. The loop way:
//
//     let mut out = Vec::new();
//     for i in 0..img.len() {
//         let v = brightness(img[i]) as u8;
//         out.push(Pixel { r: v, g: v, b: v });
//     }
//     out
//
// Write it as one iterator chain that ends in collect().
pub fn grayscale(img: &[Pixel]) -> Vec<Pixel> {
    let _ = img;
    todo!("checkpoint 4")
}

// Checkpoint 5 (challenge): blend two images. Pixel i of the result is the
// average of pixel i of a and pixel i of b, channel by channel, rounded
// down: red 200 and red 100 give red 150. If one image is longer, its
// extra pixels are left out. No index loop this time.
pub fn blend(a: &[Pixel], b: &[Pixel]) -> Vec<Pixel> {
    let _ = a;
    let _ = b;
    todo!("checkpoint 5")
}
