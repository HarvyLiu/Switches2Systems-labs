# sort: the Part 8 project, Watch It Sort (asm-project, checkpoint 3), as one
# program: insertion sort of 16 numbers, drawing the list as amber bars on
# the screen before the first pass and after every pass. This is the
# chapter's reference solution (tests/widgets/asm-project.test.ts), copied
# here so emu-devices-project can ship it as an image for learners who did
# not finish Part 8.
# covers: devices
# title: the Part 8 sort, Watch It Sort
_start:
  la a0, list
  li a1, 16
  li a2, 0x00ffaa00
  call sort_show
  j end

# sort_show(a0 = address of the list, a1 = n, a2 = color)
# Like sort, but call draw_all(list, n, color) once
# before the first pass and again after every pass.
sort_show:
  addi sp, sp, -32
  sw ra, 28(sp)
  sw s0, 24(sp)
  sw s1, 20(sp)
  sw s2, 16(sp)
  sw s3, 12(sp)
  mv s0, a0
  mv s1, a1
  mv s3, a2
  call draw_all
  li s2, 1
show_loop:
  bge s2, s1, show_done
  mv a0, s0
  mv a1, s2
  call insert
  mv a0, s0
  mv a1, s1
  mv a2, s3
  call draw_all
  addi s2, s2, 1
  j show_loop
show_done:
  lw ra, 28(sp)
  lw s0, 24(sp)
  lw s1, 20(sp)
  lw s2, 16(sp)
  lw s3, 12(sp)
  addi sp, sp, 32
  ret

# insert(a0 = address of the list, a1 = i): slide item i left into place
insert:
  slli t0, a1, 2
  add t0, a0, t0
  lw t1, 0(t0)
ins_loop:
  beq t0, a0, ins_done
  lw t2, -4(t0)
  ble t2, t1, ins_done
  sw t2, 0(t0)
  addi t0, t0, -4
  j ins_loop
ins_done:
  sw t1, 0(t0)
  ret

# sort(a0 = address of the list, a1 = n): checkpoint 1 (not called here)
sort:
  addi sp, sp, -16
  sw ra, 12(sp)
  sw s0, 8(sp)
  sw s1, 4(sp)
  sw s2, 0(sp)
  mv s0, a0
  mv s1, a1
  li s2, 1
sort_loop:
  bge s2, s1, sort_done
  mv a0, s0
  mv a1, s2
  call insert
  addi s2, s2, 1
  j sort_loop
sort_done:
  lw ra, 12(sp)
  lw s0, 8(sp)
  lw s1, 4(sp)
  lw s2, 0(sp)
  addi sp, sp, 16
  ret

# draw_bar(a0 = row, a1 = length, a2 = color): one row of the screen
draw_bar:
  li t0, 0xffff8000
  slli t1, a0, 7
  add t0, t0, t1
  li t2, 0
  li t3, 32
bar_loop:
  bge t2, t3, bar_done
  mv t4, a2
  blt t2, a1, bar_paint
  li t4, 0
bar_paint:
  sw t4, 0(t0)
  addi t0, t0, 4
  addi t2, t2, 1
  j bar_loop
bar_done:
  ret

# draw_all(a0 = address of the list, a1 = n, a2 = color): one bar per item
draw_all:
  addi sp, sp, -32
  sw ra, 28(sp)
  sw s0, 24(sp)
  sw s1, 20(sp)
  sw s2, 16(sp)
  sw s3, 12(sp)
  mv s0, a0
  mv s1, a1
  mv s3, a2
  li s2, 0
all_loop:
  bge s2, s1, all_done
  mv a0, s2
  slli t0, s2, 2
  add t0, s0, t0
  lw a1, 0(t0)
  mv a2, s3
  call draw_bar
  addi s2, s2, 1
  j all_loop
all_done:
  lw ra, 28(sp)
  lw s0, 24(sp)
  lw s1, 20(sp)
  lw s2, 16(sp)
  lw s3, 12(sp)
  addi sp, sp, 32
  ret

end:

.data
list: .word 23, 7, 30, 12, 3, 18, 27, 9, 15, 1, 21, 5, 29, 11, 25, 17
# The sorted list is 1, 3, 5, 7, 9, 11, 12, 15, 17, 18, 21, 23, 25, 27, 29, 30:
# row y has a bar as long as item y.
# pixel: 0, 0 = 0x00ffaa00
# pixel: 1, 0 = 0
# pixel: 29, 15 = 0x00ffaa00
# pixel: 30, 15 = 0
# pixel: 0, 16 = 0
# expect: sp = 0x00080000
