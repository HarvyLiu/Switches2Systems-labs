# tricky.s: the cases sort.s does not have
.text
start: li a0, 0x10
	li	t0,0XFFFF8000
  li t1, 2048          # 8 bytes: lui + addi
  la a1, table         # note: always 8 bytes
one: two:
  lw t2, -4(a1)
  call far
  beq a0,zero,one
far:
  ret
.data
  .word 1
odd: .word 2, -4
  .align 3
table: .word 0x7fffffff
end: