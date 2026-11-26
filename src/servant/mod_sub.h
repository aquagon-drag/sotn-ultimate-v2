// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the familiars' subtitles, as the Royal
// Chapel priest's (src/st/dai/e_confessional.c ModSub*): with Subtitles on
// (MOD_SUBTITLES_ON) the Dub picks the line, the Script the font (the RT
// pack's 12 px ModRtText under Retrans, the 8x8 font's glyphs otherwise),
// over popup.h's band in gray.
//
// Every sound a familiar plays goes through ModPlaySfx: the decompiled ones
// call it (mod_sub_api.h; play_sfx.h's SERVANT_PLAY_SFX), the asm-only
// tt_005 / tt_006 read it from ModPlaySfxPtr, which their link puts in place
// of g_api.PlaySfx (mods/sotn-ultimate/config/mod_rel_syms.us.tt_00[56].txt).
// A line with a subtitle (the overlay's MOD_SUB_DATA, written by the
// subtitle generator from the transcripts):
// - an XA line, started by ProcessSfxState from its sound event entity
//   (g_CurrentEntity): that entity gets the subtitle's primitives and
//   ModSubXa as its update (DRA sets pfnUpdate only at step 0), which runs
//   the original and shows the boxes while the stream plays (step 4),
//   counting frames from its start;
// - a call-out (sound bank): a subtitle entity in a free event slot
//   (g_Entities[5..7], as CreateEventEntity) with ModSubCall as its update,
//   shown for the clip's length.
// One subtitle at a time (g_ModSubOwner); both kinds are familiar entities
// (id 0xD0-0xDF), cleared with the familiar, their primitives with them.
// Text bands: the cutscene text texture (VRAM y 0x180, tpage 0x10), as the
// priest's: a familiar's lines never play during a cutscene
// (ProcessSfxState drops them while g_CutsceneHasControl).
#include <servant.h>

#if defined(MOD_SATURN)
#include "mod_sub_punct.h"

typedef struct {
    u8 str;   // g_ModSubStr index (0xFF: no subtitle for this dub)
    u8 hold;  // call-outs: 4-frame units shown (XA: shown while it plays)
    u8 at[3]; // XA: the 4-frame unit boxes 2..4 start (0: no such box)
} ModSubDub;

typedef struct {
    s16 id;
    ModSubDub dub[3]; // PS1, PSP, JP
} ModSubLine;

#include MOD_SUB_DATA

#define MOD_SUB_BUF ((u8*)0x801E8000) // DEMO_KEY_PTR, as cutscene_mod_rt.h
#define MOD_SUB_ROW 120               // bytes a row: 240 px
#define MOD_SUB_VX 2
#define MOD_SUB_VY 0x180
#define MOD_SUB_EID 0xDE // a familiar entity id (pfnUpdate set by us)

typedef struct {
    Entity* owner; // the entity showing the subtitle
    const ModSubLine* line;
    PfnEntityUpdate xaOrig; // the sound event entity's own update
    s16 t;                  // frames since the line started
    s16 key;                // what the text bands hold (0: nothing)
    s16 w[2];               // the lines' widths (0: empty)
} ModSubState;
// .bss, no .data: the asm-built tt_005 / tt_006 link only the C file's
// .rodata, .text and .bss (their data is the asm's), .bss before the
// asm's .sbss (whose last variable splat stretched to the slot's end)
static ModSubState g_ModSub;

static s32 ModSubDubIdx(void) {
    return (MOD_STATUS_FLAGS & MOD_FLAG_PS1_DUB) ? 0 : MOD_JP_DUB_ON() ? 2 : 1;
}

// as DestroyEntity: frees the primitives, clears the entity
static void ModSubKill(Entity* e) {
    s32 i;

    if (g_ModSub.owner == e) {
        g_ModSub.owner = NULL;
    }
    if (e->flags & FLAG_HAS_PRIMS) {
        g_api.FreePrimitives(e->primIndex);
    }
    for (i = 0; i < sizeof(Entity) / 4; i++) {
        ((u32*)e)[i] = 0;
    }
}

