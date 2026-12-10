# pseudo.s: one of each pseudo-instruction the course's assembler takes,
# and li with values on both sides of each edge.
    .text
    .globl _start
_start:
    li   a0, 5            # small
    li   a0, 2047         # 12-bit edge, positive
    li   a0, -2048        # 12-bit edge, negative
    li   a0, 2048         # just past the edge
    li   a0, 0x12345000   # low 12 bits are 0
    li   a0, 0x12345678
    li   a0, 0x12345fff   # low 12 bits are negative as a signed number
    li   a0, -5           # negative small
    li   a0, -4096        # negative, low 12 bits are 0
    li   a0, -2049        # negative, just past the edge
    li   a0, 0x80000000
    li   a0, 0xffff8000   # the screen's address (sort.s)
    li   a0, 0x7ffff800
    la   a0, var
    call func
    j    func
    j    far
    jr   a1
    ret
    mv   a0, a1
    not  a0, a1
    neg  a0, a1
    seqz a0, a1
    snez a0, a1
    beqz a0, _start
    bnez a0, _start
    bgt  a0, a1, _start
    ble  a0, a1, _start
    bgtu a0, a1, _start
    bleu a0, a1, _start
    nop
far:
func:
    ret
    .data
var: .word 42
