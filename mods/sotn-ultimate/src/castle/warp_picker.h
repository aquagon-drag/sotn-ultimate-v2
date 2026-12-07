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
// L1 / R1 show the other castle's map (DRA's func_800F2120 repaints the
// image for the castle bit of g_StageId; its address is generated from
// build/us/dra.elf and checked again after DRA's final link, build_disc.sh)
// and warp across (Build B, 2026-12-02): the castle bit flips, the mod's
// teleport into the Garden's warp room (MOD_TP_GDN_TO_WRP) loads the other
// warp stage under the white, and the warp entity there moves the player
// on to the chosen room (MOD_DUB_STATE->warpTo). The reverse castle shows
// once any of its warp rooms was found; the normal Entrance is always on.
// Names: build/us/mod/warp_names.h (tools/gen_warp_names.py), by Script.
#include "../../../../build/us/mod/warp_names.h"
#include "../../include/map_note.h" // (the Select map's note)
#define WP_ROOMS_N 6
#include "../../../../build/us/mod/warp_dra.h"
// (main RAM the stage links have no symbols for: warp_dra.h)
#define WP_STAGE (*(volatile s32*)WP_STAGE_ID_ADDR)
#define WP_TELEPORT (*(volatile s32*)WP_TELEPORT_ADDR)
#define WP_GAME_STEP (*(volatile u32*)WP_GAME_STEP_ADDR)
#define WP_ENGINE_STEP (*(volatile s32*)WP_ENGINE_STEP_ADDR)
#define WP_CD_STEP (*(volatile s32*)WP_CD_STEP_ADDR)
#define WP_CD_BUSY (*(volatile s32*)WP_CD_BUSY_ADDR)
#define WP_LOAD_FILE (*(volatile s32*)WP_LOAD_FILE_ADDR)
#define WP_LOAD_OVL (*(volatile s32*)WP_LOAD_OVL_ADDR)
#define WP_PLAYER_X (*(volatile s32*)WP_PLAYER_X_ADDR)
#define WP_PLAYER_Y (*(volatile s32*)WP_PLAYER_Y_ADDR)
// Alucard's state on the dais, kept over a cross warp's stage load (which
// destroys and re-inits him: Play_Init, DestroyEntitiesFromIndex(0) and
// AluInit) in 16 free bytes of main.exe's BSS (the debug print text
// buffer's unused half, 0x80033C20-0x80033E18: docs ram-and-space-reserves)
typedef struct {
    u16 magic; // WP_SNAP_MAGIC while valid
    u16 step;
    u16 stepS;
    u16 prevStep;
    s32 vramFlag;
    u8 anim;
    u8 facingLeft;
    u16 pad;
} WpSnap;
#define WP_SNAP ((volatile WpSnap*)0x80033E00)
#define WP_SNAP_MAGIC 0x5750
static const u8 g_WpTeleport[WP_ROOMS_N] = WP_TELEPORTS;

void BottomCornerText(u8* str, u8 leftAlign);

#define WP_STEP 0x40 // the entity's step while the map shows
#define WP_OPEN 0x40 // the map's fade-in done (DRA's map opacity, 0x40)
#define WP_ARRIVE 0x41 // after a cross warp: waiting for a normal frame
#define WP_CROSS 0x42  // a cross warp: the other stage's tiles loading

// (s32 statics only: maspsx packs .bss in declaration order)
static s32 g_WpPrim;   // darkening, map, dot (3 GT4)
static s32 g_WpHave;   // g_WpPrim allocated
static s32 g_WpSel;    // the marked room
static s32 g_WpDest;   // the chosen room (the warp step), -1 = the cycle
static s32 g_WpFade;   // 0..WP_OPEN
static s32 g_WpTick;   // the dot's pulse
static s32 g_WpHoldUp; // after a cancel: Up must be released first
static s32 g_WpRelease; // after a cancel: held until its button is let go
static s32 g_WpShown;  // the band's room + 1 (0: none)
static s32 g_WpView;   // the castle shown (0 normal, 1 reverse)
static s32 g_WpCross;  // the chosen room is in the other castle
static s32 g_WpCrossT; // WP_CROSS's frames
static s32 g_WpArrT;   // WP_ARRIVE's frames (0: not centred yet)
static s32 g_WpBack;   // the step the picker opened from (a cancel goes back)
static Entity* g_WpSelf; // the arriving room's warp entity (WarpPickPreAlucard)