// one line of s (up to \n, \f or the end) into text band `line`: its width
static s32 ModSubLineDraw(const char* s, s32 line, s32 rt) {
    RECT rect;
    u8 buf[72];
    u8* old;
    const char* p;
    s32 i, k, n;

    for (i = 0; i < MOD_SUB_ROW * 15; i++) {
        MOD_SUB_BUF[i] = 0;
    }
    rect.x = MOD_SUB_VX;
    rect.y = MOD_SUB_VY + line * 12;
    rect.w = MOD_SUB_ROW / 2;
    rect.h = 12;
    n = 0;
    if (rt) {
        // ModRtText: ASCII letters and spaces, Shift-JIS punctuation
        for (i = k = 0; s[i] && s[i] != '\n' && s[i] != '\f' && k < 68; i++) {
            for (p = g_ModSubPunct; *p && *p != s[i]; p++) {
            }
            if (*p) {
                buf[k++] = g_ModSubSjis[p - g_ModSubPunct] >> 8;
                buf[k++] = g_ModSubSjis[p - g_ModSubPunct];
            } else {
                buf[k++] = s[i];
            }
        }
        buf[k] = 0;
        old = *(u8**)0x8013794C; // DRA menu.c D_8013794C: ModRtText's line
        *(u8**)0x8013794C = MOD_SUB_BUF;
        n = ((s32(*)(const u8*, s32))MOD_RT_FONT_ADDR)(buf, MOD_SUB_ROW);
        *(u8**)0x8013794C = old;
    }
    LoadImage(&rect, (u_long*)(MOD_SUB_BUF + 2 * MOD_SUB_ROW));
    ((int (*)(int))0x8001290C)(0); // DrawSync (main's)
    if (n) {
        return n - 1;
    }
    // the 8x8 font (also when ModRtText lacks a glyph)
    rect.w = 2;
    rect.h = 8;
    for (i = 0; s[i] && s[i] != '\n' && s[i] != '\f'; i++) {
        if (s[i] != ' ') {
            rect.x = ((s[i] & 0xF) * 2) + 0x380;
            rect.y = ((s[i] & 0xF0) >> 1) + 0xF0;
            MoveImage(&rect, MOD_SUB_VX + i * 2, MOD_SUB_VY + line * 12 + 2);
        }
    }
    return i * 8;
}

static void ModSubQuad(Primitive* p, s32 x, s32 y, s32 w, s32 h) {
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + w;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = y + h;
}

// the text bands are drawn whole (240 px: the rest is colour 0, clear),
// so only the positions change; the band is popup.h's (black to a
// colour, 50/50), in gray
static void ModSubShow(Entity* e, s32 show) {
    Primitive* p;
    const ModSubDub* d;
    const char* s;
    s32 dub, box, key, w, y;

    if (!(e->flags & FLAG_HAS_PRIMS)) {
        return;
    }
    p = &g_PrimBuf[e->primIndex];
    dub = ModSubDubIdx();
    d = &g_ModSub.line->dub[dub];
    if (!show || g_ModSub.owner != e || !MOD_SUBTITLES_ON() ||
        d->str == 0xFF) {
        p->drawMode = p->next->drawMode = p->next->next->drawMode = DRAW_HIDE;
        return;
    }
    for (box = 0; box < 3 && d->at[box] && g_ModSub.t >= d->at[box] * 4;
         box++) {
    }
    key = box | dub << 2 |
          (*(u8*)&MOD_DUB_STATE->textPack == MOD_TEXT_PACK_RT) << 4 | 0x20;
    if (key != g_ModSub.key) {
        for (s = g_ModSubStr[d->str]; box; s++) {
            if (*s == '\f') {
                box--;
            }
        }
        g_ModSub.w[0] = ModSubLineDraw(s, 0, key & 0x10);
        while (*s && *s != '\n' && *s != '\f') {
            s++;
        }
        g_ModSub.w[1] = *s == '\n' ? ModSubLineDraw(s + 1, 1, key & 0x10) : 0;
        g_ModSub.key = key;
    }
    w = g_ModSub.w[0] > g_ModSub.w[1] ? g_ModSub.w[0] : g_ModSub.w[1];
    y = g_ModSub.w[1] ? 196 : 208;
    ModSubQuad(p, 128 - g_ModSub.w[0] / 2, y, 240, 12);
    ModSubQuad(p->next, 128 - g_ModSub.w[1] / 2, 208, 240, 12);
    ModSubQuad(p->next->next, 120 - w / 2, y - 2, w + 16, 224 - y);
    p->drawMode = DRAW_DEFAULT;
    p->next->drawMode = g_ModSub.w[1] ? DRAW_DEFAULT : DRAW_HIDE;
    p->next->next->drawMode = DRAW_TPAGE | DRAW_TRANSP;
}

