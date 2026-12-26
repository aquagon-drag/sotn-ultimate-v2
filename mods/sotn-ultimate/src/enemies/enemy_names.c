// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate resident module (high part): enemy name fixes that need no
// new text. The US PS1 release (and the PSP's, same records) swapped the
// names of records 0xE9 "Ctulhu" and 0xEC "Malachi":
// their name pointers are exchanged. Every frame of play (resident.c), one
// byte read: a text pack (include/mod/addon.h) that writes the two pointers
// puts them back as the build has them. Not while the retranslation's pack is
// applied (its own names) nor while one is being applied (tag 0); the
// first-letter check makes running it again change nothing.
#include <game.h>

extern EnemyDef g_EnemyDefs[]; // src/dra (DRA's table)
#define CH_C ('C' - 0x20)      // (the names' _S encoding)

void ModEnemyNameFix(void) {
    const char* t = g_EnemyDefs[0xE9].name;

    if ((g_ModDub.textPack & ~1) == MOD_TEXT_TAG(MOD_TEXT_PACK_PS1) &&
        (u8)t[0] == CH_C) {
        g_EnemyDefs[0xE9].name = g_EnemyDefs[0xEC].name;
        g_EnemyDefs[0xEC].name = t;
    }
}
