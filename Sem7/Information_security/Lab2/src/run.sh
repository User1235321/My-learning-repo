#!/bin/sh
set -e
umask 077

cd "$(dirname "$0")"
cd "$(mktemp -d /tmp/zi-lab2.XXXXXX)"
cp "$OLDPWD/874A9D18.asc" .
mkdir -m 700 gnupg
pwd

gpg --homedir "$(pwd)/gnupg" --pinentry-mode loopback --quick-generate-key 'Pavel Rebdev <rebdev.pa@edu.spbstu.ru>' rsa3072 cert,sign 2y
gpg --homedir "$(pwd)/gnupg" --with-colons --list-secret-keys | grep '^fpr:' | head -n 1 | cut -d: -f10 > fingerprint.txt
gpg --homedir "$(pwd)/gnupg" --pinentry-mode loopback --quick-add-key "$(cat fingerprint.txt)" rsa3072 encrypt 2y
gpg --homedir "$(pwd)/gnupg" --list-keys
gpg --homedir "$(pwd)/gnupg" --armor --output pubkey.asc --export "$(cat fingerprint.txt)"

gpg --homedir "$(pwd)/gnupg" --import 874A9D18.asc
gpg --homedir "$(pwd)/gnupg" --with-colons --fingerprint 24B39968DF98CB8509378B6ADB9729FF874A9D18 | grep -q '24B39968DF98CB8509378B6ADB9729FF874A9D18'
gpg --homedir "$(pwd)/gnupg" --list-keys
gpg --homedir "$(pwd)/gnupg" --pinentry-mode loopback --local-user "$(cat fingerprint.txt)" --quick-lsign-key 24B39968DF98CB8509378B6ADB9729FF874A9D18
gpg --homedir "$(pwd)/gnupg" --list-keys

printf 'Файл для проведения операции шифрования.\nСтудент группы № 5130904/30108\nФИО: Ребдев Павел Александрович\nДата заполнения: %s\n' "$(date +%d.%m.%Y)" > open-text.txt
gpg --homedir "$(pwd)/gnupg" --armor --recipient 24B39968DF98CB8509378B6ADB9729FF874A9D18 --output close-text.asc --encrypt open-text.txt
gpg --homedir "$(pwd)/gnupg" --pinentry-mode loopback --local-user "$(cat fingerprint.txt)" --armor --output open-text.txt.asc --detach-sign open-text.txt
gpg --homedir "$(pwd)/gnupg" --verify open-text.txt.asc open-text.txt

cp open-text.txt changed.txt
printf 'Изменение\n' >> changed.txt
gpg --homedir "$(pwd)/gnupg" --verify open-text.txt.asc changed.txt && exit 1

gpg --homedir "$(pwd)/gnupg" --armor --recipient "$(cat fingerprint.txt)" --output self.asc --encrypt open-text.txt
gpg --homedir "$(pwd)/gnupg" --pinentry-mode loopback --output decrypted.txt --decrypt self.asc
cmp open-text.txt decrypted.txt
pwd
