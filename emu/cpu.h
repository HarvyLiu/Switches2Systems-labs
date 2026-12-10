/*
 * cpu.h: the state of the machine your emulator imitates, a 32-bit RISC-V
 * (RV32IM), and the course's memory map. The map is the course's own
 * design, the same as the browser simulator's, so the two run the same
 * program images the same way.
 */
#ifndef CPU_H
#define CPU_H

#include <stdint.h>

/* The memory map. The u makes each number an unsigned int. */
#define RAM_SIZE    0x00080000u /* 512 KiB of RAM, at addresses 0 to 0x7ffff */
#define TEXT_BASE   0x00010000u /* NAME.text.bin is loaded here; the PC starts here */
#define DATA_BASE   0x00020000u /* NAME.data.bin is loaded here */
#define STACK_TOP   0x00080000u /* sp starts here, one past the end of RAM */
#define CONSOLE_OUT 0xffff0000u /* store a byte here: it is printed */
#define KEY_STATUS  0xffff0004u /* load: 1 if a key is waiting (never, here) */
#define KEY_DATA    0xffff0008u /* load: the waiting key's ASCII code */
#define EXIT_ADDR   0xffff000cu /* Part 17: store a word here to stop */
#define MTIME_LO    0xffff0010u /* Part 19: the timer, 64 bits as two words, */
#define MTIME_HI    0xffff0014u /*   low word first; whole words only */
#define MTIMECMP_LO 0xffff0018u
#define MTIMECMP_HI 0xffff001cu
#define SCREEN_BASE 0xffff8000u /* 32 x 32 pixels, one 0x00RRGGBB word each */
#define SCREEN_SIZE 0x00001000u /* 32 * 32 * 4 bytes */

#define MAX_TEXT (DATA_BASE - TEXT_BASE) /* 64 KiB of code at most */
#define MAX_DATA (STACK_TOP - DATA_BASE) /* 384 KiB of data at most */

/*
 * Part 19: the CSRs (RISC-V Privileged spec, machine mode), by number. The
 * top two bits of a number are 11 for a read-only CSR (mhartid).
 */
#define CSR_MSTATUS   0x300u
#define CSR_MISA      0x301u
#define CSR_MIE       0x304u
#define CSR_MTVEC     0x305u
#define CSR_MSCRATCH  0x340u
#define CSR_MEPC      0x341u
#define CSR_MCAUSE    0x342u
#define CSR_MTVAL     0x343u
#define CSR_MIP       0x344u
#define CSR_MCYCLE    0xb00u
#define CSR_MINSTRET  0xb02u
#define CSR_MCYCLEH   0xb80u
#define CSR_MINSTRETH 0xb82u
#define CSR_MHARTID   0xf14u

#define MSTATUS_MIE  (1u << 3)  /* interrupts on */
#define MSTATUS_MPIE (1u << 7)  /* MIE as it was before the trap */
#define MSTATUS_MPP  (3u << 11) /* the mode before the trap: always 3, machine mode (Part 21, -u: U or M) */
#define MIP_MSIP (1u << 3)      /* the same bits in mie (enabled) and mip (pending) */
#define MIP_MTIP (1u << 7)      /* the timer: mtime >= mtimecmp */
#define MIP_MEIP (1u << 11)     /* the keyboard (never, here) */
#define MISA_RV32IM 0x40001100u /* misa: MXL = 1 (32 bits), the letters I and M */

/* mcause: the exception codes, and the interrupt bit (the sign bit). */
#define CAUSE_MISALIGNED_FETCH 0u
#define CAUSE_FETCH_ACCESS     1u
#define CAUSE_ILLEGAL          2u
#define CAUSE_BREAKPOINT       3u
#define CAUSE_MISALIGNED_LOAD  4u
#define CAUSE_LOAD_ACCESS      5u
#define CAUSE_MISALIGNED_STORE 6u
#define CAUSE_STORE_ACCESS     7u
#define CAUSE_ECALL_U          8u  /* Part 21 */
#define CAUSE_ECALL_M          11u
#define CAUSE_INTERRUPT        0x80000000u
#define INTERRUPT_TIMER        7u /* mcause = CAUSE_INTERRUPT | 7 */

/*
 * Part 21 (kernel-project, user.c): U-mode and PMP, with ./emu -u. More
 * CSRs: the four ID registers and mstatush (every machine has them; they
 * read 0), and with U-mode mcounteren, menvcfg/menvcfgh and the PMP ones.
 */
#define CSR_MVENDORID  0xf11u
#define CSR_MARCHID    0xf12u
#define CSR_MIMPID     0xf13u
#define CSR_MCONFIGPTR 0xf15u
#define CSR_MSTATUSH   0x310u
#define CSR_MCOUNTEREN 0x306u
#define CSR_MENVCFG    0x30au
#define CSR_MENVCFGH   0x31au
#define CSR_PMPCFG0    0x3a0u /* pmpcfg0 to pmpcfg15 are 0x3a0 to 0x3af */
#define CSR_PMPADDR0   0x3b0u /* pmpaddr0 to pmpaddr63 are 0x3b0 to 0x3ef */

