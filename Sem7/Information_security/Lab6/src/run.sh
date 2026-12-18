#!/bin/sh
set -eu
umask 077
export LC_ALL=C

command -v john >/dev/null
command -v hashcat >/dev/null
work=$(mktemp -d "${TMPDIR:-/tmp}/zi-lab6.XXXXXX")
cd "$work"
if [ -n "${ROCKYOU:-}" ]; then
  case "$ROCKYOU" in
    /*) ;;
    *) printf '%s\n' 'ROCKYOU must be an absolute path' >&2; exit 1 ;;
  esac
  case "$ROCKYOU" in
    *.gz) gzip -dc "$ROCKYOU" > rockyou.txt ;;
    *) cp "$ROCKYOU" rockyou.txt ;;
  esac
elif [ -r /usr/share/wordlists/rockyou.txt ]; then
  cp /usr/share/wordlists/rockyou.txt rockyou.txt
elif [ -r /usr/share/wordlists/rockyou.txt.gz ]; then
  gzip -dc /usr/share/wordlists/rockyou.txt.gz > rockyou.txt
else
  curl -fsSL --retry 2 https://archive.kali.org/kali/pool/main/w/wordlists/wordlists_2026.2.0_all.deb -o wordlists.deb
  dpkg-deb -x wordlists.deb wordlists
  gzip -dc wordlists/usr/share/wordlists/rockyou.txt.gz > rockyou.txt
fi
printf 'Dictionary records: %s\n' "$(wc -l < rockyou.txt)"
hashcat --version

for mode in 0 1400 1700; do
  hashcat -b -m "$mode" > "benchmark-$mode.txt"
  grep -E '^(Hash.Mode|Speed\.)' "benchmark-$mode.txt"
done

printf '%s\n' 17barb1e suriken77 007potatoice > words-md5.txt
while IFS= read -r word; do
  grep -Fqx -m 1 "$word" rockyou.txt
done < words-md5.txt

printf '%s\n' sunflower watermelon notebook mountain sunshine butterfly lavender elephant strawberry blueberry chocolate pineapple autumn rainbow dolphin > pool.txt
grep -aFxf pool.txt rockyou.txt | sort -u > available.txt
shuf -n 5 available.txt > words-sha512.txt
[ "$(wc -l < words-sha512.txt)" -eq 5 ]

: > words-random.txt
while [ "$(wc -l < words-random.txt)" -lt 4 ]; do
  word=$(head -c 1024 /dev/urandom | tr -dc 'a-z' | cut -c 1-5)
  [ "${#word}" -eq 5 ] || continue
  if grep -Fqx -m 1 "$word" rockyou.txt || grep -Fqx "$word" words-random.txt || grep -Fqx "$word" words-sha512.txt; then
    continue
  fi
  printf '%s\n' "$word" >> words-random.txt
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
hashcat -O --potfile-disable --restore-disable --outfile-format=1,2 -m 0 -a 0 -o result.md5 result.md5.hashes rockyou.txt
hashcat -O --potfile-disable --restore-disable --outfile-format=1,2 -m 1700 -a 0 -o result.sha512 result.sha512.hashes rockyou.txt
hashcat -O --potfile-disable --restore-disable --outfile-format=1,2 -m 0 -a 3 -o result-random.md5 result-random.md5.hashes '?l?l?l?l?l'

for result in result.md5 result.sha512 result-random.md5; do
  sort "$result" > "$result.sorted"
  sort "$result.expected" > "$result.expected.sorted"
  cmp "$result.sorted" "$result.expected.sorted"
  printf '%s: %s matches\n' "$result" "$(wc -l < "$result")"
done
printf 'WORK=%s\n' "$work"
