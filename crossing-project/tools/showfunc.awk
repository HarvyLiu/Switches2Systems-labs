# showfunc.awk: print one function from a gcc .s file, without the
# assembler directives (the lines that start with a dot, such as .align).
# Labels such as .L3: stay: branches jump to them.
#
#   awk -v fn=main -f tools/showfunc.awk crossing-O2.s

$0 == fn ":" { inside = 1; print; next }
inside && $1 == ".size" && $2 == fn "," { inside = 0; next }
inside && /^[ \t]+\./ { next }
inside { print }
