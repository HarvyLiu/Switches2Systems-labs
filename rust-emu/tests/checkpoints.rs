// checkpoints.rs: cargo test runs the C lab's test images (labs/emu/tests)
// on your Machine, with no shell checker in between: one test per
// checkpoint. A test lists every image that fails and why.
//   cargo test cp1      only checkpoint 1 (cp2, cp3 likewise)
// The Makefile sets EMU_LAB to the C lab's folder (../emu if you run
// cargo test yourself). You do not need to change this file.
use emu::decode::decode;
use emu::disasm::disassemble;
use emu::machine::{Machine, Stop, TEXT_BASE};

fn dir() -> String {
    match std::env::var("EMU_LAB") {
        Ok(lab) => format!("{lab}/tests"),
        Err(_) => "../emu/tests".to_string(),
    }
}

fn read(name: &str, ext: &str) -> Vec<u8> {
    let path = format!("{}/{name}.{ext}", dir());
    match std::fs::read(&path) {
        Ok(bytes) => bytes,
        Err(e) => panic!("{path}: {e} (is the C lab, labs/emu, next to this one?)"),
    }
}

/// The lines of images.txt for these checkpoints (all of them for decode):
/// name, checkpoint, how it stops, exit code, screen.
fn images(checkpoints: &[&str]) -> Vec<Vec<String>> {
    let index = String::from_utf8(read("images", "txt")).unwrap();
    let mut out = Vec::new();
    for line in index.lines() {
        if line.starts_with('#') || line.trim().is_empty() {
            continue;
        }
        let f: Vec<String> = line.split_whitespace().map(|s| s.to_string()).collect();
        if checkpoints.contains(&"decode") || checkpoints.contains(&f[1].as_str()) {
            out.push(f);
        }
    }
    out
}

/// What emu -d prints for the image.
fn disassembly(name: &str) -> String {
    let m = Machine::new(&read(name, "text.bin"), &read(name, "data.bin"), Vec::new()).unwrap();
    let mut s = String::new();
    let mut addr = TEXT_BASE;
    while addr < m.text_end {
        let w = m.ram_word(addr);
        s += &format!("{addr:08x}: {w:08x}  {}\n", disassemble(decode(w), addr));
        addr += 4;
    }
    s
}

/// The register dump, as emu -r prints it.
fn dump(m: &Machine<Vec<u8>>) -> String {
    let mut s = format!("pc = 0x{:08x}\n", m.pc);
    for n in 0..32 {
        s += &format!("x{n} = 0x{:08x}\n", m.x[n]);
    }
    s
}

/// Run one image; Err says how it differs from the course's run.
fn check_run(f: &[String]) -> Result<(), String> {
    let name = &f[0];
    let mut m = Machine::new(&read(name, "text.bin"), &read(name, "data.bin"), Vec::new()).unwrap();
    let why = m.run(2_000_000);
    let stopped_right = match f[2].as_str() {
        "done" => why == Stop::Done,
        "exited" => why == Stop::Exited(f[3].parse::<i32>().unwrap() as u32),
        _ => match why {
            Stop::Fault(_) => true,
            _ => false,
        },
    };
    if !stopped_right {
        return Err(format!("it should stop with \"{}\", but it stopped with {why:?}", f[2]));
    }
    if dump(&m) != String::from_utf8(read(name, "dump")).unwrap() {
        return Err("the registers at the end differ (emu -r shows them)".to_string());
    }
    if m.console != read(name, "out") {
        return Err("the console output differs".to_string());
    }
    if f[4] == "yes" && m.screen != read(name, "screen.bin") {
        return Err("the screen differs".to_string());
    }
    Ok(())
}

fn check(checkpoints: &[&str]) {
    let list = images(checkpoints);
    let mut failed = Vec::new();
    for f in &list {
        let result = if checkpoints == ["decode"] {
            let want = String::from_utf8(read(&f[0], "dis")).unwrap();
            if disassembly(&f[0]) == want { Ok(()) } else { Err("the disassembly differs".to_string()) }
        } else {
            check_run(f)
        };
        match result {
            Ok(()) => {}
            Err(e) => failed.push(format!("  {}: {e}", f[0])),
        }
    }
    assert!(failed.is_empty(), "{} of {} images fail:\n{}", failed.len(), list.len(), failed.join("\n"));
}

#[test]
fn cp1_decode() {
    check(&["decode"]);
}

#[test]
fn cp2_execute() {
    check(&["alu", "control"]);
}

#[test]
fn cp3_devices() {
    check(&["memory", "devices", "exit"]);
}
