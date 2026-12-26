// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate resident module: subtitles for the voice lines no text box
// shows (Alucard's games, any balance; Voices > Subtitles,
// MOD_FLAG2_SUBTITLES).
//
// Each frame the sounds queued since the last frame (DRA's g_SfxRingBuffer,
// read with input/rumble.c's, and the voices: g_SoundCommandRingBuffer;
// ModSubScan, from input/pad.c) are looked up in the language pack's
// subtitles block (tools/gen_subtitles.py, game_mod.h MOD_SUB_PTR); a match
// shows its line for the clip's length above its speaker's head (kept inside
// the screen; low in the middle with no speaker found), the game's 8x8 font
// (texture page 0x1E, as the map's percentage) over a translucent black band.
// Nothing is read from the disc or written to VRAM. The play screen is 256
// wide: a line holds 30 characters, so a longer one is split with '\n' (two
// rows, the band grows upwards).
//
// The idea and the first version (the priest's and the familiars'
// subtitles) are the SOTN Ultimate add-on's (Gerardo, aquagon-drag); this
// one engine in the resident replaces his per-overlay copies.
//
// The lines: the familiars' and the priest's in every dub, the Script's font
// (the add-on's), the Saturn Maria fight's three spoken battle clips (Saturn
// SD_TMARI voices, Japanese in every dub) and, with the JP dub, the Librarian's
// voice-only lines and Alucard's in the shop (tools/gen_subtitles.py).
#include <game.h>
#include <sfx.h>

#include "subtitles.h"

extern s16 g_PlayingXaBgmId; // src/dra/sound.c

#define SUB_BOTTOM 189 // the band's last row with no speaker found
#define SUB_HEAD 30    // a speaker's head: rows above its position
#define SUB_FEET 34    // the band under a speaker with no room above
#define SUB_TOP 8      // the screen's rows the band keeps inside
#define SUB_LOW 224
#define SUB_ROW 9 // a text row's height
// the Librarian's visit: his menus fill the
// screen. On the Buy item / Sell gem screens the line's box version (13
// characters a row) goes in the free box beside his chair, centred on x 64
// (a 13-character band spans 8-120, the stats panel starts at 121), the
// last row 190; on his other screens (the greeting, the main menu, Tactics,
// Enemy list, Interviews, the goodbye) the whole line at the bottom, where
// the minimap was (hidden then: src/minimap/minimap.c), its last row 225
// (inside the black bars' clip, row 226)
#define SUB_BOX ((Entity*)1)
#define SUB_LOW_MID ((Entity*)2)
#define SUB_LOW_MID_BOTTOM 225
#define SUB_BOX_X 64
#define SUB_BOX_BOTTOM 190
#define SUB_OT (OTSIZE - 1)

// who says it (the band goes over that one's head)
#define SUB_W_MARIA 1     // the Saturn boss: the mod's Maria record 0x198
#define SUB_W_LIBRARIAN 2 // his chair (LIB entity 0x24: table entry 0x23)
#define SUB_W_ALUCARD 3
// the familiar: always entity 4 (its id is the familiar's own: the Faerie
// 0xD8; GDB 2026-12-11)
#define SUB_W_FAMILIAR 5
// the small box at the bottom, between the minimap's two bottom places (the
// priest: 17 characters a row)
#define SUB_W_LOW 4

// the speaker (NULL: none found)
static Entity* SubSpeaker(s32 who) {
    Entity* e;

    if (who == SUB_W_ALUCARD) {
        return &PLAYER;
    }
    if (!who) { // (no speaker: low in the middle)
        return NULL;
    }
    if (who == SUB_W_FAMILIAR) { // (always entity 4; its id is the familiar's)
        return g_Entities[4].entityId ? &g_Entities[4] : NULL;
    }
    for (e = &g_Entities[STAGE_ENTITY_START];
         e < &g_Entities[TOTAL_ENTITY_COUNT]; e++) {
        if (who == SUB_W_MARIA ? e->entityId && e->enemyId == 0x198
                               : e->entityId == 0x24) {
            return e;
        }
    }
    return NULL;
}

// a character's advance: 8 px, or the retranslation's 8 px font's while its
// pack is applied (Script = Retrans; src/pause_menu/rt_font8.c: the advances in
// the RT font room's last bytes, the glyphs in the font page's tiles from
// MOD_RT8_TILE0)
#define SUB_RT() (*(u8*)&g_ModDub.textPack == MOD_TEXT_PACK_RT)
static s32 SubAdv(u32 c) {
    c -= 0x20;
    return SUB_RT() && c < MOD_RT8_CHARS
               ? ((const u8*)(MOD_RT_FONT_END - MOD_RT8_CHARS))[c]
               : 8;
}

