#!/bin/sh
set -eu
umask 077
export LC_ALL=C
work=$(mktemp -d "${TMPDIR:-/tmp}/zi-lab6.XXXXXX")
cd "$work"
printf '%s\n' 17barb1e suriken77 007potatoice > words-md5.txt
printf '%s\n' demo-alpha demo-bravo demo-charlie demo-delta demo-echo > words-sha512.txt
cat words-md5.txt words-sha512.txt > dictionary.txt
awk 'BEGIN { for (i=0;i<32;i++) { s=""; n=i; for(j=0;j<5;j++){s=(n%2?"b":"a") s; n=int(n/2)}; print s } }' > mask.txt
shuf -n 4 mask.txt > words-random.txt
for word in $(cat words-random.txt); do
  if grep -Fxq "$word" dictionary.txt; then exit 1; fi
done

digest()
{
  printf '%s' "$2" | "$1" | awk '{print $1}'
}

prepare()
{
  alg=$1
  words=$2
  output=$3
  while IFS= read -r word; do
    printf '%s:%s\n' "$(digest "$alg" "$word")" "$word"
  done < "$words" > "$output.expected"
  cut -d: -f1 "$output.expected" > "$output.hashes"
}

prepare md5sum words-md5.txt result.md5
prepare sha512sum words-sha512.txt result.sha512
prepare md5sum words-random.txt result-random.md5

reference()
{
  alg=$1
  candidates=$2
  output=$3
  while IFS= read -r word; do
    h=$(digest "$alg" "$word")
    if grep -Fxq "$h" "$output.hashes"; then
      printf '%s:%s\n' "$h" "$word"
    fi
  done < "$candidates" > "$output"
}

if command -v hashcat >/dev/null 2>&1; then
  hashcat --version
  hashcat --potfile-disable --restore-disable --outfile-format=1,2 -m 0 -a 0 -o result.md5 result.md5.hashes dictionary.txt
  hashcat --potfile-disable --restore-disable --outfile-format=1,2 -m 1700 -a 0 -o result.sha512 result.sha512.hashes dictionary.txt
  hashcat --potfile-disable --restore-disable --outfile-format=1,2 -m 0 -a 3 -1 ab -o result-random.md5 result-random.md5.hashes '?1?1?1?1?1'
  printf 'Method: hashcat\n'
else
  reference md5sum dictionary.txt result.md5
  reference sha512sum dictionary.txt result.sha512
  reference md5sum mask.txt result-random.md5
  printf 'Method: reference comparison (hashcat not installed)\n'
fi
for result in result.md5 result.sha512 result-random.md5; do
  sort "$result" > "$result.sorted"
  sort "$result.expected" > "$result.expected.sorted"
  cmp "$result.sorted" "$result.expected.sorted"
  printf '%s: %s matches\n' "$result" "$(wc -l < "$result")"
done
printf 'WORK=%s\n' "$work"
