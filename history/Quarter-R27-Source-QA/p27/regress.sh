set -eu
mkdir -p reg27
cp -r pack25/{r25,suite25,r32,check.sh} reg27/
cd reg27
ln -sf ../r27.gba r27.gba
ln -sf ../r26.gba r24.gba
sed -i "s/r25.gba/r27.gba/g;s/9e050e3503ef837ecfab8350117bf76af907fa8b4c3b2330835508bb078e2256/$(sha256sum r27.gba |cut -c1-64)/g;s/r325/r327/g" r25/*.py suite25/*.py check.sh
sed -i 's/for i in angles/for i in angles/' check.sh
sh check.sh >log
