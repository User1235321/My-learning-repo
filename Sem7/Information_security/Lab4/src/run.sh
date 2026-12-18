#!/bin/sh
set -e
umask 077

cd "$(mktemp -d /tmp/zi-lab4.XXXXXX)"
pwd
openssl rand -hex 32 > secret
printf 'OpenSSL: учебное сообщение.\n' > open-text.txt

openssl enc -aes-256-cbc -pbkdf2 -iter 100000 -salt -pass file:secret -in open-text.txt -out first.enc
openssl enc -aes-256-cbc -pbkdf2 -iter 100000 -salt -pass file:secret -in open-text.txt -out second.enc
cmp -s first.enc second.enc && exit 1
openssl enc -d -aes-256-cbc -pbkdf2 -iter 100000 -pass file:secret -in first.enc -out decrypted.txt
cmp open-text.txt decrypted.txt

openssl req -new -newkey rsa:4096 -noenc -subj "/CN=$(hostname).spbstu.ru/emailAddress=rebdev.pa@edu.spbstu.ru" -addext "subjectAltName=DNS:$(hostname).spbstu.ru" -keyout host.key -out "$(hostname).csr"
openssl req -in "$(hostname).csr" -verify -noout
openssl req -new -x509 -newkey rsa:4096 -subj '/CN=Infsec Course CA/emailAddress=rebdev.pa@edu.spbstu.ru' -addext 'basicConstraints=critical,CA:TRUE' -addext 'keyUsage=critical,keyCertSign,cRLSign' -days 3654 -keyout ca.key -out ca.crt
grep -q 'BEGIN ENCRYPTED PRIVATE KEY' ca.key

printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature,keyEncipherment\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:%s.spbstu.ru\n' "$(hostname)" > ext.cnf
openssl x509 -req -in "$(hostname).csr" -CA ca.crt -CAkey ca.key -CAcreateserial -days 365 -sha256 -extfile ext.cnf -out "$(hostname).crt"
openssl verify -check_ss_sig -CAfile ca.crt ca.crt
openssl verify -purpose sslserver -verify_hostname "$(hostname).spbstu.ru" -CAfile ca.crt "$(hostname).crt"
openssl verify -CAfile ca.crt -verify_hostname wrong.example.invalid "$(hostname).crt" && exit 1
openssl req -in "$(hostname).csr" -noout -subject
openssl x509 -in ca.crt -noout -subject -issuer -dates
openssl x509 -in "$(hostname).crt" -noout -subject -issuer -dates

rm -f secret host.key ca.key
pwd
