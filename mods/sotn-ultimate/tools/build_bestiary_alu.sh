#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# SOTN Ultimate add-on: the pause menu Bestiary's screen
# (mods/sotn-ultimate/src/pause_menu/bestiary.c) (Alucard's;
# the others': build_bestiary.sh) -> build/us/ARC_F2.BIN after theirs
# (mod/addon.h OFF_BIN_BESTIARY). Run after build_bestiary.sh --append.
#
# sysopt.c (bestiary_menu.h) reads it into the familiar's code area
# (bestiary_blob.h MOD_BEST_ADDR) when the Bestiary opens: linked there
# against DRA's symbols, header first, no .bss, at most MOD_BEST_ALU_SIZE bytes.
# Run after DRA's final link (build_disc.sh checks the addresses again).
set -euo pipefail
cd "$(dirname "$0")/../../.."
OUT=build/us/mod/bestiary_alu
mkdir -p "$OUT"
H=mods/sotn-ultimate/include/mod/addon.h
ARCH=mods/sotn-ultimate/include/mod/alucard_menu.h
OTHER=$(grep -hoE "#define MOD_BEST_SIZE 0x[0-9A-Fa-f]+" mods/sotn-ultimate/src/bestiary/bestiary.h | awk '{print $3}')
B=mods/sotn-ultimate/src/pause_menu/bestiary_blob.h
num() { grep -hoE "#define $1 0x[0-9A-Fa-f]+" "$2" | awk '{print $3}'; }
ADDR=$(num MOD_BEST_ADDR $B)
MAGIC=$(num MOD_BEST_MAGIC $B)
SIZE=$(num MOD_BEST_ALU_SIZE $H)
LEN=$(num MOD_ARC_F_LEN $ARCH)
CMSIZE=$((24576 + OTHER)) # (build_charmenu.sh's g_Pix[1..3], build_bestiary.sh's screen)
if [ "$((ADDR))" -ne "$(($(num MOD_BEST_OVL_ADDR $H)))" ]; then
    echo "FAIL bestiary_alu: MOD_BEST_ADDR is not game_mod.h's MOD_BEST_OVL_ADDR"; exit 1
fi
# LIB.BIN's chunks (the screen's description reads, demo-key loads too) must
# not use MOD_BEST_OVL or MOD_CHARMENU_OVL as their index
LIBOFF=$(grep -hoE "#define ST_LIB_BIN_OFF 0x[0-9A-Fa-f]+" include/lba_us.h | awk '{print $3}')
LIBLEN=$(grep -hoE "#define ST_LIB_BIN_LEN 0x[0-9A-Fa-f]+" include/lba_us.h | awk '{print $3}')
DEMO=$(num OFF_BIN_DEMOKEY include/lba_us.h)
lo=$(( (LIBOFF - DEMO) >> 2 )); hi=$(( (LIBOFF - DEMO + (LIBLEN + 0x7FF) / 0x800) >> 2 ))
for o in $(($(num MOD_BEST_OVL $H))) 126; do
    if [ "$o" -ge "$lo" ] && [ "$o" -le "$hi" ]; then
        echo "FAIL bestiary_alu: LIB.BIN's chunk indices $lo..$hi include $o"; exit 1
    fi
done

# the description tables in LIB.BIN: their addresses in the built stlib.elf
lib_sym() {
    mipsel-linux-gnu-nm build/us/stlib.elf | awk -v s="$1" '$3==s{print "0x"$1}' | head -1
}
BEST_DEFS=""
for p in BEST_LIB_DESC:D_us_80180FB4 BEST_LIB_DESC_S:g_ModLibDesc \
    BEST_LIB_DESC_P:g_ModLibDescPsp BEST_LIB_RT:g_ModLibRtDesc \
    BEST_LIB_RT_S:g_ModLibRtDescSat; do
    a=$(lib_sym "${p#*:}")
    case "${p%%:*}" in BEST_LIB_RT*) a=${a:-0} ;; esac
    if [ -z "$a" ]; then
        echo "FAIL bestiary_alu: ${p#*:} not in build/us/stlib.elf"; exit 1
    fi
    BEST_DEFS="$BEST_DEFS -D${p%%:*}=${a}u"
done
BEST_RT_W=$(cd mods/sotn-ultimate/tools && python3 -c "import text_rt as t; print(t.rt8_width(t.to_s('Bestiary')) if t.rt8_on() else 64)")
BEST_DEFS="$BEST_DEFS -DBEST_RT_W=$BEST_RT_W"

