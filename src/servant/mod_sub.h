// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the familiars' subtitles, as the Royal
// Chapel priest's (src/st/dai/e_confessional.c ModSub*): with Subtitles on
// (MOD_SUBTITLES_ON) the Dub picks the line, the Script the font (the RT
// patch's 8 px font under Retrans, else the 8x8 font: glyph sprites),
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
// The text: one 8x8 sprite per glyph, read from the resident font page
// (tpage 0x1E); nothing is written to VRAM (2026-12-07: the old text bands
// at VRAM 2, 0x180 were stage / boss graphics in places).
#include <servant.h>

#if defined(MOD_SATURN)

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
#if defined(MOD_SUB_PTR)
// tt_005 / tt_006 link only the C file's .rodata, .text and .bss (their
// data is the asm's); .bss comes before the asm's .sbss
ModSubState g_ModSub;
#else
// initialised: .data (faerie.c's .bss starts 2-aligned)
ModSubState g_ModSub = {NULL, NULL, NULL, 0, 1};
#endif

// mod_sub.s (hand-written: GCC's take on these was ~1 KB too big for the
// Faerie's slot) hardcodes these layouts: the build fails if one moves
#define MS_OFS(T, f) ((int)&((T*)0)->f)
#define MS_CHECK(name, cond) typedef char name[(cond) ? 1 : -1]
MS_CHECK(ms_c0, sizeof(ModSubDub) == 5 && MS_OFS(ModSubLine, dub) == 2 &&
                    sizeof(ModSubLine) == 18);
MS_CHECK(ms_c1, MS_OFS(ModSubState, line) == 4 &&
                    MS_OFS(ModSubState, xaOrig) == 8 &&
                    MS_OFS(ModSubState, t) == 12 &&
                    MS_OFS(ModSubState, key) == 14 &&
                    MS_OFS(ModSubState, w) == 16);
MS_CHECK(ms_c2, MS_OFS(Entity, entityId) == 0x26 &&
                    MS_OFS(Entity, pfnUpdate) == 0x28 &&
                    MS_OFS(Entity, step) == 0x2C &&
                    MS_OFS(Entity, params) == 0x30 &&
                    MS_OFS(Entity, flags) == 0x34 &&
                    MS_OFS(Entity, primIndex) == 0x64 && sizeof(Entity) == 0xBC);
MS_CHECK(ms_c3, MS_OFS(Primitive, next) == 0 && MS_OFS(Primitive, type) == 7 &&
                    MS_OFS(Primitive, x0) == 8 && MS_OFS(Primitive, y0) == 0xA &&
                    MS_OFS(Primitive, u0) == 0xC && MS_OFS(Primitive, v0) == 0xD &&
                    MS_OFS(Primitive, clut) == 0xE &&
                    MS_OFS(Primitive, r1) == 0x10 &&
                    MS_OFS(Primitive, x1) == 0x14 &&
                    MS_OFS(Primitive, y1) == 0x16 &&
                    MS_OFS(Primitive, u1) == 0x18 &&
                    MS_OFS(Primitive, v1) == 0x19 &&
                    MS_OFS(Primitive, tpage) == 0x1A &&
                    MS_OFS(Primitive, r2) == 0x1C &&
                    MS_OFS(Primitive, x2) == 0x20 &&
                    MS_OFS(Primitive, y2) == 0x22 &&
                    MS_OFS(Primitive, priority) == 0x26 &&
                    MS_OFS(Primitive, r3) == 0x28 &&
                    MS_OFS(Primitive, x3) == 0x2C &&
                    MS_OFS(Primitive, y3) == 0x2E &&
                    MS_OFS(Primitive, drawMode) == 0x32 &&
                    sizeof(Primitive) == 0x34);
MS_CHECK(ms_c4, PRIM_SPRT == 6 && PRIM_G4 == 3 && DRAW_HIDE == 8 &&
                    DRAW_TPAGE == 0x10 && DRAW_TRANSP == 1 &&
                    FLAG_HAS_PRIMS == 0x800000 &&
                    FLAG_KEEP_ALIVE_OFFCAMERA == 0x04000000 &&
                    MOD_TEXT_PACK_RT == 2 && MOD_RT_FONT_ADDR == 0x8013B6A0 &&
                    MOD_RT8_CHARS == 0x60 && MOD_RT8_TILE0 == 0x60);
// for mod_sub.s: g_ModDub.textPack's low byte (the pack applied)
const u8* const g_ModSubTextPack = (const u8*)&MOD_DUB_STATE->textPack;
// mod_sub.s's g_ModSubLines scan
const s32 g_ModSubLinesEnd = sizeof(g_ModSubLines);
// mod_sub.s's ModSubGlyphs: the patch's 8 px advances (the RT font room's
// last MOD_RT8_CHARS bytes, as rt_font8.c's g_ModRtW8)
const u8* const g_ModSubW8 = (const u8*)(MOD_RT_FONT_END - MOD_RT8_CHARS);

void ModSubShow(Entity* e, s32 show); // mod_sub.s
void ModPlaySfx(s32 id);              // mod_sub.s

// -1: Subtitles off; else the Dub (0 PS1, 1 PSP, 2 JP)
s32 ModSubLang(void) {
    if (!MOD_SUBTITLES_ON()) {
        return -1;
    }
    return (MOD_STATUS_FLAGS & MOD_FLAG_PS1_DUB) ? 0 : MOD_JP_DUB_ON() ? 2 : 1;
}

#if !defined(MOD_SUB_NOCALL)
// as DestroyEntity: frees the primitives, clears the entity
void ModSubKill(Entity* e) {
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
#endif

// the update of both: an XA line's sound event entity (the original runs
// first; ProcessSfxState step 4 = playing) and a call-out's (params
// 0xFFFF, shown for its hold). MOD_SUB_NOCALL (the Faerie, the
// Half-Faerie: their slots are too full): XA lines only
void ModSubUpdate(Entity* e) {
    ModSubState* m = &g_ModSub;
    s32 i;

#if !defined(MOD_SUB_NOCALL)
    if (e->params != 0xFFFF)
#endif
    {
        m->xaOrig(e);
        if (!e->entityId) {
            return; // destroyed (its primitives with it)
        }
        if (m->owner == e && e->step == 4 && m->t < 0x7FFF) {
            m->t++;
        }
        ModSubShow(e, e->step == 4);
        return;
    }
#if !defined(MOD_SUB_NOCALL)
    i = ModSubLang();
    if (m->owner != e || i < 0 || ++m->t > m->line->dub[i].hold * 4) {
        ModSubKill(e);
        return;
    }
    ModSubShow(e, 1);
#endif
}

// ModPlaySfx, ModSubShow, ModSubGlyphs
#if defined(MOD_SUB_NOCALL)
__asm__(".set MOD_SUB_NOCALL, 1"); // mod_sub.s: .ifdef
#endif
__asm__(".include \"src/servant/mod_sub.s\"");

#if defined(MOD_SUB_PTR)
// tt_005 / tt_006 (asm): their g_api.PlaySfx loads read this instead
// (const: .rodata, which their link keeps)
void (*const ModPlaySfxPtr)(s32) = ModPlaySfx;
#endif
#endif
