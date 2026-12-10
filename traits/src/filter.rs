// filter.rs: the Filter trait, four filters, and two generic functions.
// You write the parts marked todo!() (checkpoints 1 and 2).
//
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.
use crate::pixel::{Pixel, brightness};

// A trait: the methods a type must have to be a Filter.
pub trait Filter {
    fn apply(&self, p: Pixel) -> Pixel;
}

// A struct with no fields: the type itself says which filter it is.
pub struct Invert;

pub struct Grayscale;

// Filters can carry settings in their fields.
pub struct Threshold {
    pub level: u32,
}

pub struct Brighten {
    pub percent: u32,
}

// Given: 255 - each channel.
impl Filter for Invert {
    fn apply(&self, p: Pixel) -> Pixel {
        Pixel { r: 255 - p.r, g: 255 - p.g, b: 255 - p.b }
    }
}

// Checkpoint 1: all three channels become brightness(p).
impl Filter for Grayscale {
    fn apply(&self, p: Pixel) -> Pixel {
        let _ = brightness(p);
        todo!("checkpoint 1: Grayscale")
    }
}

// Checkpoint 1: white (255, 255, 255) if brightness(p) is at least
// self.level, otherwise black (0, 0, 0).
impl Filter for Threshold {
    fn apply(&self, p: Pixel) -> Pixel {
        let _ = p;
        todo!("checkpoint 1: Threshold")
    }
}

// Checkpoint 1: each channel c becomes c * percent / 100, but at most 255.
// Do the math in u32 (c as u32), then turn the result back with as u8.
impl Filter for Brighten {
    fn apply(&self, p: Pixel) -> Pixel {
        let _ = p;
        todo!("checkpoint 1: Brighten")
    }
}

// Checkpoint 2: replace every pixel img[i] with f.apply(img[i]).
pub fn apply_all<F: Filter>(img: &mut [Pixel], f: &F) {
    let _ = img;
    let _ = f;
    todo!("checkpoint 2: apply_all")
}

// Checkpoint 2: how many pixels of img the filter f would change
// (f.apply(p) != p). img itself stays as it is.
pub fn changed<F: Filter>(img: &[Pixel], f: &F) -> usize {
    let _ = img;
    let _ = f;
    todo!("checkpoint 2: changed")
}
