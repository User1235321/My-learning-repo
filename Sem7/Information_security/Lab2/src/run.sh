#!/bin/sh
set -eu
umask 077
export LC_ALL=C
src=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/zi-lab2.XXXXXX")
export GNUPGHOME=$(mktemp -d "${TMPDIR:-/tmp}/zi-gpg.XXXXXX")
trap 'gpgconf --kill gpg-agent >/dev/null 2>&1 || :; rm -rf -- "$GNUPGHOME"' EXIT
trap 'exit 1' HUP INT TERM
email=${ZI_EMAIL:-student@example.invalid}
pass="$GNUPGHOME/passphrase"
openssl rand -hex 32 > "$pass"
gpg_batch() { gpg --batch --yes --pinentry-mode loopback --passphrase-file "$pass" "$@"; }
gpg_batch --quick-generate-key "Pavel Rebdev <$email>" rsa3072 cert,sign 2y
own=$(gpg --batch --with-colons --list-secret-keys | awk -F: '$1=="fpr" {print $10; exit}')
gpg_batch --quick-add-key "$own" rsa3072 encrypt 2y
gpg --batch --armor --output "$work/pubkey.asc" --export "$own"
gpg --batch --import "$src/874A9D18.asc"
teacher=24B39968DF98CB8509378B6ADB9729FF874A9D18
actual=$(gpg --batch --with-colons --fingerprint "$teacher" | awk -F: '$1=="fpr" {print $10; exit}')
[ "$actual" = "$teacher" ]
gpg --batch --with-colons --list-keys "$teacher" > "$work/before.txt"
gpg_batch --local-user "$own" --quick-lsign-key "$teacher"
gpg --batch --with-colons --list-keys "$teacher" > "$work/after.txt"
[ "$(awk -F: '$1=="pub"{print $2; exit}' "$work/after.txt")" = f ]
printf 'Файл для проведения операции шифрования.\nСтудент группы № 5130904/30108\nФИО: Ребдев Павел Александрович\nДата заполнения: %s\n' "$(TZ=Europe/Moscow date +%d.%m.%Y)" > "$work/open-text.txt"
gpg --batch --armor --recipient "$teacher" --output "$work/close-text.asc" --encrypt "$work/open-text.txt"
gpg_batch --local-user "$own" --armor --output "$work/open-text.txt.asc" --detach-sign "$work/open-text.txt"
gpg --batch --verify "$work/open-text.txt.asc" "$work/open-text.txt" 2> "$work/verify.txt"
cp "$work/open-text.txt" "$work/changed.txt"
printf 'Изменение\n' >> "$work/changed.txt"
if gpg --batch --verify "$work/open-text.txt.asc" "$work/changed.txt" > "$work/negative.txt" 2>&1; then
  printf 'Modified document passed verification\n' >&2
  exit 1
fi
gpg --batch --armor --recipient "$own" --output "$work/self.asc" --encrypt "$work/open-text.txt"
gpg_batch --output "$work/decrypted.txt" --decrypt "$work/self.asc"
cmp "$work/open-text.txt" "$work/decrypted.txt"
printf 'WORK=%s\nFINGERPRINT=%s\n' "$work" "$own"
