// SPDX-License-Identifier: AGPL-3.0-or-later
// Links into: the resident module (mods/sotn-ultimate/tools/build_resident.sh),
// its high part.
//
// SOTN Ultimate add-on: a row of the pause menu's Spells screen (DRA's
// MenuSpellsDraw, src/dra/menu.c): the button combo and the MP cost. The parts
// go one after another at the characters' advances: 8 px each with the US font,
// so the places are retail's; Script = Retrans has the retranslation's
// proportional font (rt_font8.c), whose narrower letters then leave no gaps.
// Also here: the Bestiary and Quit rows of the main box, for exit.c
#include <game.h>
#include "../../../../src/dra/dra.h"

s32 MenuDrawStr(const char* str, s32 x, s32 y, MenuContext* ctx); // (the pen)
extern const char* g_MenuStr[];
extern u8 g_ChButtons[];
extern u8 g_ChButtons2[];

#define ROW_X 176

void ModSpellRow(MenuContext* ctx, s32 spell, s32 y) {
    SpellDef* def = &g_SpellDefs[spell];
    u8 t[12];
    s32 n = 0;
    s32 k, b, len;

    if (spell != SPELL_WING_SMASH) {
        // the combo's length: its control codes (the red up-arrow of two
        // spells, the terminator) take no room
        for (len = -1, k = 0; def->combo[k]; k++) {
            len++;
        }
        if (spell == SPELL_TETRA_SPIRIT || spell == SPELL_SWORD_BROTHERS) {
            len -= 2;
        }
        MenuDrawStr(def->combo, ROW_X, y, ctx);
        t[n++] = CH('+');
        for (k = 0; k < 2; k++) {
            b = g_Settings.buttonConfig[k];
            t[n++] = g_ChButtons[b];
            if (b >= 4) {
                t[n++] = g_ChButtons2[b - 4];
            }
            if (!k) {
                t[n++] = CH('o');
                t[n++] = CH('r');
            }
        }
        t[n++] = 0xFF;
        t[n] = 0;
        MenuDrawStr(t, ROW_X + len * 8, y, ctx);
    } else {
        // "?+" combo "+?"
        t[0] = CH('?');
        t[1] = CH('+');
        t[2] = 0xFF;
        t[3] = 0;
        MenuDrawStr(t, ROW_X, y, ctx);
        for (len = -1, k = 0; def->combo[k]; k++) {
            len++;
        }
        MenuDrawStr(def->combo, ROW_X + 16, y, ctx);
        t[0] = CH('+');
        t[1] = CH('?');
        MenuDrawStr(t, ROW_X + 16 + len * 8, y, ctx);
    }
    // the cost right after "MP" (a space before one digit)
    b = def->mpUsage;
    t[0] = b >= 10 ? CH('0') + b / 10 : CH(' ');
    t[1] = CH('0') + b % 10;
    t[2] = 0xFF;
    t[3] = 0;
    MenuDrawStr(t, MenuDrawStr(g_MenuStr[13], 292, y, ctx), y, ctx);
}

// a row of the main box (76 px), centred by its width in the font it is drawn
// with (the RT font room's last MOD_RT8_CHARS bytes: that font's advances)
void ModRowCentred(const char* str, s32 x, s32 y, MenuContext* ctx) {
    const u8* s = (const u8*)str;
    const u8* w = (const u8*)(MOD_RT_FONT_END - MOD_RT8_CHARS);
    s32 rt = *(u8*)&g_ModDub.textPack == MOD_TEXT_PACK_RT;
    s32 n = 76;

    for (; *s != 0xFF; s++) {
        n -= rt && *s < MOD_RT8_CHARS ? w[*s] : 8;
    }
    MenuDrawStr(str, x + n / 2, y, ctx);
}
