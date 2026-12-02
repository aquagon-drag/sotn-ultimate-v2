// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: the warp rooms' destination picker (Gerardo,
// 2026-12-01/02). Included by src/st/wrp/warp.c (WP_CASTLE 0) and
// src/st/rwrp/warp.c (WP_CASTLE 1), after WARP_ROOM_COORDS.
// Up on the platform: the castle map (the Select map's image: DRA keeps it
// in VRAM, tpage 0x1D / clut 0x1C0, 624DC.c InitFade / SetMapOpacity), a
// pulsing dot (DRA's DrawMapCursor, 5087C.c) on a discovered warp room, the
// D-pad moving it to the nearest discovered one that way, its name in the
// pickup band (BottomCornerText); X warps there (the retail white fade,
// then the warp step goes to g_WpDest), Circle / Triangle cancel.
// Names: build/us/mod/warp_names.h (tools/gen_warp_names.py), by Script.
#include "../../../../build/us/mod/warp_names.h"

void BottomCornerText(u8* str, u8 leftAlign);

#define WP_STEP 0x40 // the entity's step while the map shows
#define WP_OPEN 0x40 // the map's fade-in done (DRA's map opacity, 0x40)

// (s32 statics only: maspsx packs .bss in declaration order)
static s32 g_WpPrim;   // darkening, map, dot (3 GT4)
static s32 g_WpHave;   // g_WpPrim allocated
static s32 g_WpSel;    // the marked room
static s32 g_WpDest;   // the chosen room (the warp step), -1 = the cycle
static s32 g_WpFade;   // 0..WP_OPEN
static s32 g_WpTick;   // the dot's pulse
static s32 g_WpHoldUp; // after a cancel: Up must be released first
static s32 g_WpShown;  // the band's room + 1 (0: none)

static s32 WpUnlocked(s32 i) {
    return g_CastleFlags[WP_UNLOCKS] & (1 << i);
}

static const u8* WpName(s32 i) {
    s32 s = MOD_SCRIPT_RETRANS() ? 2 : MOD_SCRIPT_PSP() ? 1 : 0;
    return g_WpNames[WP_CASTLE][s][i];
}

// the dot's top left at its smallest pulse, as DrawMapCursor's
static void WpDot(s32 i, s32* x, s32* y) {
    *x = WARP_ROOM_COORDS[i].x * 4 - 14;
    *y = WARP_ROOM_COORDS[i].y * 4 - 13;
#if WP_CASTLE
    *x -= 1;
    *y -= 17;
#endif
}

// the nearest discovered room in direction (dx, dy), or -1
static s32 WpNext(s32 dx, s32 dy) {
    s32 best = -1;
    s32 bestScore = 0x7FFFFFFF;
    s32 x0, y0, x, y, a, b, i;

    WpDot(g_WpSel, &x0, &y0);
    for (i = 0; i < LEN(WARP_ROOM_COORDS); i++) {
        if (i == g_WpSel || !WpUnlocked(i)) {
            continue;
        }
        WpDot(i, &x, &y);
        a = (x - x0) * dx + (y - y0) * dy; // along
        if (a <= 0) {
            continue;
        }
        b = (x - x0) * dy - (y - y0) * dx; // across
        if (b < 0) {
            b = -b;
        }
        if (a + b * 2 < bestScore) {
            bestScore = a + b * 2;
            best = i;
        }
    }
    return best;
}

static void WpPopupFree(void) {
    if (g_unkGraphicsStruct.BottomCornerTextTimer != 0) {
        g_api.FreePrimitives(g_unkGraphicsStruct.BottomCornerTextPrims);
        g_unkGraphicsStruct.BottomCornerTextTimer = 0;
    }
    g_WpShown = 0;
}

