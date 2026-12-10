// pixel.rs: the pixel type, and checkpoint 3 (lifetimes). As in filter.rs,
// delete each `let _ = ...;` line when you write the body.
//
// derive asks the compiler to write these traits for Pixel.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Pixel {
    pub r: u8,
    pub g: u8,
    pub b: u8,
}

// How bright a pixel looks, 0 to 255, as in the C lab:
// (299 r + 587 g + 114 b) / 1000, in whole numbers.
pub fn brightness(p: Pixel) -> u32 {
    (299 * p.r as u32 + 587 * p.g as u32 + 114 * p.b as u32) / 1000
}

// Checkpoint 3: return the brighter of the two pixels: a if it is at least
// as bright as b, otherwise b. Return one of the two references, not a copy.
pub fn brighter<'a>(a: &'a Pixel, b: &'a Pixel) -> &'a Pixel {
    let _ = a;
    let _ = b;
    todo!("checkpoint 3: compare brightness(*a) with brightness(*b)")
}

// Checkpoint 3: the brightest pixel of img (the first one, if several are
// equally bright), or None if img is empty. Use brighter.
pub fn brightest(img: &[Pixel]) -> Option<&Pixel> {
    let _ = img;
    todo!("checkpoint 3: start with &img[0], then keep the brighter one")
}
