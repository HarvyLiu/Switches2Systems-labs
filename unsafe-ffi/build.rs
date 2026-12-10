// build.rs: cargo runs this program before it compiles the crate. It
// compiles c/vec.c (the Part 14 library) with gcc, packs it into a static
// library with ar, and tells cargo where that library is. Only the standard
// library is used, so it builds with no network.
use std::env;
use std::path::PathBuf;
use std::process::Command;

fn main() {
    // OUT_DIR: a folder cargo gives the build script for what it makes.
    let out = PathBuf::from(env::var("OUT_DIR").unwrap());

    let status = Command::new("gcc")
        .args(["-std=c17", "-Wall", "-Wextra", "-O2", "-c", "c/vec.c", "-o"])
        .arg(out.join("vec.o"))
        .status()
        .expect("could not run gcc");
    assert!(status.success(), "gcc failed");

    let status = Command::new("ar")
        .arg("crs")
        .arg(out.join("libvec.a"))
        .arg(out.join("vec.o"))
        .status()
        .expect("could not run ar");
    assert!(status.success(), "ar failed");

    // Lines that start with cargo:: are instructions to cargo: look for
    // libraries in OUT_DIR, link libvec.a, and run this script again when
    // the C files change.
    println!("cargo::rustc-link-search=native={}", out.display());
    println!("cargo::rustc-link-lib=static=vec");
    println!("cargo::rerun-if-changed=c/vec.c");
    println!("cargo::rerun-if-changed=c/vec.h");
}
