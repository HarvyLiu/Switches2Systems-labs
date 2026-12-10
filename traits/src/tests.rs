// tests.rs (provided): the checks, one #[test] function each. Do not edit this
// file: write src/filter.rs and src/pixel.rs instead.
//
//   cargo test           run them all (make test does this, with a time limit)
//   cargo test cp2       run only the checks whose names contain cp2
use crate::filter::{Brighten, Filter, Grayscale, Invert, Threshold, apply_all, changed};
use crate::pixel::{Pixel, brighter, brightest};

fn px(r: u8, g: u8, b: u8) -> Pixel {
    Pixel { r, g, b }
}

#[test]
fn given_invert() {
    assert_eq!(Invert.apply(px(10, 20, 30)), px(245, 235, 225));
}

#[test]
fn cp1_grayscale_mixes() {
    // (299 * 10 + 587 * 20 + 114 * 30) / 1000 = 18
    assert_eq!(Grayscale.apply(px(10, 20, 30)), px(18, 18, 18));
}

#[test]
fn cp1_grayscale_keeps_gray() {
    assert_eq!(Grayscale.apply(px(77, 77, 77)), px(77, 77, 77));
    assert_eq!(Grayscale.apply(px(255, 255, 255)), px(255, 255, 255));
}

#[test]
fn cp1_threshold_at_level() {
    let t = Threshold { level: 128 };
    assert_eq!(t.apply(px(128, 128, 128)), px(255, 255, 255), "brightness 128 is at the level");
    assert_eq!(t.apply(px(127, 127, 127)), px(0, 0, 0), "brightness 127 is below it");
}

#[test]
fn cp1_threshold_uses_its_level() {
    let t = Threshold { level: 18 };
    assert_eq!(t.apply(px(10, 20, 30)), px(255, 255, 255), "brightness 18, level 18");
    let t = Threshold { level: 19 };
    assert_eq!(t.apply(px(10, 20, 30)), px(0, 0, 0), "brightness 18, level 19");
}

#[test]
fn cp1_brighten_scales() {
    let b = Brighten { percent: 150 };
    assert_eq!(b.apply(px(10, 100, 0)), px(15, 150, 0));
    let b = Brighten { percent: 50 };
    assert_eq!(b.apply(px(10, 100, 255)), px(5, 50, 127));
}

#[test]
fn cp1_brighten_stops_at_255() {
    let b = Brighten { percent: 150 };
    assert_eq!(b.apply(px(200, 170, 171)), px(255, 255, 255));
}

#[test]
fn cp2_apply_all_every_pixel() {
    let mut img = vec![px(0, 0, 0), px(10, 20, 30), px(255, 128, 64)];
    apply_all(&mut img, &Invert);
    assert_eq!(img, vec![px(255, 255, 255), px(245, 235, 225), px(0, 127, 191)]);
}

#[test]
fn cp2_apply_all_with_settings() {
    let mut img = vec![px(10, 100, 0), px(128, 128, 128), px(0, 0, 0)];
    apply_all(&mut img, &Brighten { percent: 150 });
    assert_eq!(img, vec![px(15, 150, 0), px(192, 192, 192), px(0, 0, 0)]);
    apply_all(&mut img, &Threshold { level: 128 });
    assert_eq!(img, vec![px(0, 0, 0), px(255, 255, 255), px(0, 0, 0)]);
}

#[test]
fn cp2_apply_all_empty() {
    let mut img: Vec<Pixel> = Vec::new();
    apply_all(&mut img, &Grayscale);
    assert_eq!(img.len(), 0);
}

#[test]
fn cp2_changed_counts() {
    let img = vec![px(0, 0, 0), px(77, 77, 77), px(10, 20, 30), px(255, 255, 255)];
    assert_eq!(changed(&img, &Grayscale), 1, "only (10, 20, 30) is not gray");
    assert_eq!(changed(&img, &Invert), 4);
    assert_eq!(img[2], px(10, 20, 30), "changed must not change img");
}

#[test]
fn cp3_brighter_picks() {
    let dark = px(10, 20, 30);
    let red = px(200, 0, 0);
    assert_eq!(*brighter(&dark, &red), red);
    assert_eq!(*brighter(&red, &dark), red);
}

#[test]
fn cp3_brighter_tie_is_a() {
    // Both have brightness 29: (299 * 100) / 1000 and (587 * 51) / 1000.
    let a = px(100, 0, 0);
    let b = px(0, 51, 0);
    assert_eq!(*brighter(&a, &b), a);
    assert_eq!(*brighter(&b, &a), b);
}

#[test]
fn cp3_brightest_first_of_equals() {
    let img = vec![px(10, 20, 30), px(100, 0, 0), px(0, 51, 0), px(0, 0, 9)];
    assert_eq!(brightest(&img), Some(&px(100, 0, 0)));
}

#[test]
fn cp3_brightest_empty() {
    let img: Vec<Pixel> = Vec::new();
    assert_eq!(brightest(&img), None);
}
