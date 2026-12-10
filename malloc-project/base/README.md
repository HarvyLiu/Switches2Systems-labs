# base/

`make baseline` copies your 41.2 `myalloc.c` here, once, before you change
it (README.md in the folder above, step 2). `make test-list` and
`make score` build it as `drive-base` and count its instructions on the
same traces: your explicit list is measured against your own 41.2
allocator. `make clean` never deletes this folder.
