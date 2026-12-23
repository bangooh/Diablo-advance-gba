set -e
export ZIG_GLOBAL_CACHE_DIR=/tmp/quarter-zig-cache ZIG_LOCAL_CACHE_DIR=/tmp/quarter-zig-local
../.build-venv/bin/python -m ziglang cc -target arm-freestanding-eabi -mcpu=arm7tdmi -c fix.s -o fix.o
../.build-venv/bin/python -m ziglang objcopy -O binary -j .text fix.o fix.bin
