set -eu
mkdir -p reg31final
cp -r pack25/{r25,suite25,r32,check.sh} reg31final/
cd reg31final
ln -sf ../Diablo-Quarter-v0.8.1-P3-R31.gba r31.gba
ln -sf ../r30.gba r24.gba
sed -i "s/r25.gba/r31.gba/g;s/9e050e3503ef837ecfab8350117bf76af907fa8b4c3b2330835508bb078e2256/$(sha256sum r31.gba |cut -c1-64)/g;s/r325/r366/g" r25/*.py suite25/*.py check.sh
sed -i 's/for i in angles/for i in angles/' check.sh
sed -i "s|0x1ffb800|0x1ffb9c0|" suite25/cases.py
head -5 check.sh | sh -e
(cd suite25 && python3 flow.py && python3 savecheck.py && python3 extra.py && python3 verify.py) >quest.log &
a=$!
(cd r25 && python3 cold.py && python3 save.py) >cold.log
(python3 r25/check.py && python3 r25/stairs.py >stairs.csv && python3 r25/expiry.py) >stairs.log &
b=$!
for i in angles campaign bridge story finish gates portal walls audit
do
  case "$i" in bridge|story) HOLDHP=1 python3 r25/$i.py ;; *) python3 r25/$i.py ;; esac
done >log
wait $a
wait $b
