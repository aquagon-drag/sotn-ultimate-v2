// SPDX-License-Identifier: AGPL-3.0-or-later
// Links into: the resident module (mods/sotn-ultimate/tools/build_resident.sh).
//
// (Upstream's menu text by dub is not here: DRA's names and descriptions
// follow the Script, by the add-on's text packs, include/mod/addon.h.)
#include <game.h>

// A down-right arrow for the descriptions (the JP dub's wolf dash relic,
// 2026-12-10): they're drawn with the BIOS kanji font (DRA
// func_80106A28 asks Krom2RawAdd for each character), which has no
// diagonal arrows. Its glyph, in the BIOS arrows' style (1 px line, a two-arm
// head), is given for SJIS 0x81AD (unassigned: the BIOS has nothing there).
// main.exe's Krom2RawAdd stub (li t2, 0xB0; jr t2; li t1, 0x51), which only
// func_80106A28 calls, jumps here; all else goes on to the BIOS as before.
// In memory only (the PT-BR disc hooks the same stub for its own glyphs)
#define MOD_GLYPH_DIAG 0x81AD
#define KROM2RAWADD ((volatile u32*)0x80015218)
#define FLUSH_CACHE ((void (*)(void))0x800192CC)
static const u8 g_ModGlyphDiag[30] __attribute__((aligned(4))) = {
    0x00, 0x00, 0x40, 0x00, 0x20, 0x00, 0x10, 0x00, 0x08, 0x00,
    0x04, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00, 0x80, 0x00, 0x44,
    0x00, 0x24, 0x00, 0x14, 0x00, 0x0C, 0x00, 0x7C, 0x00, 0x00};
// the stub's own BIOS call (B0h function 51h)
void* ModKromBios(s32 ch);
__asm__(".pushsection .text\n.align 2\n.set push\n.set noreorder\n.globl "
        "ModKromBios\nModKromBios:\n"
        "li $t2, 0xB0\n"
        "jr $t2\n"
        "li $t1, 0x51\n"
        ".set pop\n.popsection\n");
static void* ModKrom(s32 ch) {
    if (ch == MOD_GLYPH_DIAG) {
        return (void*)g_ModGlyphDiag;
    }
    return ModKromBios(ch);
}

void ModKromHook(void) {
#if !defined(MOD_PTBR)
    u32 j = 0x08000000 | (((u32)ModKrom >> 2) & 0x03FFFFFF);

    if (KROM2RAWADD[0] != j) {
        KROM2RAWADD[0] = j;
        KROM2RAWADD[1] = 0; // (the jump's delay slot)
        FLUSH_CACHE();
    }
#endif
}