// both castles' warp rooms (each warp.c's ModWarpRoomCoords)
#define WP_ROOMS 6
static const Point16 g_WpCoords[2][WP_ROOMS] = {
    {{0x0F, 0x26}, {0x23, 0x2C}, {0x3B, 0x11}, {0x28, 0x0C}, {0x25, 0x15},
     {0x02, 0x2D}},
    {{0x30, 0x19}, {0x1C, 0x13}, {0x04, 0x2E}, {0x17, 0x33}, {0x1A, 0x2A},
     {0x3D, 0x12}},
};

// a room of the shown castle that can be picked (the normal Entrance
// always: the way back from the reverse castle)
static s32 WpUnlocked(s32 i) {
    if (g_WpView == 0 && i == 0) {
        return 1;
    }
    return g_CastleFlags[WRP_UNLOCKS + g_WpView] & (1 << i);
}

// castle v can be shown (the reverse one once any of its rooms was found)
static s32 WpViewOk(s32 v) {
    return v == WP_CASTLE || v == 0 || g_CastleFlags[RWRP_UNLOCKS] != 0;
}

static const u8* WpName(s32 i) {
    s32 s = MOD_SCRIPT_RETRANS() ? 2 : MOD_SCRIPT_PSP() ? 1 : 0;
    return g_WpNames[g_WpView][s][i];
}

// the dot's top left at its smallest pulse, as DrawMapCursor's
static void WpDot(s32 i, s32* x, s32* y) {
    *x = g_WpCoords[g_WpView][i].x * 4 - 14;
    *y = g_WpCoords[g_WpView][i].y * 4 - 13;
    if (g_WpView) {
        *x -= 1;
        *y -= 17;
    }
}

// the map image for castle v (func_800F223C's way: flip, repaint, flip)
static void WpPaint(s32 v) {
    s32 flip = v != WP_CASTLE;

    if (flip) {
        WP_STAGE ^= STAGE_INVERTEDCASTLE_FLAG;
    }
    ((void (*)(void))WP_DRA_MAP_REPAINT)();
    if (flip) {
        WP_STAGE ^= STAGE_INVERTEDCASTLE_FLAG;
    }
}

// SetMapOpacity's quad for castle v (the reverse one flipped)
static void WpQuad(Primitive* prim, s32 v) {
    if (v) {
        prim->x0 = prim->x2 = 255;
        prim->x1 = prim->x3 = 0;
        prim->y0 = prim->y1 = 240;
        prim->y2 = prim->y3 = -15;
    } else {
        prim->x0 = prim->x2 = 0;
        prim->x1 = prim->x3 = 255;
        prim->y0 = prim->y1 = 1;
        prim->y2 = prim->y3 = 256;
    }
}

