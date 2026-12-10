#!/usr/bin/env bash
# make test: is the secret word in answer.txt? (Compared by its SHA-256
# hash, so reading this file does not give the word away.)
if [ ! -f answer.txt ]; then
  echo "FAIL  answer.txt: not found. Finish the hunt, then write the secret word into answer.txt."
  exit 1
fi
word=$(tr -d ' \r\n' < answer.txt | tr 'A-Z' 'a-z')
if [ "$(printf '%s' "$word" | sha256sum | cut -d' ' -f1)" = "c5220b3c4266890f047190c18dc4243e0dac079d43ca8065899c4f9f3cf124ef" ]; then
  echo "PASS  answer.txt holds the secret word. Well done!"
else
  echo "FAIL  answer.txt holds \"$word\", which is not the secret word."
  exit 1
fi
