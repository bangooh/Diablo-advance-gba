set -eu
sed 's@#define ROWS .*@#include "info_font.h"\n#define ROWS info_font_rows@' font.c >native.c
sed 's/font.c/native.c/' check.c >nativecheck.c
gcc -O2 nativecheck.c -o checker
./checker
