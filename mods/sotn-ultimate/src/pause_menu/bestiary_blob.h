// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: what sysopt.c (bestiary_menu.h, resident) and the
// Bestiary's screen (bestiary.c, read from the disc when it opens) share.
// The screen's file is the last part of BIN/ARC_F2.BIN
// (mod/addon.h OFF_BIN_BESTIARY, build_bestiary.sh), read by DRA's demo-key
// load with g_LoadOvlIdx = MOD_BEST_OVL (src/dra/cd.c sends it to
// MOD_BEST_ADDR) and MOD_BEST_ALU_SIZE bytes. MOD_BEST_ADDR is the familiar's
// code (0x80170000-0x80179FFF, Alucard's weapons after it): nothing runs it
// while the menu is open.
#ifndef BESTIARY_BLOB_H
#define BESTIARY_BLOB_H
#define MOD_BEST_ADDR 0x80170000
#define MOD_BEST_MAGIC 0x54534542 // "BEST"
#define MOD_BEST_MAGIC_STR "0x54534542"
typedef struct {
    s32 own;  // the shared window is the Bestiary's (to the next Familiars)
    s32 page; // 1: an enemy's page
    s32 cur;  // the list's cursor
    s32 top;  // its first row shown
    s32 fresh; // the Bestiary was just entered (ModBestInput)
} ModBestShared;
typedef struct {
    u32 magic;
    void (*screen)(MenuContext* ctx, ModBestShared* sh);
} ModBestBlob;
#define MOD_BEST_BLOB ((ModBestBlob*)MOD_BEST_ADDR)

#define MENU_DG_MAIN 0
#define MENU_DG_BG 1
#define MENU_DG_FAMILIARS 15
#define MENU_STEP_OPENED 0x10
#define MENU_STEP_FAMILIAR_INIT 0x70
#define MOD_STEP_BEST 0x7F
#define BEST_ROW 5 // the main box's sixth row (exit.c: Quit after it)

static const char g_BestName[] = _S("Bestiary");
// (a macro: a function here would come before bestiary.c's header)
#define BEST_RT() (*(u8*)&MOD_DUB_STATE->textPack == MOD_TEXT_PACK_RT)
// "Bestiary"'s width: the RT 8 px font's under Retrans (BEST_RT_W, from
// text_rt.py by the build scripts)
#define BEST_NAME_W (BEST_RT() ? BEST_RT_W : 64)
#endif
