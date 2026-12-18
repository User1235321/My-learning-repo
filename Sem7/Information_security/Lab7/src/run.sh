#!/bin/sh
set -e
umask 077

auditctl -s
test "${1:-}" = --live || exit 0
test "$(id -u)" -eq 0
printf 'Выполняйте только на отдельной учебной системе. Для продолжения введите LAB: '
test "$(head -n 1)" = LAB

systemctl start auditd
systemctl enable auditd
auditctl -s
auditctl -l
grep -E '^[[:space:]]*(log_file|log_format|num_logs|max_log_file|max_log_file_action)[[:space:]]*=' /etc/audit/auditd.conf
tail -n 20 /var/log/audit/audit.log

auditctl -l | grep -Eq '(^|[ =])(etc_group|etc_passwd|etc_shadow)([[:space:]]|$)' && exit 1
getent passwd zi7student && exit 1
getent group zi7student && exit 1
getent group zi7group && exit 1
test ! -e /home/zi7student
test ! -L /home/zi7student

cd "$(mktemp -d /tmp/zi-lab7.XXXXXX)"
pwd
trap 'auditctl -W /etc/group -p w -k etc_group || :; auditctl -W /etc/passwd -p w -k etc_passwd || :; auditctl -W /etc/shadow -p w -k etc_shadow || :; userdel -r zi7student || :; groupdel zi7group || :; groupdel zi7student || :' EXIT
trap 'exit 1' HUP INT TERM
date +%m/%d/%Y > start-date.txt
date +%T > start-time.txt

auditctl -w /etc/group -p w -k etc_group
auditctl -w /etc/passwd -p w -k etc_passwd
auditctl -w /etc/shadow -p w -k etc_shadow
auditctl -l

useradd -m -U -d /home/zi7student -s /bin/sh zi7student
groupadd zi7group
usermod -aG zi7group zi7student
passwd zi7student

printf '%s\n' 'Войдите под zi7student в другом терминале, завершите сеанс и нажмите Enter.'
head -n 1 >/dev/null
sleep 3
LC_ALL=C ausearch -ts "$(cat start-date.txt)" "$(cat start-time.txt)" -m USER_LOGIN,USER_START -i > login.search
grep -q zi7student login.search

LC_ALL=C ausearch -ts "$(cat start-date.txt)" "$(cat start-time.txt)" -k etc_shadow --raw > shadow.raw
LC_ALL=C aureport -f -i --input shadow.raw > shadow.report
LC_ALL=C ausearch -ts "$(cat start-date.txt)" "$(cat start-time.txt)" -k etc_shadow -i > shadow.search
grep -q /etc/shadow shadow.report
grep -q passwd shadow.search
pwd
