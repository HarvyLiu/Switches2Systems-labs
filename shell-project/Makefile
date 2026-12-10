# Makefile for the shell project.
#
#   make         build ./mysh (your shell) and the two demos, ./mycd and ./showenv
#   make test    build ./mysh_san (mysh with AddressSanitizer and UBSan) and
#                run the checker, check/run.sh, on it
#   make clean   remove everything make built
#
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides the POSIX
# names (struct sigaction, getline, ...). This line asks for them.

CC      := gcc
CFLAGS  := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O0
# Sanitizer build for the checker: without -fno-sanitize-recover, a UBSan
# error would let the shell go on. Leak checks are off in the test: exit
# ends the shell with its line buffer still allocated, which is fine.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

all: mysh mycd showenv

mysh: mysh.c
	$(CC) $(CFLAGS) -o $@ mysh.c

mysh_san: mysh.c
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ mysh.c

mycd: mycd.c
	$(CC) $(CFLAGS) -o $@ mycd.c

showenv: showenv.c
	$(CC) $(CFLAGS) -o $@ showenv.c

test: mysh_san
	MYSH=./mysh_san ASAN_OPTIONS=detect_leaks=0 bash check/run.sh

clean:
	rm -f mysh mysh_san mycd showenv

.PHONY: all test clean
