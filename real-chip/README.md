# real-chip: read RV32IMC machine code and the ESP32-C3's vector table (Part 30)

The ESP32-C3's CPU runs RV32IMC: Part 19's RV32IM plus the C extension's
16-bit instructions. Here you teach a small C program to tell 16-bit from
32-bit instructions, walk a real chip program's machine code with it and
compare your count with objdump's, and work out where the chip's vectored
`mtvec` sends each interrupt. All of it runs on your own computer.

| Step | You change | Check with |
|---|---|---|
| 1 | `insn.c`: `insn_len` | `make test` (topic `insn`) |
| 2 | `insn.c`: `count_insns` | `make count`, `make test` (topic `count`) |
| 3 | `insn.c`: `vector_addr`, `mcause_id`, `mcause_is_interrupt` | `make test` (topic `vector`) |

## What is here

- `irq.c`, `odd.s`: the chapter's interrupt demo for the ESP32-C3, the
  same sources as the course's own `irq.bin`. `make` builds `irq.elf` and
  cuts its machine code out into `irq.text.bin`. To run the demo, use the
  course's `irq.bin` on Wokwi as the chapter shows (`diagram.json` is its
  board); `make bin` builds your own once you have esptool (next chapter).
- `start.s`, `ram.ld`, `c3.h`, `wdt.c`, `uart0.c`, `systimer.c`: the Part
  30 startup code, linker script, registers and helpers. `c3.h` adds the
  SYSTIMER's second alarm for this demo.
- `sum.c`: a small C file for `make sizes` and `make dump` (rv32im against
  rv32imc). It is not part of the chip program.
- `insn.h`, `insn.c`: your code. Pure logic, no registers.
- `count.c`: `make count` runs your `count_insns` on `irq.text.bin` and
  prints objdump's count under it.
- `tests/test_insn.c`: the checkpoints, built with the sanitizers.

## Commands

    make          build irq.elf and irq.text.bin
    make sizes    sum.c for rv32im and rv32imc, and their sizes
    make dump     objdump -d of both builds of sum.c
    make count    your count next to objdump's
    make test     the three checkpoints
    make clean

Nothing here ran on a real chip: the course's runs of the demo are on the
Wokwi simulator.
