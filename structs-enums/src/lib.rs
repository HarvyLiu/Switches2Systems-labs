// The structs-enums lab: count and follow RISC-V instructions.
// make test runs the checks in tests/checkpoints.rs (do not edit that file).
//
// Given (no need to change): the Instr enum, the Word struct with its field
// and decode methods (the chapter's decoder), the Format enum and count().
// Yours: five todo!() bodies, checkpoints 1 to 5.
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.
//
// pub makes a name usable from the test file, which is outside this one.
// #[derive(Debug, PartialEq)] is what the compiler suggested in the chapter:
// it lets the tests compare values with assert_eq! and print them when a
// check fails.

// One variant per instruction format, each with the fields that format has.
#[derive(Debug, PartialEq)]
pub enum Instr {
    R { rd: u32, funct3: u32, rs1: u32, rs2: u32, funct7: u32 },
    I { opcode: u32, rd: u32, funct3: u32, rs1: u32, imm: i32 },
    S { funct3: u32, rs1: u32, rs2: u32, imm: i32 },
    B { funct3: u32, rs1: u32, rs2: u32, imm: i32 },
    // imm is the 20-bit field as written in the instruction, as objdump shows it.
    U { opcode: u32, rd: u32, imm: u32 },
    J { rd: u32, imm: i32 },
    Unknown(u32),
}

// Just the format, with no fields: an enum like C's.
#[derive(Debug, PartialEq)]
pub enum Format {
    R,
    I,
    S,
    B,
    U,
    J,
    Unknown,
}

pub struct Word {
    pub bits: u32,
}

impl Word {
    // Bits hi down to lo of the word, moved down to bit 0.
    pub fn field(&self, hi: u32, lo: u32) -> u32 {
        (self.bits >> lo) & ((1 << (hi - lo + 1)) - 1)
    }

    pub fn decode(&self) -> Instr {
        let opcode = self.field(6, 0);
        let rd = self.field(11, 7);
        let funct3 = self.field(14, 12);
        let rs1 = self.field(19, 15);
        let rs2 = self.field(24, 20);
        let signed = self.bits as i32;
        match opcode {
            0x33 => Instr::R { rd, funct3, rs1, rs2, funct7: self.field(31, 25) },
            0x13 | 0x03 | 0x67 | 0x73 => Instr::I { opcode, rd, funct3, rs1, imm: signed >> 20 },
            0x23 => {
                let imm = (signed >> 25 << 5) | self.field(11, 7) as i32;
                Instr::S { funct3, rs1, rs2, imm }
            }
            0x63 => {
                let imm = (signed >> 31 << 12)
                    | (self.field(7, 7) << 11) as i32
                    | (self.field(30, 25) << 5) as i32
                    | (self.field(11, 8) << 1) as i32;
                Instr::B { funct3, rs1, rs2, imm }
            }
            0x37 | 0x17 => Instr::U { opcode, rd, imm: self.bits >> 12 },
            0x6f => {
                let imm = (signed >> 31 << 20)
                    | (self.field(19, 12) << 12) as i32
                    | (self.field(20, 20) << 11) as i32
                    | (self.field(30, 21) << 1) as i32;
                Instr::J { rd, imm }
            }
            _ => Instr::Unknown(self.bits),
        }
    }

    // Checkpoint 2: the word's format, from its opcode (bits 6 to 0), with
    // the same opcodes decode uses: 0x33 is R; 0x13, 0x03, 0x67 and 0x73 are
    // I; 0x23 is S; 0x63 is B; 0x37 and 0x17 are U; 0x6f is J; any other
    // opcode is Unknown. So the format always names decode's variant.
    pub fn format(&self) -> Format {
        todo!("checkpoint 2")
    }
}

// How many words of each format a program has.
pub struct Counts {
    pub r: u32,
    pub i: u32,
    pub s: u32,
    pub b: u32,
    pub u: u32,
    pub j: u32,
    pub unknown: u32,
}

impl Counts {
    // Checkpoint 1 (two parts): new gives a Counts with every count 0, and
    // total adds up all seven counts.
    pub fn new() -> Counts {
        todo!("checkpoint 1")
    }

    pub fn total(&self) -> u32 {
        todo!("checkpoint 1")
    }

    // Checkpoint 3: add one to the count of format f.
    pub fn add(&mut self, f: Format) {
        let _ = f;
        todo!("checkpoint 3")
    }
}

// Given: counts the formats of a list of words. It works once
// checkpoints 1, 2 and 3 do.
pub fn count(words: &[u32]) -> Counts {
    let mut counts = Counts::new();
    for i in 0..words.len() {
        let word = Word { bits: words[i] };
        counts.add(word.format());
    }
    counts
}

impl Instr {
    // Checkpoint 4: the register this instruction writes. R, I, U and J
    // have an rd field: give it. S, B and Unknown write no register: give 0
    // (writing x0 changes nothing, so 0 is honest).
    // self is a &Instr, so a field you take out of it in a match arm is a
    // &u32: write *rd for the number.
    pub fn rd(&self) -> u32 {
        todo!("checkpoint 4")
    }

    // Checkpoint 5 (challenge): where the program goes next if this
    // instruction, at address pc, branches or jumps. For B and J that is pc
    // plus imm (objdump printed these targets: the beq at 0x18 goes to
    // 0x28). For any other instruction it is the next one, pc + 4.
    // Addresses wrap around at 2^32, as on the machine.
    pub fn jump_target(&self, pc: u32) -> u32 {
        let _ = pc;
        todo!("checkpoint 5")
    }
}
