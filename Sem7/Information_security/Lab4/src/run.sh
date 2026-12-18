#!/bin/sh
set -eu
umask 077
export LC_ALL=C
work=$(mktemp -d "${TMPDIR:-/tmp}/zi-lab4.XXXXXX")
private=$(mktemp -d "${TMPDIR:-/tmp}/zi-pki.XXXXXX")
trap 'rm -rf -- "$private"' EXIT
trap 'exit 1' HUP INT TERM
host=${ZI_HOST:-$(hostname).example.invalid}
email=${ZI_EMAIL:-student@example.invalid}
case "$host" in
  ''|*[!a-zA-Z0-9.-]*) printf 'Invalid hostname\n' >&2; exit 1 ;;
esac
case "$email" in
  ''|*[!a-zA-Z0-9@._+-]*) printf 'Invalid email\n' >&2; exit 1 ;;
esac
name=${host%%.*}
openssl rand -hex 32 > "$private/secret"
printf 'OpenSSL: учебное сообщение.\n' > "$work/open-text.txt"
openssl enc -aes-256-cbc -pbkdf2 -iter 100000 -salt -pass "file:$private/secret" -in "$work/open-text.txt" -out "$work/first.enc"
openssl enc -aes-256-cbc -pbkdf2 -iter 100000 -salt -pass "file:$private/secret" -in "$work/open-text.txt" -out "$work/second.enc"
if cmp -s "$work/first.enc" "$work/second.enc"; then
  printf 'Ciphertexts are identical\n' >&2
  exit 1
fi
openssl enc -d -aes-256-cbc -pbkdf2 -iter 100000 -pass "file:$private/secret" -in "$work/first.enc" -out "$work/decrypted.txt"
cmp "$work/open-text.txt" "$work/decrypted.txt"
openssl req -new -newkey rsa:4096 -noenc -subj "/CN=$host/emailAddress=$email" -addext "subjectAltName=DNS:$host" -keyout "$private/host.key" -out "$work/$name.csr" 2> "$work/host-generation.log"
openssl req -in "$work/$name.csr" -verify -noout
openssl req -new -x509 -newkey rsa:4096 -passout "file:$private/secret" -subj "/CN=Infsec Course CA/emailAddress=$email" -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' -days 3654 -keyout "$private/ca.key" -out "$work/ca.crt" 2> "$work/ca-generation.log"
grep -q 'BEGIN ENCRYPTED PRIVATE KEY' "$private/ca.key"
cat > "$private/ext.cnf" <<EOF
basicConstraints=critical,CA:FALSE
keyUsage=critical,digitalSignature,keyEncipherment
extendedKeyUsage=serverAuth
subjectAltName=DNS:$host
EOF
openssl x509 -req -in "$work/$name.csr" -CA "$work/ca.crt" -CAkey "$private/ca.key" -passin "file:$private/secret" -CAcreateserial -days 365 -sha256 -extfile "$private/ext.cnf" -out "$work/$name.crt"
openssl verify -check_ss_sig -CAfile "$work/ca.crt" "$work/ca.crt"
openssl verify -purpose sslserver -verify_hostname "$host" -CAfile "$work/ca.crt" "$work/$name.crt"
if openssl verify -CAfile "$work/ca.crt" -verify_hostname wrong.example.invalid "$work/$name.crt" > "$work/negative.txt" 2>&1; then
  printf 'Incorrect hostname was accepted\n' >&2
  exit 1
fi
openssl req -in "$work/$name.csr" -noout -subject
openssl x509 -in "$work/ca.crt" -noout -subject -issuer -dates
openssl x509 -in "$work/$name.crt" -noout -subject -issuer -dates
printf 'WORK=%s\n' "$work"
