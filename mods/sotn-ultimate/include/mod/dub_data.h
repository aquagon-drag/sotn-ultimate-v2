// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate: the JP dub tables, dub texts, grates (g_ModDub). Part of
// game_mod.h (included in place there, which include/game.h includes at file
// scope): not included on its own The JP dub's tables are SEL rodata (no room
// in DRA): SEL copies them into g_ModDub.jp every frame its menu runs
// (src/st/sel/2C048.c Update), which every way into a game passes (new game,
// the prologue, load, after the ending or a game over); DRA plays the JP
// versions only once magic is set
#define MOD_JP_MAGIC 0x4A504455
#define MOD_JP_XA_MAX 256
#define MOD_JP_SFX_MAX 28
typedef struct {
    u32 magic;
    u32 xaBase; // the JP streams' first sector (repack_xa.py --dub-jp)
    // the stage / familiar banks whose JP clips differ from the PSP's:
    // {the PSP bank (its SFX_PSP.BIN sector + 1, as lba_stage.c / cd.c
    // keep it), the JP one: its sector in BIN/JP_SD.BIN + 1, or 0xFFFF =
    // the retail bank}; {0, 0} ends (mods/sotn-ultimate/tools/gen_psp_sfx.py
    // --set jp)
    u16 sfx[MOD_JP_SFX_MAX][2];
    u8 xaBits[60]; // as g_ModPspXaBits, over the same ids
    // per set bit: sector - xaBase (bits 0-14), unk228 (15-25), file (26-31)
    u32 xa[MOD_JP_XA_MAX];
} ModJpDubTable;
// (the menu text follows the Script: the add-on's text packs, mod/addon.h)
#define MOD_GRATE_MAX 128
#define MOD_GRATE_MAGIC 0x47520000
// DRA's dead VSync-effect buffers (4 KB, src/dra/47BB8.c)
typedef struct {
    u32 cfg[4]; // ModXaConfig's redirected XaMusicConfig
    ModJpDubTable jp;
    u32 textPack; // MOD_TEXT_TAG of the text pack applied (mod/addon.h)
    u8 textOvfB[MOD_TEXT_OVF_B_LEN];
    u8 textOvfA[MOD_TEXT_OVF_A_LEN];
    // DRA's StoreSaveData, set every frame (game_handlers.c UpdateGame):
    // SEL's saves go through it (save_mgr.h)
    void* storeSave;
    // the castle-access hook's room key and scan countdown
    // (src/pause_menu/game_handlers_mod_access.h): here, not in DRA's BSS, so
    // g_ModDub keeps the address SEL writes to
    u32 accessRoom;
    s32 accessScan;
    // the pause menu open is Richter's / a Maria's, and where its file is
    // (src/pause_menu/menu_mod_charmenu.h: 0 not asked, 1 reading, 2 done)
    u8 charMenu;
    u8 charMenuLoad;
    // their Extra settings changed the costume / version: 1 to load (the
    // menu's exit), 2 loading, 3 loaded (src/pause_menu/menu_mod_charmenu.h
    // ModCharSwapLoad / ModCharSwap)
    u8 charSwap;
    u8 pauseHold; // frames START held while paused (src/dra/5087C.c)
    // the pause menu's Bestiary (src/bestiary/bestiary_row.c): a read of
    // its file or a page's picture running (Start waits), and the main
    // box's row count (game_mod.h MOD_MAIN_ROWS: set by the resident)
    u8 bestBusy;
    u8 mainRows;
    // a cross-castle warp's room + 1 until the other warp stage's entity
    // takes it (src/castle/warp_picker.h; add-on)
    u8 warpTo;
    // a costume / version swap changes the Entrance's song: 1 to switch
    // (set by their pause menu, charmenu.c), 2 the stage's bank
    // reloading (src/characters/shared/char_banks.c ModCharSwapMusic)
    u8 swapMusic;
    // the grate tiles the castle-access hook took out (they are the stage
    // overlay's own room data: out until the stage reloads), with their
    // tiles, so a switch to Classic (src/pause_menu/charmenu.c PopBalance) puts
    // them back: grateStage = MOD_GRATE_MAGIC | the stage they are in
    u32 grateStage;
    u32 grateCount;
    struct {
        u16* p;
        u16 v;
        u16 pad;
    } grate[MOD_GRATE_MAX];
    u8 unused[4096 - 16 - sizeof(ModJpDubTable) - 4 - MOD_TEXT_OVF_B_LEN -
              MOD_TEXT_OVF_A_LEN - sizeof(void*) - 16 - 8 - MOD_GRATE_MAX * 8];
} ModDubState;
extern ModDubState g_ModDub;
