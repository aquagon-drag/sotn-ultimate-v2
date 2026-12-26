// SPDX-License-Identifier: AGPL-3.0-or-later
// Links into: the resident module's code in the language area (tools/
// build_resident.sh LANGF).
//
// SOTN Ultimate add-on: Script = Retrans, a cutscene's typed character with
// the retranslation's 12 px font (src/st/cutscene_mod_rt.h, which describes
// it; until v1.6 every overlay with dialogue had its own copy). Each byte is
// added to the line, and the whole line drawn again into a RAM strip (192 px,
// 4 bpp) that is loaded into the line's band of the text texture at (x, y).
#include <game.h>

#define CUT_BUF ((u8*)0x801E8000) // DEMO_KEY_PTR: idle in cutscenes
#define CUT_ROW 96
#define CUT_MAX 80
extern u32* D_8013794C; // DRA menu.c: ModRtText's line
int DrawSync(int mode);

static u8 g_RtCutLine[CUT_MAX + 4] = {0};
static s32 g_RtCutLen = 0;

void ModRtCut(u32 ch, s32 start, s32 x, s32 y) {
    RECT rect;
    u32* old;
    s32 i;

    if (start) {
        g_RtCutLen = 0;
        for (i = 0; i < LEN(g_RtCutLine); i++) {
            g_RtCutLine[i] = 0;
        }
    }
    if (g_RtCutLen < CUT_MAX) {
        g_RtCutLine[g_RtCutLen++] = ch;
    }
    for (i = 0; i < CUT_ROW * 15; i++) {
        CUT_BUF[i] = 0;
    }
    old = D_8013794C;
    D_8013794C = (u32*)CUT_BUF;
    if (((s32(*)(const u8*, s32))MOD_RT_FONT_ADDR)(g_RtCutLine, CUT_ROW)) {
        rect.x = x;
        rect.y = y;
        rect.w = CUT_ROW / 2;
        rect.h = 12;
        LoadImage(&rect, (u_long*)(CUT_BUF + 2 * CUT_ROW));
        DrawSync(0); // the strip is cleared for the next byte
    }
    D_8013794C = old;
}
