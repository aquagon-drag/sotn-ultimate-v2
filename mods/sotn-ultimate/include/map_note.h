// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (Build C): the Select map's note (the area's name by
// Script and the % explored, top left) and L1 / R1 between the castles.
//
// - The code is over main.exe's debug font functions, which showed nothing
//   on US: FntOpen returns -1 at once (so DRA's SetDumpFnt does nothing and
//   FntPrint, finding no stream, writes nothing) and FntFlush returns at
//   once; the rest of their bodies is ours: ModMapNote (map_note2.c) at
//   MOD_MAP_ADDR2..MOD_MAP_END2 (FntOpen's), ModMapFrame (map_note.c) at
//   MOD_MAP_ADDR..MOD_MAP_END (FntFlush's). DRA's Engine_Map calls
//   ModMapFrame every frame instead of DrawMapCursor. ModMapFill
//   (map_note3.c), which SEL calls at every game start, is over the never
//   called SsUtKeyOn / SsUtKeyOff (MOD_MAP_ADDR3..MOD_MAP_END3), its helpers
//   ModMapBand / ModMapPct (map_note4.c) over SsUtPitchBend ... SsUtGetVVol
//   (MOD_MAP_ADDR4..MOD_MAP_END4).
// - Its RAM (ModMapRam) is in the debug font's sprite buffer, 0x80033E10 on
//   (nothing writes it now): BSS, so SEL fills it at every game start (2C048_mod_player_select.h
//   ModMapNames): the names of each Script per stage id (boss stages: their
//   area's; generated tables in build/us/mod/map_names.h), the warp rooms'
//   areas, the menu context the text is drawn with. The warp stages' room
//   entity sets warpRoom (warp_picker.h).
// docs: next-features-plan.md §5, ram-and-space-reserves.md
#ifndef MAP_NOTE_H
#define MAP_NOTE_H
#define MOD_MAP_NOTE
#define MOD_MAP_ADDR 0x80011710  // ModMapFrame (FntFlush + 0x14: .text is 16-aligned)
#define MOD_MAP_END 0x8001195C   // FntPrint
#define MOD_MAP_ADDR2 0x80011440 // ModMapNote (FntOpen + 0x10)
#define MOD_MAP_END2 0x800116FC  // FntFlush
#define MOD_MAP_ADDR3 0x80025F10 // ModMapFill (SsUtKeyOn + 8, 16-aligned)
#define MOD_MAP_END3 0x800264A0  // SsUtKeyOff's end
#define MOD_MAP_ADDR4 0x80026960 // ModMapBand, ModMapPct (SsUtPitchBend + 0xC;
                                 // SsUtKeyOffV before it is the resident's: xa_loop.c)
#define MOD_MAP_END4 0x80026D4C  // SsUtGetVVol's end
#define MOD_MAP_RAM 0x80033E10  // after the warp picker's WP_SNAP
#define MOD_MAP_RAM_END 0x80035E18
#define MOD_MAP_MAGIC 0x4E50414D // "MAPN"
#define MOD_MAP_STAGES 0x50
#define MOD_MAP_POOL 0x1000
#define MOD_MAP_OPEN 16 // frames before L1 / R1 (the fade-in takes 8)

typedef struct {
    u32 magic;  // MOD_MAP_MAGIC once SEL filled it
    s32 other;  // the other castle's map is shown
    s32 frames; // frames since the map opened (to MOD_MAP_OPEN)
    MenuContext ctx;
    u8 warpArea[6]; // the warp rooms' areas (normal castle ids)
    u8 warpRoom;    // the warp room the player is in + 1 (the warp stages)
    u8 hidden;      // Triangle hid the note (kept until a reset: BSS)
    u16 tab[3][MOD_MAP_STAGES]; // [Script][stage]: name offset in this (0: none)
    u8 pct[16];
    u8 pool[MOD_MAP_POOL]; // "line 1" 0xFF 0 "line 2" 0xFF 0 (_S codes)
} ModMapRam;
#define MOD_MAP ((ModMapRam*)MOD_MAP_RAM)

void ModMapFrame(void);
void ModMapNote(ModMapRam* m);
void ModMapFill(const void* list, const u8* rtPlaces);
void ModMapBand(s32 x0, s32 y0, s32 x1, s32 y1);
const u8* ModMapPct(ModMapRam* m);
s32 ModMapLine(const u8* s, s32 x, s32 y, MenuContext* ctx);
#endif
