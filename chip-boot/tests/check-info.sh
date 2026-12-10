#!/bin/sh
# tests/check-info.sh: step 4. Reads an image with esptool and with
# ./imginfo (your image.c) and compares what both say: the file size, the
# entry point, the number of segments, each segment's length, load address
# and header offset, and the checksum. esptool's [DRAM,...] after a
# segment, its version line, its image version and its hash line are left
# out. make test runs it on watchdog.bin.
#
#   sh tests/check-info.sh watchdog.bin
img=${1:-watchdog.bin}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT

keep='^(File size|Entry point|[0-9]+ segments|Segment [0-9]+:|Checksum:)'
if ! esptool --chip esp32c3 image_info "$img" > "$tmp/esptool.txt" 2>&1; then
  echo "FAIL  image_info: esptool --chip esp32c3 image_info $img did not work: $(tail -1 "$tmp/esptool.txt")"
  exit 1
fi
if ! ./imginfo "$img" > "$tmp/imginfo.txt" 2>&1; then
  echo "FAIL  image_info: ./imginfo $img did not work: $(head -1 "$tmp/imginfo.txt")"
  exit 1
fi
sed 's/ \[[^]]*\]$//' "$tmp/esptool.txt" | grep -E "$keep" > "$tmp/a.txt"
grep -E "$keep" "$tmp/imginfo.txt" > "$tmp/b.txt"

if cmp -s "$tmp/a.txt" "$tmp/b.txt"; then
  echo "PASS  image_info: ./imginfo $img says what esptool image_info says ($(grep segments "$tmp/a.txt"), $(grep Checksum "$tmp/a.txt"))"
  exit 0
fi
# The first line where they differ.
i=1
while :; do
  a=$(sed -n "${i}p" "$tmp/a.txt"); b=$(sed -n "${i}p" "$tmp/b.txt")
  if [ "$a" != "$b" ]; then
    echo "FAIL  image_info: esptool image_info $img says \"${a:-nothing}\"; ./imginfo says \"${b:-nothing}\""
    exit 1
  fi
  i=$((i + 1))
done
