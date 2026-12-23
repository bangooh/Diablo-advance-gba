set -eu
echo '4050d8ae5b61af32ee4f5edd5e79863cc539989ba59a9e75cdd038f195dc41fa  QR57Info.gba'|sha256sum -c
dest=${1:-QR58Skills.gba}
convert r58/skills.png -crop 24x24 +repage -append -depth 8 gray:- | perl -0777 -pe '$_=pack("C*",map{(38,43,51,57,33)[int(0.5+$_*4/255)]}unpack("C*",$_))' > r58/icons.bin
test "$(wc -c < r58/icons.bin)" = 1728
cp QR57Info.gba "$dest"
dd if=r58/icons.bin of="$dest" bs=1 seek=$((0x6fcb38)) conv=notrunc status=none
printf 58 | dd of="$dest" bs=1 seek=$((0x45ef08)) conv=notrunc status=none
sha256sum "$dest"
