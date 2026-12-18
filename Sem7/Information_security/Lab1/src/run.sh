#!/bin/sh
set -e

cd "$(dirname "$0")"
cd "$(mktemp -d /tmp/zi-lab1.XXXXXX)"
cp "$OLDPWD/opentext.txt" .
pwd

zip -q -P ne archive2.zip opentext.txt
zip -q -P net archive3.zip opentext.txt
zip -q -P netl archive4.zip opentext.txt
zip -q -P netla archive5.zip opentext.txt
zip -q -P netlab archive6.zip opentext.txt

unzip -p -P ne archive2.zip opentext.txt | cmp - opentext.txt
unzip -p -P net archive3.zip opentext.txt | cmp - opentext.txt
unzip -p -P netl archive4.zip opentext.txt | cmp - opentext.txt
unzip -p -P netla archive5.zip opentext.txt | cmp - opentext.txt
unzip -p -P netlab archive6.zip opentext.txt | cmp - opentext.txt
unzip -tq -P invalid archive3.zip && exit 1

bash -c 'time timeout 120s fcrackzip -vul 2-2 -c a archive2.zip'
bash -c 'time timeout 120s fcrackzip -vul 2-2 -c a archive2.zip'
bash -c 'time timeout 120s fcrackzip -vul 2-2 -c a archive2.zip'

bash -c 'time timeout 120s fcrackzip -vul 3-3 -c a archive3.zip'
bash -c 'time timeout 120s fcrackzip -vul 3-3 -c a archive3.zip'
bash -c 'time timeout 120s fcrackzip -vul 3-3 -c a archive3.zip'

bash -c 'time timeout 120s fcrackzip -vul 4-4 -c a archive4.zip'
bash -c 'time timeout 120s fcrackzip -vul 4-4 -c a archive4.zip'
bash -c 'time timeout 120s fcrackzip -vul 4-4 -c a archive4.zip'

bash -c 'time timeout 120s fcrackzip -vul 5-5 -c a archive5.zip'
bash -c 'time timeout 120s fcrackzip -vul 5-5 -c a archive5.zip'
bash -c 'time timeout 120s fcrackzip -vul 5-5 -c a archive5.zip'

bash -c 'time timeout 120s fcrackzip -vul 6-6 -c a archive6.zip' &&
bash -c 'time timeout 120s fcrackzip -vul 6-6 -c a archive6.zip' &&
bash -c 'time timeout 120s fcrackzip -vul 6-6 -c a archive6.zip' || test "$?" -eq 124

bash -c 'time timeout 120s fcrackzip -vul 4-4 archive4.zip' || test "$?" -eq 124

printf '%s\n' 'Рассчитайте среднее время, скорость перебора 26^K/T и оценку времени для K=7 и K=8.'