// the nearest discovered room in direction (dx, dy), or -1
static s32 WpNext(s32 dx, s32 dy) {
    s32 best = -1;
    s32 bestScore = 0x7FFFFFFF;
    s32 x0, y0, x, y, a, b, i;

    WpDot(g_WpSel, &x0, &y0);
    for (i = 0; i < WP_ROOMS; i++) {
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
    if (g_WpView != WP_CASTLE) {
        g_WpView = WP_CASTLE;
        WpPaint(WP_CASTLE); // (a cancel: the castle the player is in)
    }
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

    g_WpBack = self->step; // (1; the reverse room's 8: its platform lowering)
    g_WpRelease = 0;
    g_WpSel = self->params;
#if WP_CASTLE == 0
    // while this is the only normal warp room found, start on the
    // Entrance's, so the first map shows a destination (Gerardo, 2026-12-04)
    if (g_WpSel != 0 &&
        !(g_CastleFlags[WRP_UNLOCKS] & ((1 << WP_ROOMS) - 1) & ~(1 << g_WpSel) & ~1)) {
        g_WpSel = 0;
    }
#endif
    g_WpView = WP_CASTLE;
    g_WpCross = 0;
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
    WpQuad(prim, WP_CASTLE);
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
    if (g_WpRelease) {
        // a cancel: Alucard held until the button is let go, else DRA
        // reads it as tapped once he is free (Triangle backdashed, X
        // jumped; Gerardo, 2026-12-07)
        if (!(g_pads[0].pressed & (PAD_CIRCLE | PAD_TRIANGLE | PAD_CROSS))) {
            g_WpRelease = 0;
            g_Player.demo_timer = 1; // (DRA's own countdown ends it)
            g_PauseAllowed = true;
            self->step = g_WpBack;
        }
        return;
    }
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
        ((pad & PAD_CROSS) && g_WpSel == self->params &&
         g_WpView == WP_CASTLE)) {
        WarpPickClose();
        g_WpHoldUp = 1;
        g_WpRelease = 1; // (then the steps above until it is let go)
        return;
    }
    if (pad & PAD_CROSS) {
        g_WpCross = g_WpView != WP_CASTLE;
        g_WpView = WP_CASTLE; // (the other castle's image stays: it is
        WarpPickClose();      // the destination's)
        g_WpDest = g_WpSel;
        g_api.PlaySfx(SFX_UI_CONFIRM);
        self->step = 2; // the retail fade to white, then the warp step
        return;
    }
    if ((pad & (PAD_L1 | PAD_R1)) && WpViewOk(g_WpView ^ 1)) {
        g_WpView ^= 1;
        WpPaint(g_WpView);
        WpQuad(g_PrimBuf[g_WpPrim].next, g_WpView);
        // the same room of that castle, else its first one found
        g_WpSel = self->params;
        for (i = 0; !WpUnlocked(g_WpSel) && i < WP_ROOMS; i++) {
            g_WpSel = i;
        }
        WpPopupFree(); // (the band: that castle's name)
        g_api.PlaySfx(SFX_UI_MOVE);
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

// the warp step, a room in the other castle: 1 (the entity goes to
// WP_CROSS, WarpPickCrossRun)
static s32 WarpPickCross(void) {
    if (!g_WpCross || g_WpDest < 0) {
        return 0;
    }
    g_WpCross = 0;
    g_WpCrossT = 0;
    return 1;
}

// under the white: first the other warp stage's tiles, as a loading room
// loads the next stage's (DRA game_handlers.c; a teleport straight into a
// warp room has no loading room, and Play_LoadStageChr loads tiles only for
// a few stages), then the castle bit flips (so func_800F16D0 sends the
// teleport's STAGE_WRP to the other warp stage, as the Library card's), the
// white is held through the load (DRA's own castle changes), and the
// retail teleport into that warp room (its door; WP_TELEPORTS from DRA's
// table) loads it
static void WarpPickCrossRun(Entity* self) {
    g_Player.padSim = 0;
    g_Player.demo_timer = 128;
    g_PauseAllowed = false;
    if (g_WpCrossT == 0) {
        if (WP_CD_BUSY) {
            return;
        }
        WP_SNAP->step = PLAYER.step;
        WP_SNAP->stepS = PLAYER.step_s;
        WP_SNAP->prevStep = g_Player.prev_step;
        WP_SNAP->vramFlag = g_Player.vram_flag;
        WP_SNAP->anim = PLAYER.ext.player.anim;
        WP_SNAP->facingLeft = PLAYER.facingLeft;
        WP_SNAP->magic = WP_SNAP_MAGIC;
        WP_CD_STEP = WP_CDSTEP_LOADINIT;
        WP_LOAD_FILE = WP_CDFILE_STAGECHR;
        WP_LOAD_OVL = WP_STAGE ^ STAGE_INVERTEDCASTLE_FLAG;
        g_WpCrossT = 1;
        return;
    }
    // (a few frames for the read to start, then until it is done)
    if (++g_WpCrossT < 4 || WP_CD_BUSY) {
        return;
    }
    MOD_DUB_STATE->warpTo = g_WpDest + 1;
    WP_STAGE ^= STAGE_INVERTEDCASTLE_FLAG;
    g_api.func_800EA5AC(0xFFFF, 0xFF, 0xFF, 0xFF);
    WP_TELEPORT = g_WpTeleport[g_WpDest];
    WP_GAME_STEP = Play_PrepareNextStage;
    self->step = 0x80;
}

// a warp's standing place (measured in game by Gerardo, 2026-12-03: the
// dais 0xA3; the reverse platform at its arrival height 0x90: 0x6C, its
// 0xC0 rest's 0x9C − 0x30), still. DRA's own record of the player's place
// (g_PlayerX / g_PlayerY) moves with him, as Engine_Normal's tracking would
// (5087C.c: D_8013759C before g_api.o.Update, the difference after): set
// in step 0, before his first frame there, he never stands in the air at
// the door's height (warp2h: a fall, a landing and its thud)
static void WpPlace(Entity* self) {
    s32 x = 0x80 - g_Tilemap.scrollX.i.hi;
#if WP_CASTLE
    s32 y;

    // on top of the raised platform exactly as its own collision puts him
    // (st_common.h GetPlayerCollisionWith(self, 16, 8, 4), standing: h 8 +
    // 24, top when player y − its y + hitboxOffY... = 0): the measured 0x6C
    // left him 4 px off it, and he fell onto it once let go (warp2l)
    self->posY.i.hi = 0x90 - g_Tilemap.scrollY.i.hi;
    y = self->posY.i.hi + self->hitboxOffY - (8 + 24);
#else
    s32 y = 0xA3 - g_Tilemap.scrollY.i.hi;
#endif
    WP_PLAYER_X += x - PLAYER.posX.i.hi;
    WP_PLAYER_Y += y - PLAYER.posY.i.hi;
    PLAYER.posX.i.hi = x;
    PLAYER.posY.i.hi = y;
    PLAYER.velocityX = 0;
    PLAYER.velocityY = 0;
}

// step 0 after a cross warp (the player stands at the room's door): put in
// place, held until a normal frame (WarpPickArrived). warpTo stays set
// until the arrival is over: the red doors (src/st/e_red_door.h) do not
// open for an arrival next to them. 1: handled (the caller sets the rocks'
// floating flag, as the retail arrival does before they start).
static s32 WarpPickArrive(Entity* self) {
    if (!MOD_DUB_STATE->warpTo) {
        return 0;
    }
    g_WpArrT = 0;
    g_WpSelf = self;
    g_Player.padSim = 0;
    g_Player.demo_timer = 16;
    g_PauseAllowed = false;
    WpPlace(self);
    self->step = WP_ARRIVE;
    return 1;
}

// the stage's HitDetection, first in each Engine_Normal frame (5087C.c),
// i.e. before Alucard's own (src/st/wrp|rwrp/collision.c wrap it): during
// a cross warp's arrival he is put in his standing place, still, in the
// state he had on the dais (WP_SNAP). A stage load re-inits him (AluInit: func_8010E570(0)
// with no previous step = a landing / stopping animation), and placed from
// the warp entity (after his frame) he stood a frame in the air: a fall, a
// landing, its thud (warp2g-2i, Gerardo 2026-12-03)
void WarpPickPreAlucard(void) {
    if (!MOD_DUB_STATE->warpTo || g_WpSelf == NULL) {
        return;
    }
    WpPlace(g_WpSelf);
    if (WP_SNAP->magic != WP_SNAP_MAGIC) {
        return;
    }
    // his state on the dais back, before his frame (the reverse platform's
    // footing included: it comes from the warp entity's collision, not the
    // tiles; Gerardo, 2026-12-03: keep his last state, as a same-castle warp)
    PLAYER.step = WP_SNAP->step;
    PLAYER.step_s = WP_SNAP->stepS;
    g_Player.prev_step = WP_SNAP->prevStep;
    g_Player.vram_flag = WP_SNAP->vramFlag;
#if WP_CASTLE
    // (standing on the platform: what its collision sets)
    g_Player.vram_flag |= VRAM_FLAG_UNK40 | TOUCHING_GROUND;
#endif
    PLAYER.facingLeft = WP_SNAP->facingLeft;
    if (PLAYER.ext.player.anim != WP_SNAP->anim) {
        PLAYER.ext.player.anim = WP_SNAP->anim;
        PLAYER.pose = 0;
        PLAYER.poseTimer = 0;
    }
}

// held under the white from the first normal frame (g_GameStep ==
// Play_Default, Engine_Normal) until he has stood still 32 frames (any
// walk-in stop over: the fade opens on his idle stance, as a retail warp's;
// Gerardo, 2026-12-03). 1: the retail arrival (fade in from white) goes on.
static s32 WarpPickArrived(Entity* self) {
    g_Player.padSim = 0;
    g_Player.demo_timer = 16;
    g_PauseAllowed = false;
    if (g_WpArrT == 0) {
        if (WP_GAME_STEP != Play_Default || WP_ENGINE_STEP != Engine_Normal) {
            return 0;
        }
        g_WpArrT = 1;
        return 0;
    }
    // (held in place by WarpPickPreAlucard meanwhile)
    if (++g_WpArrT < 16) {
        return 0;
    }
    MOD_DUB_STATE->warpTo = 0;
    WP_SNAP->magic = 0;
    g_WpSelf = NULL;
    return 1;
}
