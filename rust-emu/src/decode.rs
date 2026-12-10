// decode.rs: one instruction word into an Inst (checkpoint 1).
// The fields come out with shifts and masks, as in decode.c. Immediates are
// sign-extended to u32 bit patterns: 0xffff_ffff is -1.
//
// You write the parts marked todo!(): three immediates, then the arms of
// decode that are still todo!(). The enums, the fields, imm_i, imm_u and
// the lui, auipc and load arms are given; port the rest from decode.c.
// A `let _ = ...;` line only keeps the compiler from warning about an
// unused name while a body is a todo!(). Delete it when you write the body.

// Each derive line asks the compiler to write these traits for the enum:
// Clone and Copy (an Inst is copied like an integer), Debug ({:?}) and
// PartialEq and Eq (== between two of them).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Branch { Beq, Bne, Blt, Bge, Bltu, Bgeu }

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Load { Lb, Lh, Lw, Lbu, Lhu }

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Store { Sb, Sh, Sw }

/// Register-immediate operations. For the three shifts, imm is the shift amount.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AluImm { Addi, Slti, Sltiu, Xori, Ori, Andi, Slli, Srli, Srai }

/// Register-register operations, the M extension included.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Alu {
    Add, Sub, Sll, Slt, Sltu, Xor, Srl, Sra, Or, And,
    Mul, Mulh, Mulhsu, Mulhu, Div, Divu, Rem, Remu,
}

/// One decoded instruction: one variant per format, with its fields.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Inst {
    Lui { rd: usize, imm: u32 },
    Auipc { rd: usize, imm: u32 },
    Jal { rd: usize, imm: u32 },
    Jalr { rd: usize, rs1: usize, imm: u32 },
    Branch { op: Branch, rs1: usize, rs2: usize, imm: u32 },
    Load { op: Load, rd: usize, rs1: usize, imm: u32 },
    Store { op: Store, rs1: usize, rs2: usize, imm: u32 },
    AluImm { op: AluImm, rd: usize, rs1: usize, imm: u32 },
    Alu { op: Alu, rd: usize, rs1: usize, rs2: usize },
    Fence { pred: u32, succ: u32, tso: bool },
    Ecall,
    Ebreak,
    Unknown,
}

pub fn opcode(w: u32) -> u32 { w & 0x7f }
pub fn rd(w: u32) -> usize { ((w >> 7) & 0x1f) as usize }
pub fn funct3(w: u32) -> u32 { (w >> 12) & 0x7 }
pub fn rs1(w: u32) -> usize { ((w >> 15) & 0x1f) as usize }
pub fn rs2(w: u32) -> usize { ((w >> 20) & 0x1f) as usize }
pub fn funct7(w: u32) -> u32 { w >> 25 }

/// Copy bit (bits - 1) of v into every bit above it.
fn sign_extend(v: u32, bits: u32) -> u32 {
    let shift = 32 - bits;
    // >> on an i32 is an arithmetic shift in Rust: it copies the sign bit.
    (((v << shift) as i32) >> shift) as u32
}

pub fn imm_i(w: u32) -> u32 { sign_extend(w >> 20, 12) }
pub fn imm_u(w: u32) -> u32 { w & 0xffff_f000 }

pub fn imm_s(w: u32) -> u32 {
    let _ = w;
    todo!("checkpoint 1: the S-type immediate (stores)")
}

pub fn imm_b(w: u32) -> u32 {
    let _ = w;
    todo!("checkpoint 1: the B-type immediate (branches)")
}

pub fn imm_j(w: u32) -> u32 {
    let _ = w;
    todo!("checkpoint 1: the J-type immediate (jal)")
}

pub fn decode(w: u32) -> Inst {
    let (rd, rs1, rs2, f3, f7) = (rd(w), rs1(w), rs2(w), funct3(w), funct7(w));
    let _ = (rs2, f7);
    match opcode(w) {
        0x37 => Inst::Lui { rd, imm: imm_u(w) },
        0x17 => Inst::Auipc { rd, imm: imm_u(w) },
        0x03 => {
            let op = match f3 {
                0 => Load::Lb,
                1 => Load::Lh,
                2 => Load::Lw,
                4 => Load::Lbu,
                5 => Load::Lhu,
                _ => return Inst::Unknown,
            };
            Inst::Load { op, rd, rs1, imm: imm_i(w) }
        }
        0x6f => todo!("checkpoint 1: jal"),
        0x67 => todo!("checkpoint 1: jalr (funct3 must be 0)"),
        0x63 => todo!("checkpoint 1: the six branches"),
        0x23 => todo!("checkpoint 1: sb, sh and sw"),
        0x13 => todo!("checkpoint 1: the register-immediate instructions"),
        0x33 => todo!("checkpoint 1: the register-register instructions, M included"),
        0x0f => todo!("checkpoint 1: fence and fence.tso (funct3 must be 0)"),
        0x73 => todo!("checkpoint 1: ecall and ebreak (only those two words)"),
        _ => Inst::Unknown,
    }
}
