# link-errors.awk: the link errors in GNU ld's messages or minild's, in one
# form (make test-resolve compares them):
#   FILE.o: multiple definition of `NAME'; FIRST.o: first defined here
#   FILE.o: undefined reference to `NAME'
# ld says where in the file (":(.sdata+0x0)", or a line "FILE.o: in
# function `main':" before the message); this keeps only the object file.

function object(head,   a) {
    if (head ~ /\.o(:|$)/) { split(head, a, ":"); return a[1] }
    return fn                       # the "in function" line's file
}

{ sub(/^.*\/ld: /, ""); sub(/^minild: /, "") }

/: in function `/ { split($0, a, ":"); fn = a[1]; next }

/: multiple definition of / {
    i = index($0, ": multiple definition of ")
    name = substr($0, i + 25)
    sub(/; .*$/, "", name)
    rest = substr($0, index($0, "; ") + 2)
    split(rest, b, ":")
    print object(substr($0, 1, i - 1)) ": multiple definition of " name "; " b[1] ": first defined here"
    next
}

/: undefined reference to / {
    i = index($0, ": undefined reference to ")
    print object(substr($0, 1, i - 1)) ": undefined reference to " substr($0, i + 25)
}
