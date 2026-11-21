// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate: included by mods/sotn-ultimate/src/menu/sysopt.c (step 7)
// The pause menu's sixth row, "Bestiary" (Alucard games, from the start):
// the Librarian's monster list on a pause menu screen, in the Familiars
// box's window. DRA calls in through three stubs (src/config_us.h, header
// entries 16, 20 and 24): ModBestMain draws the main box's rows plus this
// one, ModBestInput is the main box's input (six rows; X on Bestiary enters
// MOD_STEP_BEST), ModBestDraw draws the screen (or the Familiars one).
// The screen itself (the list, the enemy pages, their description and
// picture loads: src/menu/bestiary.c) is not here: the Extra settings code
// and Ultimate v1.5's third hand fill ARC_F2.BIN. ModBestDraw reads it from
// the disc into the familiar's code area (bestiary_blob.h) when the
// Bestiary opens, and the menu's exit loads the familiar again
// (g_ServantLoaded = 0, as a Dub change does).
#include "bestiary_blob.h"

void func_800F8754(MenuContext* ctx, s32 x, s32 y);
void MenuFamiliarsDraw(MenuContext* ctx);
extern CdFile g_LbaBinDemokey; // src/dra/cd.c (the load borrowed)
extern s32 g_ServantLoaded;

// kept between visits (the screen's file is read again each time)
static ModBestShared g_BestSh = {0, 0, 0, 0, 0};
static s32 g_BestRead = 0; // 1 while the screen's file is being read
static s32 g_BestOvl0 = 0; // g_LoadOvlIdx before that read

void ModBestMain(MenuContext* ctx, s32 x, s32 y) {
    MenuContext* box = &g_Menus[MENU_DG_FAMILIARS];

    func_800F8754(ctx, x, y);
    D_8013784C = 0;
    // the menu was closed (Start) on the Bestiary: its window is still up
    // when the menu opens again (no exit step hides it)
    if (g_MenuStep == MENU_STEP_OPENED && (box->unk1C == 0 || box->unk1C == 3)) {
        box->unk1C = 2; // (the page resets when the Bestiary opens)
    }
    // centred in the 76 px box, as the other rows
    MenuDrawStr(g_BestName, x + 38 - BEST_NAME_W / 2, y + 84, ctx);
}

void ModBestInput(s32* nav, u8 nOptions, u32 type) {
    MenuContext* box = &g_Menus[MENU_DG_FAMILIARS];

    MenuHandleCursorInput(nav, BEST_ROW + 1, type);
    // X: the screen (MENU_STEP_OPENED then hides the main box and plays the
    // confirm sound, as it does for a changed step)
    if (*nav == BEST_ROW && (g_pads[0].tapped & PAD_CROSS)) {
        box->unk1C = 3; // MenuShow
        box->unk1D = 0;
        g_MenuStep = MOD_STEP_BEST;
        g_BestSh.own = 1;
        g_BestSh.page = 0; // (a page left open by a Start exit)
        g_BestSh.fresh = 1;
    }
}

// the screen's file: read into MOD_BEST_ADDR (src/dra/cd.c sends
// MOD_BEST_OVL there), as charmenu.c's (menu_mod_charmenu.h)
static void BestFile(void) {
    if (g_CdStep != CdStep_None || g_IsUsingCd) {
        return;
    }
    if (g_BestRead) {
        g_BestRead = 0;
        MOD_DUB_STATE->bestBusy = 0;
        g_LoadOvlIdx = g_BestOvl0;
        g_LbaBinDemokey.size = 0x2000; // (the title demo's key file)
        return; // (its magic is checked again next frame)
    }
    MOD_BEST_BLOB->magic = 0;
    g_ServantLoaded = 0; // (its code is gone: the menu's exit reads it again)
    g_BestOvl0 = g_LoadOvlIdx;
    g_LbaBinDemokey.size = MOD_BEST_SIZE;
    g_LoadOvlIdx = MOD_BEST_OVL;
    g_LoadFile = CdFile_DemoKey;
    g_CdStep = CdStep_LoadInit;
    g_BestRead = 1;
    MOD_DUB_STATE->bestBusy = 1; // (DRA's Start waits: src/dra/menu.c)
}

void ModBestDraw(MenuContext* ctx) {
    if (g_MenuStep != MOD_STEP_BEST) {
        if (g_MenuStep == MENU_STEP_FAMILIAR_INIT ||
            g_MenuStep == MENU_STEP_FAMILIAR_INIT + 1) {
            g_BestSh.own = 0;
        }
        if (!g_BestSh.own) {
            MenuFamiliarsDraw(ctx);
        }
        return;
    }
    if (g_BestRead || MOD_BEST_BLOB->magic != MOD_BEST_MAGIC) {
        BestFile();
        return;
    }
    MOD_BEST_BLOB->screen(ctx, &g_BestSh);
}
