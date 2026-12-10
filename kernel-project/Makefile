# Makefile for the Part 21 project: a two-task kernel on your emulator.
#
# The kernel (start.s, trap.s, kernel.c, console.c, mem.c) and up to three
# tasks are cross-compiled for 32-bit RISC-V with the course's pinned
# compiler, linked with link.ld into one program, and turned into the two
# image files your emulator loads (build/NAME.text.bin, build/NAME.data.bin).
# Each task is linked into its own slot (kernel.h draws the layout).
#
#   make                 build every program into build/
#   make run             build/tasks (tasks 1 to 3: user1.c, user2.c, bad.c)
#                        on your emulator, with -u (U-mode and PMP)
#                        (another program: make run PROG=hello)
#   make dump            objdump -d and nm -n of build/tasks.elf (PROG=...)
#
#   make test-user       checkpoint 1: the first task runs in U-mode, shut in by PMP
#   make test-syscall    checkpoint 2: system calls, and the kernel checks buffers
#   make test-tasks      checkpoint 3: tasks take turns, round robin on the timer
#   make test            all three
#   make clean
#
# Your emulator: the tests call
#   $(EMU) -u -r -n STEPS NAME.text.bin NAME.data.bin
# so it needs the Part 21 stage of labs/emu (user.c, the -u flag). Say where
# it is with make test EMU=path, or put a line such as
#   EMU = ../emu/emu
# into a file called config.mk next to this Makefile.

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
NM      := $(CROSS)nm

EMU      ?= ../emu/emu
EMU_DEPS ?=
PROG     ?= tasks
-include config.mk
.DEFAULT_GOAL := all

# This lab's own flags: RV32IM plus Zicsr, the CSR instructions (csrr,
# csrw, ...) the kernel uses. labs/bare-metal's programs need no CSRs and
# keep -march=rv32im.
ARCH       := -march=rv32im_zicsr -mabi=ilp32
CFLAGS     := $(ARCH) -O2 -g -std=c17 -Wall -Wextra -ffreestanding
# A task may only run code in its own slot, so gcc must not turn its loops
# into calls to the kernel's memset or memcpy (mem.c).
USER_FLAGS := -fno-tree-loop-distribute-patterns
LDFLAGS    := $(ARCH) -nostdlib -T link.ld
LDLIBS     := -lgcc

# The programs, and the tasks in each, in slots 1, 2, 3.
PROGRAMS := tasks hog hello probe-user probe-code probe-kernel probe-next probe-console
TASKS_tasks         := user1 user2 bad
TASKS_hog           := hog user2
TASKS_hello         := hello
TASKS_probe-user    := probe-user
TASKS_probe-code    := probe-code
TASKS_probe-kernel  := probe-kernel
TASKS_probe-next    := probe-next
TASKS_probe-console := probe-console

KOBJS  := build/start.o build/trap.o build/kernel.o build/console.o build/mem.o
UNAMES := user1 user2 bad hog hello probe-user probe-code probe-kernel probe-next probe-console
IMAGES := $(foreach p,$(PROGRAMS),build/$(p).text.bin build/$(p).data.bin)

vpath %.c . tests

all: $(IMAGES)

build:
	mkdir -p build

build/%.o: %.s | build
	$(CC) $(ARCH) -c $< -o $@

$(filter %kernel.o %console.o %mem.o,$(KOBJS)): build/%.o: %.c kernel.h layout.h | build
	$(CC) $(CFLAGS) -c $< -o $@

$(UNAMES:%=build/%.o): build/%.o: %.c ulib.h layout.h | build
	$(CC) $(CFLAGS) $(USER_FLAGS) -c $< -o $@

# A task in slot N: every section renamed, .text to .tN.text and so on, so
# link.ld puts it in slot N.
build/%.t1.o: build/%.o
	$(OBJCOPY) --prefix-alloc-sections=.t1 $< $@
build/%.t2.o: build/%.o
	$(OBJCOPY) --prefix-alloc-sections=.t2 $< $@
build/%.t3.o: build/%.o
	$(OBJCOPY) --prefix-alloc-sections=.t3 $< $@

# The program's task objects: build/user1.t1.o build/user2.t2.o ...
slots = $(join $(TASKS_$(1):%=build/%.t),$(addsuffix .o,$(wordlist 1,$(words $(TASKS_$(1))),1 2 3)))

define PROGRAM
build/$(1).elf: $(KOBJS) $(call slots,$(1)) link.ld
	$$(CC) $$(LDFLAGS) -Wl,-Map=build/$(1).map $(KOBJS) $(call slots,$(1)) $$(LDLIBS) -o $$@
endef
$(foreach p,$(PROGRAMS),$(eval $(call PROGRAM,$(p))))

# The image files: the code (the kernel's and each slot's), and the data
# (the kernel's constants and variables, and each task's memory slot).
build/%.text.bin: build/%.elf
	$(OBJCOPY) -O binary -j .text -j .task1 -j .task2 -j .task3 $< $@

build/%.data.bin: build/%.elf
	$(OBJCOPY) -O binary -j .rodata -j .data -j .mem1 -j .mem2 -j .mem3 $< $@

run: build/$(PROG).text.bin build/$(PROG).data.bin $(EMU_DEPS)
	@echo "$(EMU) -u build/$(PROG).text.bin build/$(PROG).data.bin"
	@$(EMU) -u build/$(PROG).text.bin build/$(PROG).data.bin; \
	  echo "exit status: $$?"

dump: build/$(PROG).elf
	$(OBJDUMP) -d $<
	$(NM) -n $<

TEST = EMU='$(EMU)' bash tests/check.sh

test-user: $(IMAGES) $(EMU_DEPS)
	@$(TEST) user

test-syscall: $(IMAGES) $(EMU_DEPS)
	@$(TEST) syscall

test-tasks: $(IMAGES) $(EMU_DEPS)
	@$(TEST) tasks

test: $(IMAGES) $(EMU_DEPS)
	@$(TEST) user syscall tasks

clean:
	rm -rf build $(EXTRA_CLEAN)

.PHONY: all run dump test test-user test-syscall test-tasks clean
.SECONDARY:
