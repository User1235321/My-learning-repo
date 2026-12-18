#!/bin/sh
set -eu

export LC_ALL=C
for utility in zip unzip fcrackzip bash timeout awk cmp grep mktemp; do
  command -v "$utility" >/dev/null || {
    printf 'Missing dependency: %s\n' "$utility" >&2
    exit 1
  }
done

src=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/zi-lab1.XXXXXX")
printf 'Working directory: %s\n' "$work" >&2
cd "$work"
cp "$src/opentext.txt" .

password()
{
  case "$1" in
    2) printf '%s' ne ;;
    3) printf '%s' net ;;
    4) printf '%s' netl ;;
    5) printf '%s' netla ;;
    6) printf '%s' netlab ;;
    *) return 1 ;;
  esac
}

for length in 2 3 4 5 6; do
  archive="archive${length}.zip"
  expected=$(password "$length")
  zip -q -P "$expected" "$archive" opentext.txt
  unzip -P "$expected" -p "$archive" opentext.txt > extracted.txt
  cmp opentext.txt extracted.txt
done

if unzip -P invalid -tq archive3.zip >/dev/null 2>&1; then
  printf 'Incorrect password was accepted\n' >&2
  exit 1
fi

printf 'Correct passwords: 5/5 byte-identical; wrong password: rejected\n' >&2
printf 'mode,length,repeat,status,real_ms\n' > measurements.csv

measure()
{
  mode=$1
  length=$2
  repeat=$3
  expected=$(password "$length")
  log="${mode}-${length}-${repeat}.log"
  timing="${mode}-${length}-${repeat}.time"
  set -- fcrackzip -vul "${length}-${length}"
  if [ "$mode" = lowercase ]; then
    set -- "$@" -c a
  fi
  set -- "$@" "archive${length}.zip"

  if bash -c 'timing=$1; log=$2; shift 2; TIMEFORMAT=%3R; { time timeout 120s "$@" >"$log" 2>&1; } 2>"$timing"' bash "$timing" "$log" "$@"; then
    if ! grep -Fxq "PASSWORD FOUND!!!!: pw == $expected" "$log"; then
      printf 'Unexpected result: %s\n' "$log" >&2
      return 1
    fi
    status=ok
  else
    result=$?
    if [ "$result" -ne 124 ]; then
      printf 'Measurement failed (%s): %s\n' "$result" "$log" >&2
      return 1
    fi
    status=timeout
  fi

  ms=$(awk 'NF == 1 && $1 ~ /^[0-9]+\.[0-9]+$/ {printf "%.0f", $1 * 1000}' "$timing")
  [ -n "$ms" ] && [ "$ms" -gt 0 ] || {
    printf 'Invalid elapsed time: %s\n' "$timing" >&2
    return 1
  }
  printf '%s,%s,%s,%s,%s\n' "$mode" "$length" "$repeat" "$status" "$ms" >> measurements.csv
  printf '%s length=%s repeat=%s: %s (%s ms)\n' "$mode" "$length" "$repeat" "$status" "$ms" >&2
  [ "$status" = ok ] || return 124
}

for length in 2 3 4 5 6; do
  for repeat in 1 2 3; do
    if measure lowercase "$length" "$repeat"; then
      :
    else
      result=$?
      if [ "$length" -eq 6 ] && [ "$result" -eq 124 ]; then
        break
      fi
      exit "$result"
    fi
  done
done

if measure default 4 1; then
  :
else
  result=$?
  [ "$result" -eq 124 ] || exit "$result"
fi

awk -F, '
  NR > 1 && $1 == "lowercase" && $4 == "ok" {
    count[$2]++;
    sum[$2] += $5;
  }
  END {
    for (k = 2; k <= 6; k++) {
      if (count[k] == 3) {
        reference = k;
        mean[k] = sum[k] / 3;
        speed[k] = 26 ^ k / mean[k];
      }
    }
    if (reference < 5) {
      exit 1;
    }
    print "length,source,mean_ms,estimated_candidates_per_ms";
    for (k = 2; k <= 8; k++) {
      if (count[k] == 3) {
        printf "%d,measured,%.3f,%.6f\n", k, mean[k], speed[k];
      } else {
        printf "%d,estimated,%.3f,%.6f\n", k, 26 ^ k / speed[reference], speed[reference];
      }
    }
  }
' measurements.csv > summary.csv

cat measurements.csv
printf '\n'
cat summary.csv
