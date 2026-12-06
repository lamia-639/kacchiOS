#!/bin/sh
# Builds kacchiOS as a 32-bit Linux program for testing without QEMU.
# The kernel sources in src/ are used unchanged; only the hardware layer
# (arch.h, arch.c, serial.c, boot.S) is replaced by the files in this folder:
#   PIT timer interrupt -> SIGALRM every 10 ms
#   EFLAGS.IF            -> EFLAGS.ID bit (user code cannot change IF)
#   COM1 serial port     -> stdin / stdout
# Usage:  ./build.sh && ./build/kacchi_host          (type commands)
#         python3 feed.py "test all"                 (scripted)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../.." && pwd)
B=$HERE/build
rm -rf "$B" && mkdir -p "$B"
cp "$SRC"/*.c "$SRC"/*.h "$SRC"/ctxsw.S "$B"/
rm "$B"/arch.c
cp "$HERE"/arch.h "$HERE"/serial.c "$HERE"/host_arch.c "$B"/
cd "$B"
CF="-m32 -ffreestanding -O2 -Wall -Wextra -nostdinc -fno-builtin -fno-stack-protector -fno-pic -fno-pie -I. -g"
for f in *.c; do gcc $CF -c "$f" -o "${f%.c}.o"; done
as --32 ctxsw.S -o ctxsw.o
gcc -m32 -nostdlib -static -no-pie -o kacchi_host *.o
echo "built $B/kacchi_host"
