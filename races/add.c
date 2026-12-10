/* add.c: counter = counter + 1, alone, to see what one C statement becomes.
   The chapter compiles it for RV32 with the cross-compiler:
     riscv64-unknown-elf-gcc -march=rv32im -mabi=ilp32 -O2 -c add.c
     riscv64-unknown-elf-objdump -d --no-show-raw-insn add.o */
int counter;

void add(void) {
  counter = counter + 1;
}
