// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (Build C): the Select map's frame, called by DRA's
// Engine_Map instead of DrawMapCursor (include/map_note.h says where it
// lives and what SEL fills in).
// - L1 / R1 (once the map has faded in): the other castle's map, as the
//   warp picker's (func_800F2120 and SetMapOpacity with the castle bit
//   flipped); the reverse castle once any of its warp rooms was found, the
//   normal one always. The dot only on the castle the player is in. Start /
//   Select (DRA closes the map next): the player's castle again.
// - The note: ModMapNote (map_note2.c, in FntOpen's room; Triangle hides /
//   shows it there).
// Built by mods/sotn-ultimate/tools/build_map_note.sh: linked at
// MOD_MAP_ADDR, ModMapFrame first, no data or BSS; DRA's addresses from
// build/us/mod/map_note/map_dra.h (checked after DRA's final link).
#include <game.h>
#include "../../include/map_note.h"
#include "../../../../build/us/mod/map_note/map_dra.h"

#define MN_CURSOR ((void (*)(void))MN_DRAW_MAP_CURSOR)
#define MN_REPAINT ((void (*)(void))MN_FUNC_800F2120)
#define MN_OPACITY ((void (*)(s32))MN_SET_MAP_OPACITY)
#define MN_REVEAL (*(u8*)MN_G_CAN_REVEAL_MAP)

static void MnPaint(s32 castle);

void ModMapFrame(void) {
    ModMapRam* m = MOD_MAP;
    s32 here = (g_StageId & STAGE_INVERTEDCASTLE_FLAG) != 0;
    u16 tap = g_pads[0].tapped;

    if (m->magic == MOD_MAP_MAGIC) {
        if (tap & (PAD_START | PAD_SELECT)) {
            if (m->other) {
                m->other = 0;
                MnPaint(here);
            }
            m->frames = 0;
        } else if (m->frames < MOD_MAP_OPEN) {
            m->frames++;
        } else if ((tap & (PAD_L1 | PAD_R1)) &&
                   (here || g_CastleFlags[RWRP_UNLOCKS] != 0)) {
            m->other ^= 1;
            MnPaint(here ^ m->other);
        }
    }
    if (MN_REVEAL && !(m->magic == MOD_MAP_MAGIC && m->other)) {
        MN_CURSOR();
    }
    if (m->magic == MOD_MAP_MAGIC && !(tap & (PAD_START | PAD_SELECT))) {
        ModMapNote(m);
    }
}

// the map image of castle (0 normal, 1 reverse), flipped as DRA shows it
static void MnPaint(s32 castle) {
    s32 flip = castle != ((g_StageId & STAGE_INVERTEDCASTLE_FLAG) != 0);

    if (flip) {
        g_StageId ^= STAGE_INVERTEDCASTLE_FLAG;
    }
    MN_REPAINT();
    MN_OPACITY(0x40);
    if (flip) {
        g_StageId ^= STAGE_INVERTEDCASTLE_FLAG;
    }
}
