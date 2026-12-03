// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (Build C): the Select map's names, into main.exe's
// RAM (include/map_note.h ModMapRam): called by SEL at every game start
// (2C048_mod_player_select.h ModMapNames) with its name lists. Per Script
// and stage id the name of the stage's area (boss stages: their area's,
// g_MnArea from DRA's stage table, build/us/mod/map_names.h): PS1 = SEL's
// D_80180128 with g_MnExtra (Clock Tower, Castle Center, their reverse
// ones), PSP = the same but Abandoned Mine's (g_MnPsp), Retrans = the
// patched disc's (SEL's MOD_SEL_RT_PLACES) where it has one, else PS1's;
// the warp rooms' areas; the menu context ModMapNote draws with.
// Lives over main.exe's SsUtKeyOn / SsUtKeyOff (never called: no jal,
// pointer or lui / addiu to them in any built file; build_map_note.sh
// checks), built with the map code by tools/build_map_note.sh.
#include <game.h>
#include "../../include/map_note.h"
#include "../../../../build/us/mod/map_names.h"

typedef struct {
    const u8* line1;
    const u8* line2;
} MnStageName; // (SEL's StageName)

static u8* MnPut(u8* p, const u8** ps);
static u16 MnName(ModMapRam* m, u8** pp, const u8* s);

void ModMapFill(const void* names, const u8* r) {
    const MnStageName* list = names;
    ModMapRam* m = MOD_MAP;
    u16 ps1[MOD_MAP_STAGES];
    u16 rt[MOD_MAP_STAGES];
    u8 tmp[64];
    const u16* rtOff = (const u16*)(r + 4);
    s32 hasRt = *(const u32*)r == MOD_SEL_RT_PLACES_MAGIC;
    const u8* s;
    u8* p = m->pool;
    u8* q;
    u16 psp;
    s32 i, a;

    for (i = 0; i < MOD_MAP_STAGES; i++) {
        // (SEL's two lines are separate strings: joined in tmp)
        s = list[i].line1;
        q = MnPut(tmp, &s);
        s = list[i].line2;
        MnPut(q, &s);
        ps1[i] = MnName(m, &p, tmp);
        rt[i] = 0;
        if (hasRt && rtOff[i]) {
            rt[i] = MnName(m, &p, r + rtOff[i]);
        }
    }
    s = g_MnExtra;
    for (i = 0; i < MOD_MN_EXTRAS; i++) {
        ps1[g_MnExtraSt[i]] = MnName(m, &p, s);
        MnPut(tmp, &s);
        MnPut(tmp, &s);
    }
    psp = MnName(m, &p, g_MnPsp);
    for (i = 0; i < MOD_MAP_STAGES; i++) {
        a = g_MnArea[i];
        m->tab[0][i] = ps1[a];
        m->tab[1][i] = a == STAGE_CHI ? psp : ps1[a];
        m->tab[2][i] = rt[a] ? rt[a] : ps1[a];
    }
    for (i = 0; i < 6; i++) {
        m->warpArea[i] = g_MnWarpArea[i];
    }
    m->ctx.cursorX = m->ctx.cursorY = 0;
    m->ctx.cursorW = m->ctx.w = m->ctx.unk1.w = 0x100;
    m->ctx.cursorH = m->ctx.h = m->ctx.unk1.h = 0xF0;
    m->ctx.unk1.x = m->ctx.unk1.y = 0;
    m->ctx.unk14 = m->ctx.unk16 = m->ctx.unk1A = 0;
    m->ctx.unk1C = m->ctx.unk1D = 0;
    m->ctx.otIdx = 0x1FD; // (its sprites at 0x1FF: over the map's 0x1FE)
    m->other = 0;
    m->frames = 0;
    m->magic = MOD_MAP_MAGIC;
}

static u8* MnPut(u8* p, const u8** ps) {
    const u8* s = *ps;
    u8 c;
    u8 prev = 0;

    while (true) {
        c = *s++;
        *p++ = c;
        if (prev == 0xFF && c == 0) {
            break;
        }
        prev = c;
    }
    *ps = s;
    return p;
}

// the two lines at s into the pool: their offset (0: an empty name)
static u16 MnName(ModMapRam* m, u8** pp, const u8* s) {
    u16 off;

    if (s[0] == 0xFF && s[1] == 0 && s[2] == 0xFF && s[3] == 0) {
        return 0;
    }
    off = *pp - (u8*)m;
    *pp = MnPut(*pp, &s);
    *pp = MnPut(*pp, &s);
    return off;
}

