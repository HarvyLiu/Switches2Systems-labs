# lines.s: lines the tokenizer must split right (make test-tokens).
_start:
loop: addi t0, t0, -1
  li a2, 0x00ffaa00
  lw t2, -4(t0)
	addi	sp,sp,-32
  sw ra,28(sp)
  jalr x0, 0(x1)
  li a0, 0XFFFF8000     # 0X with a capital X
  li a1, -0x10
  la t1, .L4
.L4: .LBB0_1: ret
  beq a0,zero,.L4       # a comment: with a colon and (parentheses)
msg: .string "Hi, #1:\n"
  .string "say \"hi\" twice"
  .word 1, -2, 4294967295, -2147483648, 007
  .byte 0x80,0x7f
  call far_away_label_with_digits_123
x9:x10 :
