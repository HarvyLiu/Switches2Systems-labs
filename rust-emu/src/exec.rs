// exec.rs: run one instruction (step) and a whole program (run), as exec.c.
// Registers are u32. Where the hardware wraps, the code says so with
// wrapping_*: in a debug build a plain + panics when it overflows.
//
// You write the parts marked todo!(): the rest of the ALU and the jumps and
// branches in checkpoint 2, then loads, stores and the M extension in
// checkpoint 3. Add Branch, Load and Store to the first use line when you
// need them.
use crate::decode::{decode, Alu, AluImm, Inst};
use crate::machine::{Machine, Stop};
use std::io::Write;

/// A register-register operation on the values a and b.
fn alu(op: Alu, a: u32, b: u32) -> u32 {
    match op {
        Alu::Add => a.wrapping_add(b),
        Alu::Sub => a.wrapping_sub(b),
        Alu::Mul | Alu::Mulh | Alu::Mulhsu | Alu::Mulhu | Alu::Div | Alu::Divu | Alu::Rem | Alu::Remu => {
            todo!("checkpoint 3: the M extension, with RISC-V's results for division by zero and overflow")
        }
        _ => todo!("checkpoint 2: the shifts, the comparisons and the logic operations"),
    }
}

impl<W: Write> Machine<W> {
    /// Run one instruction. Ok(()) if the machine should go on.
    pub fn step(&mut self) -> Result<(), Stop> {
        let w = self.fetch()?;
        let pc = self.pc;
        let mut next = pc.wrapping_add(4);
        let x = self.x; // a copy of the registers, as they were before this instruction
        // The register to write and its new value, if the instruction writes one.
        let rd_value: Option<(usize, u32)> = match decode(w) {
            Inst::Lui { rd, imm } => Some((rd, imm)),
            Inst::Auipc { rd, imm } => Some((rd, pc.wrapping_add(imm))),
            Inst::Jal { rd, imm } => {
                next = pc.wrapping_add(imm);
                Some((rd, pc.wrapping_add(4)))
            }
            Inst::Jalr { .. } => todo!("checkpoint 2: jalr"),
            Inst::Branch { .. } => todo!("checkpoint 2: the six branches"),
            Inst::Load { .. } => todo!("checkpoint 3: the five loads, with self.load"),
            // A store to EXIT stops the machine, but it still counts as one
            // instruction: the PC moves past it first (the exit image checks it).
            Inst::Store { .. } => todo!("checkpoint 3: sb, sh and sw, with self.store"),
            Inst::AluImm { op, rd, rs1, imm } => {
                let a = x[rs1];
                let v = match op {
                    AluImm::Addi => a.wrapping_add(imm),
                    _ => todo!("checkpoint 2: the other register-immediate instructions"),
                };
                Some((rd, v))
            }
            Inst::Alu { op, rd, rs1, rs2 } => Some((rd, alu(op, x[rs1], x[rs2]))),
            Inst::Fence { .. } => None, // one hart, no caches: nothing to order
            Inst::Ecall => return Err(Stop::Halted(format!(
                "ecall at 0x{pc:08x} asks an operating system for a service. There is none here: traps come in Part 19."))),
            Inst::Ebreak => return Err(Stop::Halted(format!(
                "ebreak at 0x{pc:08x} hands control to a debugger. There is none here: traps come in Part 19."))),
            Inst::Unknown => return Err(Stop::Fault(format!("0x{w:08x} at 0x{pc:08x} is not an RV32IM instruction."))),
        };
        match rd_value {
            Some((rd, v)) => {
                if rd != 0 {
                    self.x[rd] = v; // x0 stays 0
                }
            }
            None => {}
        }
        self.pc = next;
        self.steps += 1;
        if self.pc == self.text_end {
            return Err(Stop::Done);
        }
        Ok(())
    }

    /// Run until the program stops, or max_steps instructions have run.
    pub fn run(&mut self, max_steps: u64) -> Stop {
        loop {
            if self.steps >= max_steps {
                return Stop::Limit(max_steps);
            }
            match self.step() {
                Ok(()) => {}
                Err(why) => return why,
            }
        }
    }
}
