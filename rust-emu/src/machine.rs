// machine.rs: the machine's state, loading an image, and every memory
// access: RAM, the screen and the devices (checkpoint 3), as in mem.c.
//
// You write the parts of load and store marked todo!() in checkpoint 3,
// and a write_le to go with read_le. Everything else here is given.
use std::fmt;
use std::io::Write;

// The memory map of Part 16 (cpu.h).
pub const RAM_SIZE: u32 = 0x0008_0000;
pub const TEXT_BASE: u32 = 0x0001_0000;
pub const DATA_BASE: u32 = 0x0002_0000;
pub const STACK_TOP: u32 = 0x0008_0000;
pub const CONSOLE_OUT: u32 = 0xffff_0000;
pub const KEY_STATUS: u32 = 0xffff_0004;
pub const KEY_DATA: u32 = 0xffff_0008;
pub const EXIT_ADDR: u32 = 0xffff_000c;
pub const SCREEN_BASE: u32 = 0xffff_8000;
pub const SCREEN_SIZE: u32 = 0x0000_1000;
pub const MAX_TEXT: usize = (DATA_BASE - TEXT_BASE) as usize;
pub const MAX_DATA: usize = (STACK_TOP - DATA_BASE) as usize;

/// Why the machine stopped. Every step returns Ok(()) or one of these.
#[derive(Debug, PartialEq)]
pub enum Stop {
    Done,
    Exited(u32),
    Fault(String),
    Halted(String),
    Limit(u64),
}

impl fmt::Display for Stop {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        match self {
            Stop::Done => write!(f, "The program finished: the PC reached the end of the program."),
            Stop::Exited(c) => write!(f, "The program stored {} to EXIT (0x{:08x}).", *c as i32, EXIT_ADDR),
            Stop::Fault(m) | Stop::Halted(m) => write!(f, "{m}"),
            Stop::Limit(n) => write!(f, "still running after {n} steps, so it was stopped. Is there a loop that never ends? (-n sets the limit)"),
        }
    }
}

/// The whole machine. W is where CONSOLE_OUT's bytes go: standard output
/// in main.rs, a Vec<u8> in the tests.
pub struct Machine<W: Write> {
    pub x: [u32; 32],
    pub pc: u32,
    pub text_end: u32,
    pub ram: Vec<u8>,
    pub screen: Vec<u8>,
    pub steps: u64,
    pub console: W,
}

fn size_name(size: u32) -> &'static str {
    match size {
        4 => "word",
        2 => "halfword",
        _ => "byte",
    }
}

/// The little-endian value of 1, 2 or 4 bytes.
fn read_le(bytes: &[u8]) -> u32 {
    let mut v = 0;
    for i in 0..bytes.len() {
        v |= (bytes[i] as u32) << (8 * i);
    }
    v
}

impl<W: Write> Machine<W> {
    /// A machine with text and data in RAM, reset as the browser does.
    pub fn new(text: &[u8], data: &[u8], console: W) -> Result<Machine<W>, String> {
        if text.is_empty() {
            return Err("the text file is empty, so there is no program to run".to_string());
        }
        if text.len() % 4 != 0 {
            return Err(format!("the text file is {} bytes, not a whole number of 4-byte instructions", text.len()));
        }
        if text.len() > MAX_TEXT || data.len() > MAX_DATA {
            return Err("an image file is bigger than its part of RAM".to_string());
        }
        let mut ram = vec![0u8; RAM_SIZE as usize];
        let t = TEXT_BASE as usize;
        let d = DATA_BASE as usize;
        ram[t..t + text.len()].copy_from_slice(text);
        ram[d..d + data.len()].copy_from_slice(data);
        let mut x = [0u32; 32];
        x[2] = STACK_TOP;
        Ok(Machine {
            x,
            pc: TEXT_BASE,
            text_end: TEXT_BASE + text.len() as u32,
            ram,
            screen: vec![0u8; SCREEN_SIZE as usize],
            steps: 0,
            console,
        })
    }

    /// The little-endian word at addr in RAM (addr + 3 must be in RAM).
    pub fn ram_word(&self, addr: u32) -> u32 {
        let a = addr as usize;
        read_le(&self.ram[a..a + 4])
    }

    /// The instruction at the PC, or a fault if the PC is not on one.
    pub fn fetch(&self) -> Result<u32, Stop> {
        let pc = self.pc;
        if pc % 4 != 0 {
            return Err(Stop::Fault(format!("The PC is 0x{pc:08x}, which is not a multiple of 4, so no instruction can start there.")));
        }
        if pc < TEXT_BASE || pc >= self.text_end {
            return Err(Stop::Fault(format!("The PC jumped to 0x{pc:08x}, outside the program (0x{:08x} to 0x{:08x}).", TEXT_BASE, self.text_end - 1)));
        }
        Ok(self.ram_word(pc))
    }

    fn misaligned(name: &str, addr: u32, size: u32) -> Stop {
        Stop::Fault(format!("{name} at 0x{addr:08x} is misaligned: a {} access needs an address that is a multiple of {size}.", size_name(size)))
    }

    fn outside(name: &str, to_from: &str, addr: u32) -> Stop {
        Stop::Fault(format!("{name} {to_from} 0x{addr:08x} is outside memory. RAM is 0x00000000 to 0x0007ffff; the devices are at 0xffff0000 and 0xffff8000."))
    }

    /// Load size bytes (1, 2 or 4) from addr, zero-extended. name is the
    /// instruction (lb, lw, ...), for the fault messages.
    pub fn load(&mut self, name: &str, addr: u32, size: u32) -> Result<u32, Stop> {
        if addr % size != 0 {
            return Err(Self::misaligned(name, addr, size));
        }
        if addr < RAM_SIZE && size <= RAM_SIZE - addr {
            todo!("checkpoint 3: read size bytes from RAM with read_le")
        }
        if addr >= SCREEN_BASE && addr - SCREEN_BASE < SCREEN_SIZE {
            todo!("checkpoint 3: read size bytes from the screen")
        }
        if addr >= EXIT_ADDR && addr - EXIT_ADDR < 4 {
            todo!("checkpoint 3: a fault: the exit device can only be written")
        }
        match addr {
            KEY_STATUS | KEY_DATA => todo!("checkpoint 3: no key is ever waiting"),
            CONSOLE_OUT => todo!("checkpoint 3: a fault: the console can only be written"),
            _ => Err(Self::outside(name, "from", addr)),
        }
    }

    /// Store the low size bytes of value at addr.
    pub fn store(&mut self, name: &str, addr: u32, size: u32, value: u32) -> Result<(), Stop> {
        if addr % size != 0 {
            return Err(Self::misaligned(name, addr, size));
        }
        let _ = value;
        if addr < RAM_SIZE && size <= RAM_SIZE - addr {
            todo!("checkpoint 3: a fault if it would overwrite the program, else write size bytes with write_le")
        }
        if addr >= SCREEN_BASE && addr - SCREEN_BASE < SCREEN_SIZE {
            todo!("checkpoint 3: write size bytes to the screen")
        }
        if addr >= EXIT_ADDR && addr - EXIT_ADDR < 4 {
            todo!("checkpoint 3: EXIT takes a whole word: Stop::Exited(value), or a fault for sb and sh")
        }
        match addr {
            CONSOLE_OUT => todo!("checkpoint 3: write the low byte to self.console"),
            KEY_STATUS | KEY_DATA => todo!("checkpoint 3: a fault: the keyboard registers can only be read"),
            _ => Err(Self::outside(name, "to", addr)),
        }
    }
}
