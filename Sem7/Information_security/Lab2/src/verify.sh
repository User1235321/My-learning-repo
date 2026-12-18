#!/bin/sh
set -e
umask 077

cd "$(dirname "$0")"
cd "$(mktemp -d /tmp/zi-gpg-verify.XXXXXX)"
cp "$OLDPWD/874A9D18.asc" "$OLDPWD/test/pubkey.asc" "$OLDPWD/test/open-text.txt" "$OLDPWD/test/open-text.txt.asc" "$OLDPWD/test/changed.txt" .
mkdir -m 700 gnupg
gpg --homedir "$(pwd)/gnupg" --import pubkey.asc
gpg --homedir "$(pwd)/gnupg" --verify open-text.txt.asc open-text.txt
gpg --homedir "$(pwd)/gnupg" --verify open-text.txt.asc changed.txt && exit 1
gpg --homedir "$(pwd)/gnupg" --with-colons --show-keys 874A9D18.asc | grep -q '24B39968DF98CB8509378B6ADB9729FF874A9D18'
printf '%s\n' 'Подпись и отпечаток ключа проверены.'
