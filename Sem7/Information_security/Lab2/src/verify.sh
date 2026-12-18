#!/bin/sh
set -eu
umask 077
export LC_ALL=C
src=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/zi-gpg-verify.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
trap 'exit 1' HUP INT TERM
gpg_local() { gpg --batch --no-options --homedir "$work" --no-autostart "$@"; }
gpg_local --dearmor < "$src/test/pubkey.asc" > "$work/pubkey.gpg"
gpg_local --no-default-keyring --keyring "$work/pubkey.gpg" --verify "$src/test/open-text.txt.asc" "$src/test/open-text.txt"
if gpg_local --no-default-keyring --keyring "$work/pubkey.gpg" --verify "$src/test/open-text.txt.asc" "$src/test/changed.txt"; then
  exit 1
fi
gpg_local --with-colons --show-keys "$src/874A9D18.asc" > "$work/fingerprint.txt"
grep -q '24B39968DF98CB8509378B6ADB9729FF874A9D18' "$work/fingerprint.txt"
printf 'Public-key fingerprint and signature verification passed.\n'
