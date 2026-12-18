#!/bin/sh
set -e
umask 077

cd "$(mktemp -d /tmp/zi-lab6.XXXXXX)"
pwd
dpkg-query -W john hashcat

curl -fsSL --retry 2 https://archive.kali.org/kali/pool/main/w/wordlists/wordlists_2026.2.0_all.deb -o wordlists.deb
dpkg-deb -x wordlists.deb wordlists
gzip -dc wordlists/usr/share/wordlists/rockyou.txt.gz > rockyou.txt
wc -l rockyou.txt

hashcat -b -m 0
hashcat -b -m 1400
hashcat -b -m 1700

grep -aFx -m 1 17barb1e rockyou.txt
grep -aFx -m 1 suriken77 rockyou.txt
grep -aFx -m 1 007potatoice rockyou.txt

printf '%s' 17barb1e | md5sum | cut -d ' ' -f1 > hashes.md5
printf '%s' suriken77 | md5sum | cut -d ' ' -f1 >> hashes.md5
printf '%s' 007potatoice | md5sum | cut -d ' ' -f1 >> hashes.md5
hashcat -O --potfile-disable --restore-disable --outfile-format=1,2 -m 0 -a 0 -o result.md5 hashes.md5 rockyou.txt

printf '%s\n' sunflower watermelon notebook mountain sunshine butterfly lavender elephant strawberry blueberry chocolate pineapple autumn rainbow dolphin > pool.txt
grep -aFxf pool.txt rockyou.txt | sort -u | shuf -n 5 > words-sha512.txt
test "$(wc -l < words-sha512.txt)" -eq 5

printf '%s' "$(sed -n '1p' words-sha512.txt)" | sha512sum | cut -d ' ' -f1 > hashes.sha512
printf '%s' "$(sed -n '2p' words-sha512.txt)" | sha512sum | cut -d ' ' -f1 >> hashes.sha512
printf '%s' "$(sed -n '3p' words-sha512.txt)" | sha512sum | cut -d ' ' -f1 >> hashes.sha512
printf '%s' "$(sed -n '4p' words-sha512.txt)" | sha512sum | cut -d ' ' -f1 >> hashes.sha512
printf '%s' "$(sed -n '5p' words-sha512.txt)" | sha512sum | cut -d ' ' -f1 >> hashes.sha512
hashcat -O --potfile-disable --restore-disable --outfile-format=1,2 -m 1700 -a 0 -o result.sha512 hashes.sha512 rockyou.txt

printf '%s\n' "$(head -c 1024 /dev/urandom | tr -dc 'a-z' | head -c 20)" | fold -w 5 > words-random.txt
test "$(grep -cE '^[a-z]{5}$' words-random.txt)" -eq 4
test "$(sort -u words-random.txt | wc -l)" -eq 4
grep -aFxf words-random.txt rockyou.txt && exit 1
grep -Fxf words-random.txt words-sha512.txt && exit 1

printf '%s' "$(sed -n '1p' words-random.txt)" | md5sum | cut -d ' ' -f1 > random-hashes.md5
printf '%s' "$(sed -n '2p' words-random.txt)" | md5sum | cut -d ' ' -f1 >> random-hashes.md5
printf '%s' "$(sed -n '3p' words-random.txt)" | md5sum | cut -d ' ' -f1 >> random-hashes.md5
printf '%s' "$(sed -n '4p' words-random.txt)" | md5sum | cut -d ' ' -f1 >> random-hashes.md5
hashcat -O --potfile-disable --restore-disable --outfile-format=1,2 -m 0 -a 3 -o result-random.md5 random-hashes.md5 '?l?l?l?l?l'

test "$(wc -l < result.md5)" -eq 3
test "$(wc -l < result.sha512)" -eq 5
test "$(wc -l < result-random.md5)" -eq 4
wc -l result.md5 result.sha512 result-random.md5
pwd
