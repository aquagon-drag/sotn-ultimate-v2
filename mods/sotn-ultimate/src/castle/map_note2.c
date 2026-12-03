// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (Build C): the Select map's note, bottom left (the
// top lines are overscan, the HUD stays there): the area's name by Script on
// its one or two lines (a warp room: the area it stands in, warpRoom from
// the warp stage), then the % explored (the file select's: rooms * 1000 /
// 942), in DRA's menu font (the RT 8 px font while the RT pack is applied;
// ModMapLine),
// over the familiar subtitles' band (ModMapBand, map_note3.c).
// Called by ModMapFrame (map_note.c); lives in FntOpen's room
// (include/map_note.h), built with it by tools/build_map_note.sh.
#include <game.h>
#include "../../include/map_note.h"
#include "../../../../build/us/mod/map_note/map_dra.h"

#define MN_COLOR (*(s32*)MN_D_8013784C)
#define MN_X 12
#define MN_BOTTOM 216 // the last line's y + 10

void ModMapNote(ModMapRam* m) {
    s32 st = g_StageId;
    s32 area = -1;
    s32 color = MN_COLOR;
    s32 x, w, y, i, n;
    const u8* line[3];
    const u8* str;

    if (g_pads[0].tapped & PAD_TRIANGLE) { // hide / show the note
        m->hidden ^= 1;
    }
    if (m->hidden) {
        return;
    }
    if (st < MOD_MAP_STAGES) {
        area = st;
        if ((st & ~STAGE_INVERTEDCASTLE_FLAG) == STAGE_WRP && m->warpRoom &&
            m->warpRoom <= 6) {
            area = m->warpArea[m->warpRoom - 1] |
                   (st & STAGE_INVERTEDCASTLE_FLAG);
        }
    }
    n = 0;
    if (area >= 0) {
        i = MOD_SCRIPT_RETRANS() ? 2 : MOD_SCRIPT_PSP() ? 1 : 0;
        if (m->tab[i][area]) {
            str = (const u8*)m + m->tab[i][area];
            line[n++] = str;
            while (str[0] != 0xFF || str[1] != 0) {
                str++;
            }
            str += 2;
            if (str[0] != 0xFF || str[1] != 0) {
                line[n++] = str;
            }
        }
    }
    line[n++] = ModMapPct(m);
    MN_COLOR = 0;
    y = MN_BOTTOM - 10 * n;
    w = 0;
    for (i = 0; i < n; i++) {
        x = ModMapLine(line[i], MN_X, y + 10 * i, &m->ctx);
        if (x > w) {
            w = x;
        }
    }
    // (after the text: drawn before it, under it)
    ModMapBand(MN_X - 8, y - 4, w + 8, 222);
    MN_COLOR = color;
}
