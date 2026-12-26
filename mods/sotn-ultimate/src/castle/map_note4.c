// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (Build C): ModMapNote's helpers, over main.exe's
// never called SsUtKeyOffV ... SsUtGetVVol (include/map_note.h
// MOD_MAP_ADDR4; build_map_note.sh checks nothing refers to them).
#include <game.h>
#include "../../include/map_note.h"
#include "../../../../build/us/mod/map_note/map_dra.h"

#define MN_CHAR ((s32(*)(u32, s32, s32, MenuContext*))MN_MENU_DRAW_CHAR)
#define MN_DRAW_MODE ((void (*)(s32, s32))MN_FUNC_800F53D4)
#define MN_ONE_MODE (*(s32*)MN_D_80137614)
#define MN_RT() (*(u8*)&MOD_DUB_STATE->textPack == MOD_TEXT_PACK_RT)
#define MN_RT8_W ((const u8*)(MOD_RT_FONT_END - MOD_RT8_CHARS))

static const RECT g_MnNoWindow = {0, 0, 0, 0};
// the familiar subtitles' band (src/servant/mod_sub.s, popup.h's): a G4,
// black at the top to 0x5F gray at the bottom, 50/50 translucent (tpage 0),
// this frame only, in the OT slot of the note's text (added after the text,
// so drawn before it)
void ModMapBand(s32 x0, s32 y0, s32 x1, s32 y1) {
    OT_TYPE* ot = &g_CurrentBuffer->ot[0x1FF];
    POLY_G4* g = &g_CurrentBuffer->polyG4[g_GpuUsage.g4];
    DR_MODE* dm = &g_CurrentBuffer->drawModes[g_GpuUsage.drawModes];

    ((u8*)&g->tag)[3] = 8;
    g->code = 0x3A; // POLY_G4, translucent
    g->r0 = g->g0 = g->b0 = g->r1 = g->g1 = g->b1 = 0;
    g->r2 = g->g2 = g->b2 = g->r3 = g->g3 = g->b3 = 0x5F;
    g->x0 = g->x2 = x0;
    g->x1 = g->x3 = x1;
    g->y0 = g->y1 = y0;
    g->y2 = g->y3 = y1;
    AddPrim(ot, g);
    g_GpuUsage.g4++;
    SetDrawMode(dm, 0, 0, 0, &g_MnNoWindow);
    AddPrim(ot, dm);
    g_GpuUsage.drawModes++;
}

// the % explored as the file select shows it ("NN.N%", _S codes '0' 0x10,
// '.' 0x0E, '%' 0x05) in m->pct: the mod's map cells counted as the
// Saturn's, 211.2% at most (mod/resident.h MOD_MAP_ROOMS, minimap.c
// ModResFileTag), then rooms * 1000 / 942
const u8* ModMapPct(ModMapRam* m) {
    s32 v = g_RoomCount < MOD_MAP_ROOMS ? g_RoomCount : MOD_MAP_ROOMS;
    u8* p = m->pct + 8;

    v = v * MOD_MAP_ROOMS_SAT / MOD_MAP_ROOMS * 1000 / 942;
    *--p = 0;
    *--p = 0xFF;
    *--p = 0x05;
    *--p = 0x10 + v % 10;
    *--p = 0x0E;
    v /= 10;
    do {
        *--p = 0x10 + v % 10;
        v /= 10;
    } while (v);
    return p;
}

// one line of _S text as DRA's MenuDrawStr draws it, but a space only moves
// the pen (its tile is not empty: a thin bar over the map); returns the pen
s32 ModMapLine(const u8* s, s32 x, s32 y, MenuContext* ctx) {
    u8 c;

    MN_ONE_MODE = 0; // (one draw mode for the line, after it: MenuDrawStr's)
    while (s[0] != 0xFF || s[1] != 0) {
        c = *s++;
        if (c == 0) {
            x += MN_RT() ? MN_RT8_W[0] : 8;
        } else {
            x += MN_CHAR(c, x, y, ctx);
        }
    }
    MN_ONE_MODE = 1;
    MN_DRAW_MODE(0x1E, ctx->otIdx + 2);
    return x;
}