// BottomCornerText's lower left band (src/st/popup.h, US) for a name over
// 20 letters outside Retrans (the PSP's "Abandoned Pit to the Catacomb";
// Gerardo, 2026-12-02: the 8 px band was too wide): each glyph only as wide
// as it is (g_WpFontW: blank left columns << 4 | advance), 1 px apart,
// words 3 px apart, as the file select's long lines
static void WpBandProp(const u8* str) {
    Primitive* prim;
    const u8* s;
    s32 n = 0;
    s32 w = -1; // (no gap after the last)
    s32 x;

    for (s = str; *s != 0xFF; s++) {
        n += *s != 0;
        w += g_WpFontW[*s] & 15;
    }
    g_unkGraphicsStruct.BottomCornerTextPrims =
        g_api.AllocPrimitives(PRIM_SPRT, n + 4);
    if (g_unkGraphicsStruct.BottomCornerTextPrims == -1) {
        return;
    }
    w += 4;
    prim = &g_PrimBuf[g_unkGraphicsStruct.BottomCornerTextPrims];
    prim->type = PRIM_G4;
    PGREY(prim, 0) = PGREY(prim, 1) = PGREY(prim, 2) = PGREY(prim, 3) = 0;
    prim->b0 = prim->b1 = 0xAF;
    prim->x0 = prim->x2 = 7;
    prim->x1 = prim->x3 = 7 + w + 0x20;
    prim->y0 = prim->y1 = 0xD0;
    prim->y2 = prim->y3 = 0xDF;
    prim->priority = 0x1EE;
    prim->drawMode = DRAW_TPAGE | DRAW_TRANSP;
    prim = prim->next;
    prim->tpage = 0x1F;
    prim->clut = PAL_UNK_197;
    prim->x0 = 7 - 6;
    prim->y0 = 0xCB;
    prim->u0 = 0x80;
    prim->v0 = 0;
    prim->u1 = 0x10;
    prim->v1 = 0x18;
    prim->priority = 0x1EF;
    prim->drawMode = DRAW_DEFAULT;
    prim = prim->next;
    prim->tpage = 0x1F;
    prim->clut = PAL_UNK_197;
    prim->x0 = 7 + w + 0x16;
    prim->y0 = 0xCB;
    prim->u0 = 0xA8;
    prim->v0 = 0;
    prim->u1 = 0x10;
    prim->v1 = 0x18;
    prim->priority = 0x1EF;
    prim->drawMode = DRAW_DEFAULT;
    prim = prim->next;
    prim->type = PRIM_GT4;
    prim->tpage = 0x1F;
    prim->clut = PAL_UNK_197;
    prim->x0 = prim->x2 = 7 + 0xA;
    prim->x1 = prim->x3 = 7 + w + 0x18;
    prim->y0 = prim->y1 = 0xCD;
    prim->y2 = prim->y3 = 0xE1;
    prim->u0 = prim->u2 = 0x98;
    prim->u1 = prim->u3 = 0x9C;
    prim->v0 = prim->v1 = 2;
    prim->v2 = prim->v3 = 0x16;
    prim->priority = 0x1EF;
    prim->drawMode = DRAW_DEFAULT;
    prim = prim->next;
    x = 7 + 0x10;
    for (s = str; *s != 0xFF && prim != NULL; s++) {
        if (*s) {
            prim->tpage = 0x1E;
            prim->clut = PAL_UNK_196;
            prim->u0 = (*s & 0x0F) << 3;
            prim->v0 = (*s & 0xF0) >> 1;
            prim->u1 = prim->v1 = 8;
            prim->priority = 0x1F0;
            prim->drawMode = DRAW_DEFAULT;
            prim->x0 = x - (g_WpFontW[*s] >> 4);
            prim->y0 = 0xD4;
            prim = prim->next;
        }
        x += g_WpFontW[*s] & 15;
    }
    g_unkGraphicsStruct.BottomCornerTextTimer = 0x130;
}

static void WpPopup(s32 i) {
    const u8* name = WpName(i);
    s32 n;

    if (g_WpShown != i + 1) {
        WpPopupFree();
        for (n = 0; name[n] != 0xFF; n++) {
        }
        if (n > 20 && !MOD_SCRIPT_RETRANS()) {
            WpBandProp(name);
        } else {
            BottomCornerText((u8*)name, true);
        }
        g_WpShown = i + 1;
    }
    if (g_unkGraphicsStruct.BottomCornerTextTimer != 0) {
        g_unkGraphicsStruct.BottomCornerTextTimer = 0x130; // kept up
    }
}

static void WarpPickClose(void) {
    WpPopupFree();
    if (g_WpHave) {
        g_api.FreePrimitives(g_WpPrim);
        g_WpHave = 0;
    }
}

// step 1's Up: not again until released after a cancel
static s32 WarpPickUpOk(void) {
    if (g_WpHoldUp) {
        if (!(g_pads[0].pressed & PAD_UP)) {
            g_WpHoldUp = 0;
        }
        return 0;
    }
    return 1;
}