#define PRIV_U 0u               /* the privilege levels: U-mode */
#define PRIV_M 3u               /*   and M-mode */
#define MSTATUS_MPRV (1u << 17) /* loads and stores as though in MPP's mode */
#define MSTATUS_TW   (1u << 21) /* timeout wait: stored, nothing more here */
#define MISA_RV32IMU 0x40101100u /* misa with -u: the letters I, M and U */

#define PMP_ENTRIES 16          /* PMP entries 0 to 15 */
#define PMP_R  (1u << 0)        /* a config byte: R, W, X, the mode A, and L */
#define PMP_W  (1u << 1)
#define PMP_X  (1u << 2)
#define PMP_A_SHIFT 3
#define PMP_OFF   0u            /* the values of A, (cfg >> PMP_A_SHIFT) & 3 */
#define PMP_TOR   1u
#define PMP_NA4   2u
#define PMP_NAPOT 3u
#define PMP_L  (1u << 7)

/* What kind of access PMP checks. */
enum access { ACCESS_FETCH, ACCESS_LOAD, ACCESS_STORE };

/* Is the machine running, and if not, why did it stop? */
enum status {
    RUNNING, /* still going */
    DONE,    /* the PC reached the end of the text: the program finished */
    EXITED,  /* the program stored a word to EXIT (Part 17) */
    FAULT,   /* a bad fetch, instruction or memory access */
    HALTED,  /* ecall or ebreak: there is no operating system to ask */
    LIMIT    /* too many steps: probably a loop that never ends */
};

/* Everything the machine remembers, in one struct. */
typedef struct {
    uint32_t x[32];              /* the registers x0 to x31; x[0] stays 0 */
    uint32_t pc;                 /* the address of the next instruction */
    uint32_t text_end;           /* TEXT_BASE + the size of the text file */
    uint8_t ram[RAM_SIZE];       /* ram[a] is the byte at address a */
    uint8_t screen[SCREEN_SIZE]; /* the screen's bytes, little-endian words */
    enum status status;
    uint32_t exit_code;          /* the word stored to EXIT (Part 17) */
    unsigned long steps;         /* how many steps: instructions (and, in Part 19, trap entries) */
    char message[200];           /* why it stopped, in words */

    /* Part 19 (trap.c): the CSRs and the timer */
    uint32_t mstatus;            /* only MIE and MPIE are kept; MPP always reads 3
                                    (with -u, Part 21: also MPP, MPRV and TW) */
    uint32_t mie;                /* MSIE, MTIE, MEIE */
    uint32_t mtvec;              /* the trap handler's address; 0: no handler */
    uint32_t mscratch, mepc, mcause, mtval;
    uint64_t mcycle;             /* steps: instructions and trap entries */
    uint64_t minstret;           /* instructions that retired */
    uint64_t mtime, mtimecmp;    /* the timer: MTIP while mtime >= mtimecmp */

    /* Part 21 (user.c): U-mode and PMP */
    int has_user;                /* -u: the machine has U-mode and PMP */
    uint32_t priv;               /* the privilege level now: PRIV_U or PRIV_M */
    uint8_t pmpcfg[PMP_ENTRIES]; /* each entry's config byte */
    uint32_t pmpaddr[PMP_ENTRIES]; /* each entry's address, shifted right by 2 */
} Cpu;

/* load.c */
int load_image(Cpu *c, const char *text_path, const char *data_path);
void cpu_reset(Cpu *c);

/* mem.c */
uint32_t ram_word(const Cpu *c, uint32_t addr);
int fetch(Cpu *c, uint32_t *word);
int mem_load(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t *value);
int mem_store(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t value);

/* exec.c */
void stop(Cpu *c, enum status why, const char *format, ...);
void step(Cpu *c);
void run(Cpu *c, unsigned long max_steps);

/* trap.c (Part 19) */
void csr_reset(Cpu *c);
int system_op(Cpu *c, uint32_t w, uint32_t *value, uint32_t *next);
int exception(Cpu *c, uint32_t cause, uint32_t tval, const char *format, ...);
int take_interrupt(Cpu *c);
void tick(Cpu *c, int retired);
int is_timer(uint32_t addr);
int timer_load(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t *value);
int timer_store(Cpu *c, const char *name, uint32_t addr, uint32_t size, uint32_t value);
void print_csrs(const Cpu *c);

/* user.c (Part 21) */
void user_reset(Cpu *c);
int user_csr_read(const Cpu *c, uint32_t csr, uint32_t *v);
int user_csr_write(Cpu *c, uint32_t csr, uint32_t v);
int csr_allowed(const Cpu *c, uint32_t csr);
void user_trap(Cpu *c);
void user_mret(Cpu *c);
uint32_t data_priv(const Cpu *c);
uint32_t pmp_read_cfg(const Cpu *c, uint32_t n);
void pmp_write_cfg(Cpu *c, uint32_t n, uint32_t v);
void pmp_write_addr(Cpu *c, uint32_t i, uint32_t v);
int pmp_check(const Cpu *c, uint32_t addr, uint32_t size, enum access kind, uint32_t priv);

/* elf.c (Part 35) */
int load_elf(Cpu *c, const char *path, uint32_t *entry);

#endif