// (a primitive added to an OT entry is drawn before the ones added there
// earlier: the text, its shadow, the band, the draw mode they all use)
static void SubDraw(const char* t, Entity* who) {
    OT_TYPE* ot = &g_CurrentBuffer->ot[SUB_OT];
    const char* s;
    const char* e;
    SPRT* sp;
    TILE* band;
    DR_MODE* dr;
    s32 rows, w, n, x, y, k, top, cx, left, all;

    // w: the widest row, px; all: the characters
    for (s = t, rows = 1, w = 0, n = 0, all = 0;; s++) {
        if ((u8)*s > SUB_PAGE && *s != '\n') {
            n += SubAdv(*s);
            all++;
            continue;
        }
        if (n > w) {
            w = n;
        }
        if ((u8)*s <= SUB_PAGE) {
            break;
        }
        n = 0;
        rows++;
    }
    if (g_GpuUsage.sp + all * 2 > MAX_SPRT_COUNT ||
        g_GpuUsage.tile >= MAX_TILE_COUNT ||
        g_GpuUsage.drawModes >= MAX_DRAW_MODES) {
        return;
    }
    // above the speaker's head (under it when the band would leave the
    // screen's top), centred on it but kept inside the screen's sides;
    // with no speaker found, low in the middle
    n = rows * SUB_ROW + 5; // the band's height
    cx = 128;
    top = SUB_BOTTOM + 1 - n;
    if (who == SUB_LOW_MID) {
        top = SUB_LOW_MID_BOTTOM + 1 - n;
        who = NULL;
    } else if (who == SUB_BOX) {
        // the Librarian's menus fill the screen (user screenshots,
        // 2026-12-10): the line's box version (13 characters a row) in the
        // free box beside his chair, left of the stats panel and under the
        // menu's label, its last row at the floor
        cx = SUB_BOX_X;
        top = SUB_BOX_BOTTOM + 1 - n;
        who = NULL;
    } else if (who) {
        cx = who->posX.i.hi;
        top = who->posY.i.hi - SUB_HEAD - n;
        if (top < SUB_TOP) {
            top = who->posY.i.hi + SUB_FEET;
        }
        if (top + n > SUB_LOW) {
            top = SUB_LOW - n;
        }
    }
    left = cx - w / 2 - 4;
    if (left < 2) {
        left = 2;
    }
    if (left + w + 8 > 254) {
        left = 254 - w - 8;
    }
    cx = left + 4 + w / 2;    // (each row centred on the band)
    for (k = 0; k < 2; k++) { // the text, then its shadow (1 px down right)
        for (s = t, y = top + 3 + k; (u8)*s > SUB_PAGE; y += SUB_ROW) {
            for (e = s, n = 0; (u8)*e > SUB_PAGE && *e != '\n'; e++) {
                n += SubAdv(*e);
            }
            for (x = cx - n / 2 + k; s < e; x += SubAdv(*s++)) {
                if (*s == ' ') {
                    continue;
                }
                n = *s - 0x20 + (SUB_RT() ? MOD_RT8_TILE0 : 0);
                sp = &g_CurrentBuffer->sprite[g_GpuUsage.sp++];
                setSprt(sp);
                setXY0(sp, x, y);
                setWH(sp, 8, 8);
                setUV0(sp, (n & 0xF) * 8, (n >> 4) * 8);
                n = k ? 0 : 0xA0;
                setRGB0(sp, n, n, n);
                sp->clut = g_ClutIds[0x196];
                AddPrim(ot, sp);
            }
            if (*s == '\n') {
                s++;
            }
        }
    }
    band = &g_CurrentBuffer->tiles[g_GpuUsage.tile++];
    setTile(band);
    setSemiTrans(band, true);
    setRGB0(band, 0, 0, 0);
    setXY0(band, left, top);
    setWH(band, w + 8, rows * SUB_ROW + 5);
    AddPrim(ot, band);
    // the font's texture page 0x1E (blend mode 0: the band half black)
    dr = &g_CurrentBuffer->drawModes[g_GpuUsage.drawModes++];
    SetDrawMode(dr, 0, 0, 0x1E, NULL);
    AddPrim(ot, dr);
}

// the Librarian's Buy item / Sell gem screen is up: his main menu (LIB
// entity 0x26 in play: table entry 0x25, src/st/lib/e_shop.c func_us_801B15C0;
// GDB 2026-12-10) holds the row chosen (unk80: 0 Buy item, 1 Sell gem) from the
// choice (step 5) until the screen closes (step 12)
static s32 SubBuySell(void) {
    Entity* e;

    for (e = &g_Entities[STAGE_ENTITY_START];
         e < &g_Entities[TOTAL_ENTITY_COUNT]; e++) {
        if (e->entityId == 0x26) {
            return e->step >= 5 && e->step <= 12 &&
                   e->ext.et_801B15C0.unk80 < 2;
        }
    }
    return 0;
}

// a voice's line (SUB_VOICE): waits for its stream (up to 3 s), then lasts as
// long as it: g_PlayingXaBgmId is its config index while it plays. 0: not
// drawn this frame
static u8 g_SubOn = 0;
static s32 SubVoice(void) {
    s32 on = g_PlayingXaBgmId == g_SubId - 0x300;

    if (g_SubTimer == SUB_VOICE) {
        g_SubOn = 0; // (a new line)
    }
    if (g_SubOn) {
        if (!on) {
            g_SubTimer = 0;
        }
        return on;
    }
    if (on) {
        g_SubOn = 1;
        g_SubTimer = SUB_VOICE; // (the pages count from here)
        return 1;
    }
    if (--g_SubTimer < SUB_VOICE - 180) {
        g_SubTimer = 0;
    }
    return 0;
}

// each frame: the line shown (resident.c ModResFrame)
void ModSubtitles(void) {
    if (!g_SubTimer) {
        return;
    }
    if (g_GameState != Game_Play || !MOD_SUBS_ON()) {
        g_SubTimer = 0;
        return;
    }
    // (the menus and the map: held, not drawn)
    if (g_GameStep != Play_Default || g_GameEngineStep != Engine_Normal) {
        return;
    }
    if (g_SubFrames == SUB_VOICE && !SubVoice()) {
        return;
    }
    g_SubTimer--;
    if (g_SubWho == SUB_W_LOW) {
        SubDraw(ModSubPage(), SUB_LOW_MID);
    } else if (!g_SubShop) {
        SubDraw(ModSubPage(), SubSpeaker(g_SubWho));
    } else if (g_SubBox && SubBuySell()) {
        SubDraw(g_SubBox, SUB_BOX);
    } else {
        SubDraw(ModSubPage(), SUB_LOW_MID);
    }
}