// Up on the platform (the retail code has held the player)
static void WarpPickOpen(Entity* self) {
    Primitive* prim;

    g_WpSel = self->params;
    g_WpFade = 0;
    g_WpTick = 0;
    g_WpShown = 0;
    g_WpPrim = g_api.AllocPrimitives(PRIM_GT4, 3);
    if (g_WpPrim == -1) {
        g_WpDest = -1; // no prims: the retail cycle
        self->step = 2;
        return;
    }
    g_WpHave = 1;
    prim = &g_PrimBuf[g_WpPrim];
    // the screen darkened as under DRA's map (its fade, grey 0x40)
    prim->type = PRIM_G4;
    prim->x0 = prim->x2 = 0;
    prim->x1 = prim->x3 = 256;
    prim->y0 = prim->y1 = 0;
    prim->y2 = prim->y3 = 240;
    PGREY(prim, 0) = PGREY(prim, 1) = PGREY(prim, 2) = PGREY(prim, 3) = 0;
    prim->priority = 0x1DE;
    prim->drawMode = DRAW_UNK_40 | DRAW_TPAGE | DRAW_TRANSP;
    prim = prim->next;
    // the map (SetMapOpacity's quad; the reverse castle's flipped)
    prim->tpage = 0x1D;
    prim->clut = 0x1C0;
    prim->u0 = prim->u2 = 0;
    prim->u1 = prim->u3 = 0xFF;
    prim->v0 = prim->v1 = 0;
    prim->v2 = prim->v3 = 0xFF;
#if WP_CASTLE
    prim->x0 = prim->x2 = 255;
    prim->x1 = prim->x3 = 0;
    prim->y0 = prim->y1 = 240;
    prim->y2 = prim->y3 = -15;
#else
    prim->x0 = prim->x2 = 0;
    prim->x1 = prim->x3 = 255;
    prim->y0 = prim->y1 = 1;
    prim->y2 = prim->y3 = 256;
#endif
    PGREY(prim, 0) = PGREY(prim, 1) = PGREY(prim, 2) = PGREY(prim, 3) = 0;
    prim->priority = 0x1E0;
    prim->drawMode = DRAW_COLORS;
    prim = prim->next;
    // the dot
    prim->tpage = 0x1A;
    prim->clut = 0x170;
    prim->u0 = prim->u2 = 0;
    prim->u1 = prim->u3 = 32;
    prim->v0 = prim->v1 = 0;
    prim->v2 = prim->v3 = 32;
    prim->priority = 0x1E1;
    prim->drawMode = DRAW_HIDE;
    self->step = WP_STEP;
}

static void WarpPick(Entity* self) {
    Primitive* prim;
    s32 x, y, tick, size, i, pad;

    g_Player.padSim = 0;
    g_Player.demo_timer = 128;
    g_PauseAllowed = false;
    if (!g_WpHave) {
        self->step = 1;
        return;
    }
    if (g_WpFade < WP_OPEN) {
        g_WpFade += 4;
    }
    prim = &g_PrimBuf[g_WpPrim];
    PGREY(prim, 0) = PGREY(prim, 1) = PGREY(prim, 2) = PGREY(prim, 3) =
        g_WpFade;
    prim = prim->next;
    PGREY(prim, 0) = PGREY(prim, 1) = PGREY(prim, 2) = PGREY(prim, 3) =
        g_WpFade * 2;
    prim = prim->next;
    // DrawMapCursor's pulse
    tick = ++g_WpTick & 0x3F;
    tick = 0x3F - tick;
    tick = (tick * tick) >> 8;
    tick = 15 - tick;
    if (tick == 0) {
        tick = 15;
    }
    WpDot(g_WpSel, &x, &y);
    x += tick;
    y += tick;
    size = 32 - tick * 2;
    prim->x0 = prim->x2 = x;
    prim->x1 = prim->x3 = x + size;
    prim->y0 = prim->y1 = y;
    prim->y2 = prim->y3 = y + size;
    PGREY(prim, 0) = PGREY(prim, 1) = PGREY(prim, 2) = PGREY(prim, 3) =
        tick * 0x10;
    prim->drawMode = DRAW_COLORS | DRAW_TRANSP;
    WpPopup(g_WpSel);
    if (g_WpFade < WP_OPEN) {
        return;
    }
    pad = g_pads[0].tapped;
    if ((pad & (PAD_CIRCLE | PAD_TRIANGLE)) ||
        ((pad & PAD_CROSS) && g_WpSel == self->params)) {
        WarpPickClose();
        g_WpHoldUp = 1;
        g_PauseAllowed = true;
        self->step = 1;
        return;
    }
    if (pad & PAD_CROSS) {
        WarpPickClose();
        g_WpDest = g_WpSel;
        g_api.PlaySfx(SFX_UI_CONFIRM);
        self->step = 2; // the retail fade to white, then the warp step
        return;
    }
    i = pad & PAD_RIGHT  ? WpNext(1, 0)
        : pad & PAD_LEFT ? WpNext(-1, 0)
        : pad & PAD_DOWN ? WpNext(0, 1)
        : pad & PAD_UP   ? WpNext(0, -1)
                         : -1;
    if (i >= 0) {
        g_WpSel = i;
        g_api.PlaySfx(SFX_UI_MOVE);
    }
}
