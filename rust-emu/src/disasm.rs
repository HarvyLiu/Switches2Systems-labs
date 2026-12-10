// disasm.rs: an Inst as the course's disassembler prints it (checkpoint 1),
// the same text as disasm.c: x numbers, decimal immediates, branch and jump
// targets as absolute hex addresses.
//
// You write the arms marked todo!(), with a name function for each kind of
// operation, like load_name below. Add the kinds you use (Alu, AluImm,
// Branch, Store) to the use line.
use crate::decode::{Inst, Load};

fn load_name(op: Load) -> &'static str {
    match op {
        Load::Lb => "lb", Load::Lh => "lh", Load::Lw => "lw", Load::Lbu => "lbu", Load::Lhu => "lhu",
    }
}

/// A fence's predecessor or successor set: some of i, o, r, w, or 0.
fn fence_set(bits: u32) -> String {
    let mut s = String::new();
    for (bit, c) in [(8, 'i'), (4, 'o'), (2, 'r'), (1, 'w')] {
        if bits & bit != 0 {
            s.push(c);
        }
    }
    if s.is_empty() { "0".to_string() } else { s }
}

/// The text of inst, which is at address pc.
pub fn disassemble(inst: Inst, pc: u32) -> String {
    let _ = pc;
    match inst {
        Inst::Unknown => "unknown".to_string(),
        Inst::Lui { rd, imm } => format!("lui x{rd}, 0x{:x}", imm >> 12),
        Inst::Auipc { rd, imm } => format!("auipc x{rd}, 0x{:x}", imm >> 12),
        Inst::Load { op, rd, rs1, imm } => format!("{} x{rd}, {}(x{rs1})", load_name(op), imm as i32),
        Inst::Fence { tso: true, .. } => "fence.tso".to_string(),
        Inst::Fence { pred, succ, .. } => format!("fence {}, {}", fence_set(pred), fence_set(succ)),
        Inst::Ecall => "ecall".to_string(),
        Inst::Ebreak => "ebreak".to_string(),
        _ => todo!("checkpoint 1: jal, jalr, the branches, the stores and the ALU instructions"),
    }
}