python3 mods/sotn-ultimate/tools/gen_best_desc.py "$OUT"
VERSION=us mipsel-linux-gnu-cpp $BEST_DEFS -I"$OUT" -Iinclude -Iinclude/psxsdk -Isrc/dra -lang-c \
    -undef -Wall -fno-builtin -Dmips -D__GNUC__=2 -D__OPTIMIZE__ -D__mips__ -D__mips \
    -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C \
    -DLANGUAGE_C -DNO_LOGS -DHACKS -DUSE_INCLUDE_ASM -D_internal_version_us -DSOTN_STR \
    mods/sotn-ultimate/src/pause_menu/bestiary.c | tools/sotn_str/target/release/sotn_str process --sjis |
    bin/cc1-psx-26 -G0 -w -funsigned-char -fpeephole -ffunction-cse \
        -fpcc-struct-return -fcommon -fverbose-asm -msoft-float -g -quiet \
        -mcpu=3000 -fgnu-linker -mgas -gcoff -O2 |
    bin/cmaspsx 2.34 |
    mipsel-linux-gnu-as -Iinclude -march=r3000 -mtune=r3000 -no-pad-sections \
        -O1 -G0 -o "$OUT/bestiary.o"

: > "$OUT/syms.txt"
for s in $(mipsel-linux-gnu-nm -u "$OUT/bestiary.o" | awk '{print $2}'); do
    a=$(mipsel-linux-gnu-nm build/us/dra.elf | awk -v s="$s" '$3==s{print $1}')
    if [ -z "$a" ]; then
        a=$(awk -v s="$s" '$1==s{sub(/;/,"",$3); sub(/^0x/,"",$3); print $3}' config/symbols.us.txt)
    fi
    if [ -z "$a" ] || [ "$(echo "$a" | wc -l)" != 1 ]; then
        echo "FAIL bestiary_alu: $s not in dra.elf (or not once)"; exit 1
    fi
    echo "$s = 0x$a;" >> "$OUT/syms.txt"
done
cat > "$OUT/bestiary.ld" <<LD
SECTIONS {
    . = $ADDR;
    .text $ADDR : SUBALIGN(4) { *(.text) }
    .rodata : { *(.rodata*) *(.rdata) }
    .data : { *(.data) *(.sdata) }
    .bss : { *(.bss) *(.sbss) *(COMMON) }
    /DISCARD/ : { *(.reginfo) *(.pdr) *(.mdebug*) *(.comment) *(.gnu*) *(.MIPS*) }
}
LD
mipsel-linux-gnu-ld -nostdlib --no-check-sections -Map "$OUT/bestiary.map" \
    -T "$OUT/bestiary.ld" -T config/undefined_syms.us.txt -T "$OUT/syms.txt" \
    -o "$OUT/bestiary.elf" "$OUT/bestiary.o"
sz=$(mipsel-linux-gnu-objdump -h "$OUT/bestiary.elf" | awk '$2==".bss"{print $3}')
if [ -n "$sz" ] && [ $((16#$sz)) -ne 0 ]; then
    echo "FAIL bestiary_alu: .bss is not empty (initialise its statics)"; exit 1
fi
mipsel-linux-gnu-objcopy -O binary -j .text -j .rodata -j .data "$OUT/bestiary.elf" "$OUT/bestiary.bin"
size=$(stat -c %s "$OUT/bestiary.bin")
if [ "$(od -An -tx4 -N4 "$OUT/bestiary.bin" | tr -d ' ')" != "$(printf %08x $MAGIC)" ]; then
    echo "FAIL bestiary_alu: the header is not first"; exit 1
fi
if [ "$size" -gt "$((SIZE))" ]; then
    echo "FAIL bestiary_alu: $size bytes, $((size - SIZE)) over MOD_BEST_ALU_SIZE"; exit 1
fi
if [ "$(stat -c %s build/us/ARC_F2.BIN)" -ne $((LEN + CMSIZE)) ]; then
    echo "FAIL bestiary_alu: build/us/ARC_F2.BIN is not MOD_ARC_F_LEN + charmenu + their bestiary long (run build_sysopt.sh, build_charmenu.sh, build_bestiary.sh --append first)"; exit 1
fi
cat "$OUT/bestiary.bin" >> build/us/ARC_F2.BIN
truncate -s $((LEN + CMSIZE + SIZE)) build/us/ARC_F2.BIN
echo "bestiary_alu: $size bytes at $ADDR, $((SIZE - size)) free"
