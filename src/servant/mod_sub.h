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
    s16 str;   // g_ModSubStr index (-1: no subtitle for this dub)
    s16 hold;  // call-outs: frames shown (XA: 0, shown while the stream plays)
    u16 at[3]; // XA: the frame boxes 2..4 start (0: no such box)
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

// in .data: in the asm-built tt_005 / tt_006 the linker puts .bss after
// the asm's last variable, which splat stretched to the slot's end (the
// strip truncates the overlay at 0xA000, where the weapon overlays start)
#define MOD_SUB_DATA_SECTION __attribute__((section(".data")))
static Entity* g_ModSubOwner MOD_SUB_DATA_SECTION;
static const ModSubLine* g_ModSubLine MOD_SUB_DATA_SECTION;
static PfnEntityUpdate g_ModSubXaOrig MOD_SUB_DATA_SECTION;
static s16 g_ModSubT MOD_SUB_DATA_SECTION;
static s16 g_ModSubKey MOD_SUB_DATA_SECTION;
static s16 g_ModSubW[2] MOD_SUB_DATA_SECTION;

static s32 ModSubDubIdx(void) {
    return (MOD_STATUS_FLAGS & MOD_FLAG_PS1_DUB) ? 0 : MOD_JP_DUB_ON() ? 2 : 1;
}

// as DestroyEntity: frees the primitives, clears the entity
static void ModSubKill(Entity* e) {
    s32 i;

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
    RECT src;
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
    for (i = 0; s[i] && s[i] != '\n' && s[i] != '\f'; i++) {
        if (s[i] != ' ') {
            src.x = ((s[i] & 0xF) * 2) + 0x380;
            src.y = ((s[i] & 0xF0) >> 1) + 0xF0;
            src.w = 2;
            src.h = 8;
            MoveImage(&src, MOD_SUB_VX + i * 2, rect.y + 2);
        }
    }
    return i * 8;
}

static void ModSubShow(Entity* e, s32 show) {
    Primitive* prim;
    const ModSubDub* d;
    const char* s;
    s32 dub, box, rt, line, w, y, key;

    if (!(e->flags & FLAG_HAS_PRIMS)) {
        return;
    }
    prim = &g_PrimBuf[e->primIndex];
    dub = ModSubDubIdx();
    d = &g_ModSubLine->dub[dub];
    show = show && g_ModSubOwner == e && MOD_SUBTITLES_ON() && d->str >= 0;
    if (show) {
        for (box = 0; box < 3 && d->at[box] && g_ModSubT >= d->at[box];
             box++) {
        }
        rt = *(u8*)&MOD_DUB_STATE->textPack == MOD_TEXT_PACK_RT;
        key = (box | rt << 2 | dub << 3) + 1;
        if (key != g_ModSubKey) {
            s = g_ModSubStr[d->str];
            for (line = box; line; s++) {
                if (*s == '\f') {
                    line--;
                }
            }
            g_ModSubW[0] = ModSubLineDraw(s, 0, rt);
            while (*s && *s != '\n' && *s != '\f') {
                s++;
            }
            g_ModSubW[1] = *s == '\n' ? ModSubLineDraw(s + 1, 1, rt) : 0;
            g_ModSubKey = key;
        }
    }
    for (line = 0; line < 2; line++, prim = prim->next) {
        w = g_ModSubW[line];
        if (!show || !w) {
            prim->drawMode = DRAW_HIDE;
            continue;
        }
        y = (line || !g_ModSubW[1]) ? 208 : 196;
        prim->x0 = prim->x2 = 128 - w / 2;
        prim->x1 = prim->x3 = 128 - w / 2 + w;
        prim->y0 = prim->y1 = y;
        prim->y2 = prim->y3 = y + 12;
        prim->u0 = prim->u2 = MOD_SUB_VX * 4;
        prim->u1 = prim->u3 = MOD_SUB_VX * 4 + w;
        prim->v0 = prim->v1 = 128 + line * 12;
        prim->v2 = prim->v3 = 128 + line * 12 + 12;
        prim->tpage = 0x10;
        prim->clut = 0x1A1; // PAL_UNK_1A1: the cutscene text's
        prim->priority = 0x1FE;
        prim->drawMode = DRAW_DEFAULT;
    }
    // the band (popup.h's: black to a colour, 50/50), in gray
    w = g_ModSubW[0] > g_ModSubW[1] ? g_ModSubW[0] : g_ModSubW[1];
    if (!show || !w) {
        prim->drawMode = DRAW_HIDE;
        return;
    }
    y = g_ModSubW[1] ? 196 : 208;
    prim->x0 = prim->x2 = 128 - w / 2 - 8;
    prim->x1 = prim->x3 = 128 - w / 2 + w + 8;
    prim->y0 = prim->y1 = y - 2;
    prim->y2 = prim->y3 = 222;
    prim->r0 = prim->g0 = prim->b0 = 0;
    prim->r1 = prim->g1 = prim->b1 = 0;
    prim->r2 = prim->g2 = prim->b2 = 0x5F;
    prim->r3 = prim->g3 = prim->b3 = 0x5F;
    prim->tpage = 0;
    prim->priority = 0x1FD;
    prim->drawMode = DRAW_TPAGE | DRAW_TRANSP;
}

