// hexfile.rs (provided): read and write an image as text, like the C lab's
// imageio.c. One pixel is six hex digits RRGGBB; pixels are separated by
// white space, and write_pixels puts 16 pixels on each line.
use crate::pixel::Pixel;
use std::fs;
use std::io;

pub fn read_pixels(path: &str) -> Result<Vec<Pixel>, io::Error> {
    let text = fs::read_to_string(path)?;
    let mut img = Vec::new();
    // split_whitespace hands out the words of the text one at a time.
    for word in text.split_whitespace() {
        if word.len() != 6 {
            return Err(bad_pixel(img.len()));
        }
        // from_str_radix(word, 16) reads the word as a hex number.
        let v = match u32::from_str_radix(word, 16) {
            Ok(v) => v,
            Err(_) => return Err(bad_pixel(img.len())),
        };
        img.push(Pixel { r: (v >> 16) as u8, g: (v >> 8) as u8, b: v as u8 });
    }
    Ok(img)
}

// format! works like println!, but returns the text as a String.
fn bad_pixel(n: usize) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, format!("pixel {} is not six hex digits", n))
}

pub fn write_pixels(path: &str, img: &[Pixel]) -> Result<(), io::Error> {
    let mut text = String::new();
    for i in 0..img.len() {
        let p = img[i];
        text.push_str(&format!("{:02X}{:02X}{:02X}", p.r, p.g, p.b));
        if i % 16 == 15 || i == img.len() - 1 {
            text.push('\n');
        } else {
            text.push(' ');
        }
    }
    fs::write(path, text)
}
