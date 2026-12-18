#!/bin/sh
set -eu
umask 077
export LC_ALL=C

check()
{
  missing=0
  for utility in auditctl auditd ausearch aureport systemctl useradd groupadd usermod passwd su; do
    if ! command -v "$utility" >/dev/null 2>&1; then
      printf 'Missing dependency: %s\n' "$utility" >&2
      missing=1
    fi
  done
  printf 'Effective UID: %s\n' "$(id -u)"
  grep '^CapEff:' /proc/self/status
  [ "$missing" -eq 0 ] || return 1
  auditctl -s
}

case "${1:---check}" in
  --check) check; exit ;;
  --live) ;;
  *) printf 'Usage: %s [--check | --live]\n' "$0" >&2; exit 2 ;;
esac
[ "$(id -u)" -eq 0 ] || { printf 'Root required\n' >&2; exit 1; }
check
printf 'Run only in a disposable Debian training installation. Type LAB to continue: '
IFS= read -r consent
[ "$consent" = LAB ] || exit 1

systemctl start auditd
systemctl enable auditd
auditctl -s
auditctl -l
awk -F= '/^[[:space:]]*(log_file|log_format|num_logs|max_log_file|max_log_file_action)[[:space:]]*=/ { print }' /etc/audit/auditd.conf
if auditctl -l | grep -Eq '(^|[ =])(etc_group|etc_passwd|etc_shadow)([[:space:]]|$)'; then
  printf 'Audit keys already present; no changes made to rules\n' >&2
  exit 1
fi

work=$(mktemp -d "${TMPDIR:-/tmp}/zi-lab7.XXXXXX")
student="zi7u$$"
team="zi7g$$"
if getent passwd "$student" >/dev/null || getent group "$student" >/dev/null || getent group "$team" >/dev/null; then
  printf 'Test account or group already exists\n' >&2
  exit 1
fi
group_rule=0
passwd_rule=0
shadow_rule=0
student_created=0
team_created=0
student_group_created=0
cleanup()
{
  if [ "$shadow_rule" -eq 1 ]; then auditctl -W /etc/shadow -p w -k etc_shadow || :; fi
  if [ "$passwd_rule" -eq 1 ]; then auditctl -W /etc/passwd -p w -k etc_passwd || :; fi
  if [ "$group_rule" -eq 1 ]; then auditctl -W /etc/group -p w -k etc_group || :; fi
  if [ "$student_created" -eq 1 ]; then userdel -r "$student" || :; fi
  if [ "$student_group_created" -eq 1 ] && getent group "$student" >/dev/null; then groupdel "$student" || :; fi
  if [ "$team_created" -eq 1 ]; then groupdel "$team" || :; fi
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
auditctl -w /etc/group -p w -k etc_group
group_rule=1
auditctl -w /etc/passwd -p w -k etc_passwd
passwd_rule=1
auditctl -w /etc/shadow -p w -k etc_shadow
shadow_rule=1
auditctl -l > "$work/rules.txt"
for rule in etc_group etc_passwd etc_shadow; do
  grep -q "$rule" "$work/rules.txt"
done
start_date=$(date +%m/%d/%Y)
start_time=$(date +%H:%M:%S)
useradd -m -U -s /bin/sh "$student"
student_created=1
student_group_created=1
groupadd "$team"
team_created=1
usermod -aG "$team" "$student"
passwd "$student"
printf 'Log in as %s from a separate unprivileged terminal, then return and press Enter: ' "$student"
IFS= read -r confirmation
printf 'Verify login events and collecting audit records.\n'
sleep 3
ausearch -ts "$start_date" "$start_time" -m USER_LOGIN,USER_START -i > "$work/login.search"
grep -q "$student" "$work/login.search"
ausearch -ts "$start_date" "$start_time" -k etc_shadow --raw > "$work/shadow.raw"
ausearch -ts "$start_date" "$start_time" -k etc_shadow -i > "$work/shadow.search"
aureport -f -i --input "$work/shadow.raw" > "$work/shadow.report"
grep -q '/etc/shadow' "$work/shadow.report"
grep -Eq 'passwd' "$work/shadow.search"
printf 'WORK=%s\n' "$work"