// an XA line's sound event entity (ProcessSfxState: step 4 = playing)
static void ModSubXa(Entity* e) {
    g_ModSub.xaOrig(e);
    if (!e->entityId) {
        return; // destroyed (its primitives with it)
    }
    if (g_ModSub.owner == e && e->step == 4 && g_ModSub.t < 0x7FFF) {
        g_ModSub.t++;
    }
    ModSubShow(e, e->step == 4);
}

// a call-out's subtitle entity
static void ModSubCall(Entity* e) {
    if (g_ModSub.owner != e ||
        ++g_ModSub.t > g_ModSub.line->dub[ModSubDubIdx()].hold * 4) {
        ModSubKill(e);
        return;
    }
    ModSubShow(e, 1);
}

void ModPlaySfx(s32 id) {
    const ModSubLine* l;
    Entity* e;
    Primitive* p;
    s32 i;

    g_api.PlaySfx(id);
    if (!MOD_SUBTITLES_ON()) {
        return;
    }
    for (l = g_ModSubLines; l->id != id; l++) {
        if (l == g_ModSubLines + LEN(g_ModSubLines) - 1) {
            return;
        }
    }
    if (l->dub[ModSubDubIdx()].str == 0xFF) {
        return;
    }
    if (id < 0x600) {
        e = g_CurrentEntity; // the sound event entity (ProcessSfxState)
    } else {
        for (i = 5; g_Entities[i].entityId; i++) {
            if (i == 7) {
                return;
            }
        }
        e = &g_Entities[i];
        ModSubKill(e);
        e->entityId = MOD_SUB_EID;
        e->step = 1;
        e->flags = FLAG_KEEP_ALIVE_OFFCAMERA;
        e->pfnUpdate = ModSubCall;
    }
    if (!(e->flags & FLAG_HAS_PRIMS)) {
        i = g_api.AllocPrimitives(PRIM_GT4, 3);
        if (i == -1) {
            if (id >= 0x600) {
                ModSubKill(e);
            }
            return;
        }
        e->primIndex = i;
        e->flags |= FLAG_HAS_PRIMS;
        p = &g_PrimBuf[i];
        for (i = 0; i < 2; i++, p = p->next) {
            p->u0 = p->u2 = MOD_SUB_VX * 4;
            p->u1 = p->u3 = MOD_SUB_VX * 4 + 240;
            p->v0 = p->v1 = 128 + i * 12;
            p->v2 = p->v3 = 140 + i * 12;
            p->tpage = 0x10;
            p->clut = 0x1A1; // PAL_UNK_1A1: the cutscene text's
            p->priority = 0x1FE;
            p->drawMode = DRAW_HIDE;
        }
        p->type = PRIM_G4; // (as popup.h)
        p->r0 = p->g0 = p->b0 = p->r1 = p->g1 = p->b1 = 0;
        p->r2 = p->g2 = p->b2 = p->r3 = p->g3 = p->b3 = 0x5F;
        p->tpage = 0;
        p->priority = 0x1FD;
        p->drawMode = DRAW_HIDE;
    }
    if (id < 0x600 && e->pfnUpdate != ModSubXa) {
        g_ModSub.xaOrig = e->pfnUpdate;
        e->pfnUpdate = ModSubXa;
    }
    g_ModSub.owner = e;
    g_ModSub.line = l;
    g_ModSub.t = 0;
    g_ModSub.key = 0;
}

#if defined(MOD_SUB_PTR)
// tt_005 / tt_006 (asm): their g_api.PlaySfx loads read this instead
// (const: .rodata, which their link keeps)
void (*const ModPlaySfxPtr)(s32) = ModPlaySfx;
#endif
#endif
