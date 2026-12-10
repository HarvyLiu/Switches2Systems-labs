// main.rs: the command line, the same as the C emulator's main.c, plus -s:
//   emu [-d] [-r] [-s] [-n STEPS] NAME.text.bin [NAME.data.bin [SCREEN.bin]]
// -d prints the disassembly and stops; -r prints the registers at the end;
// -s prints how many instructions ran (on standard error); -n sets the
// step limit. Exit status: 0 when the program finishes, the low byte of
// the code it stores to EXIT, 1 for a fault or a stop, 2 for a bad command.
// You do not need to change this file.
use emu::decode::decode;
use emu::disasm::disassemble;
use emu::machine::{Machine, Stop, TEXT_BASE};
use std::io::{self, Write};
use std::process::exit;

fn usage() {
    eprintln!("usage: emu [-d] [-r] [-s] [-n STEPS] NAME.text.bin [NAME.data.bin [SCREEN.bin]]");
    exit(2);
}

/// The bytes of the file at path, or exit 2 with the error.
fn read(path: &str) -> Vec<u8> {
    match std::fs::read(path) {
        Ok(bytes) => bytes,
        Err(e) => {
            eprintln!("{path}: {e}");
            exit(2);
        }
    }
}

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    let (mut disasm, mut regs, mut count) = (false, false, false);
    let mut max_steps: u64 = 100_000_000;
    let mut i = 0;
    while i < args.len() && args[i].starts_with('-') {
        match args[i].as_str() {
            "-d" => disasm = true,
            "-r" => regs = true,
            "-s" => count = true,
            "-n" => {
                i += 1;
                if i == args.len() {
                    return usage();
                }
                max_steps = match args[i].parse() {
                    Ok(n) => n,
                    Err(_) => return usage(),
                };
            }
            _ => return usage(),
        }
        i += 1;
    }
    let files = &args[i..];
    if files.is_empty() || files.len() > 3 {
        return usage();
    }
    let text = read(&files[0]);
    let data = match files.get(1) {
        Some(path) => read(path),
        None => Vec::new(),
    };
    let mut m = match Machine::new(&text, &data, io::stdout()) {
        Ok(m) => m,
        Err(e) => {
            eprintln!("emu: {}: {e}", files[0]);
            exit(2);
        }
    };

    if disasm {
        let mut addr = TEXT_BASE;
        while addr < m.text_end {
            let w = m.ram_word(addr);
            let _ = writeln!(m.console, "{addr:08x}: {w:08x}  {}", disassemble(decode(w), addr));
            addr += 4;
        }
        let _ = m.console.flush();
        return;
    }

    let why = m.run(max_steps);
    let _ = m.console.flush(); // the console output first, then any message
    match &why {
        Stop::Fault(msg) => eprintln!("emu: fault: {msg}"),
        Stop::Halted(_) | Stop::Limit(_) => eprintln!("emu: stopped: {why}"),
        Stop::Done | Stop::Exited(_) => {}
    }
    if count {
        eprintln!("emu: {} instructions ran", m.steps);
    }
    if regs {
        let _ = writeln!(m.console, "pc = 0x{:08x}", m.pc);
        for n in 0..32 {
            let _ = writeln!(m.console, "x{n} = 0x{:08x}", m.x[n]);
        }
        let _ = m.console.flush();
    }
    match files.get(2) {
        Some(path) => match std::fs::write(path, &m.screen) {
            Ok(()) => {}
            Err(e) => {
                eprintln!("{path}: {e}");
                exit(2);
            }
        },
        None => {}
    }
    exit(match why {
        Stop::Done => 0,
        Stop::Exited(code) => (code & 0xff) as i32,
        _ => 1,
    });
}