// an XA line's sound event entity (ProcessSfxState: step 4 = playing)
static void ModSubXa(Entity* e) {
    g_ModSubXaOrig(e);
    if (!e->entityId) {
        return; // destroyed (its primitives with it)
    }
    if (g_ModSubOwner == e && e->step == 4) {
        if (g_ModSubT < 0x7FFF) {
            g_ModSubT++;
        }
        ModSubShow(e, 1);
    } else {
        ModSubShow(e, 0);
    }
}

// a call-out's subtitle entity
static void ModSubCall(Entity* e) {
    if (g_ModSubOwner != e ||
        ++g_ModSubT > g_ModSubLine->dub[ModSubDubIdx()].hold) {
        if (g_ModSubOwner == e) {
            g_ModSubOwner = NULL;
        }
        ModSubKill(e);
        return;
    }
    ModSubShow(e, 1);
}

void ModPlaySfx(s32 id) {
    const ModSubLine* l;
    Entity* e;
    Primitive* prim;
    s32 i;

    g_api.PlaySfx(id);
    if (!MOD_SUBTITLES_ON()) {
        return;
    }
    for (l = g_ModSubLines; l < g_ModSubLines + LEN(g_ModSubLines); l++) {
        if (l->id == id) {
            break;
        }
    }
    if (l == g_ModSubLines + LEN(g_ModSubLines) ||
        l->dub[ModSubDubIdx()].str < 0) {
        return;
    }
    if (id < 0x600) {
        e = g_CurrentEntity; // the sound event entity (ProcessSfxState)
    } else {
        for (i = 5; i < 8; i++) {
            if (!g_Entities[i].entityId) {
                break;
            }
        }
        if (i == 8) {
            return;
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
        prim = &g_PrimBuf[i];
        prim->drawMode = DRAW_HIDE;
        prim->next->drawMode = DRAW_HIDE;
        prim->next->next->type = PRIM_G4; // (as popup.h)
        prim->next->next->drawMode = DRAW_HIDE;
    }
    if (id < 0x600 && e->pfnUpdate != ModSubXa) {
        g_ModSubXaOrig = e->pfnUpdate;
        e->pfnUpdate = ModSubXa;
    }
    g_ModSubOwner = e;
    g_ModSubLine = l;
    g_ModSubT = 0;
    g_ModSubKey = 0;
}

#if defined(MOD_SUB_PTR)
// tt_005 / tt_006 (asm): their g_api.PlaySfx loads read this instead
void (*ModPlaySfxPtr)(s32) = ModPlaySfx;
#endif
#endif
