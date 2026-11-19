// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate: included by include/game.h (at file scope, in place)
// Inventory capacity. NUM_HAND_ITEMS / NUM_BODY_ITEMS stay the retail counts
// because stage data encodes body items as NUM_HAND_ITEMS + id (pickups,
// drops, shops); the arrays below can hold more.
// Saturn port: the Saturn's 7 new hand items and 3 new body items (the
// Saturn's 2 plus Glaring Cloth, which there replaces Crystal cloak). The
// arrays grow in place like on the Saturn; to keep PlayerStatus at 0x334
// bytes (D_80097C98 follows it), the US-unused stats of the two JP-only
// familiars are dropped. Every field from saveName on moves by 0x14:
// mods/sotn-ultimate/tools/patch_status_asm.py fixes the asm-only users.
#define HAND_ITEMS_CAP 176
#define BODY_ITEMS_CAP 93
#define FAMILIARS_STORED FAM_STATS_YOUSEI
// New body items, appended after the retail ones so retail IDs never move.
// Every body slot up to BODY_ITEMS_CAP has a g_AccessoryDefs record.
#define ITEM_GLARING_CLOTH (NUM_BODY_ITEMS + 0)
#define ITEM_RAINBOW_MANTLE (NUM_BODY_ITEMS + 1)
#define ITEM_SONG_LYRICS_CARD (NUM_BODY_ITEMS + 2)
// New hand items take ids 169..175, like on the Saturn, which inserted them
// in front of the 48 nameless special-attack records (retail 169..216). Those
// move up by MOD_SPECIAL_SHIFT (see MOD_SPECIAL) and the Saturn's 4 new
// special records follow at 224..227: g_EquipDefs has MOD_NUM_EQUIP_DEFS
// records (mods/sotn-ultimate/tools/gen_saturn_items.py writes
// equipment_mod.h).
#define ITEM_SMELLY_RICE (NUM_HAND_ITEMS + 0)
#define ITEM_DELICIOUS_MEAL (NUM_HAND_ITEMS + 1)
#define ITEM_SIGNED_PENCIL_BOARD (NUM_HAND_ITEMS + 2)
#define ITEM_ALUCARD_SPEAR (NUM_HAND_ITEMS + 3)
#define ITEM_WOODLAND_SHIELD (NUM_HAND_ITEMS + 4)
#define ITEM_ASTRAL_DAGGER (NUM_HAND_ITEMS + 5)
#define ITEM_DOUBLE_BLADE_AXE (NUM_HAND_ITEMS + 6)
#define MOD_SPECIAL_SHIFT (HAND_ITEMS_CAP - NUM_HAND_ITEMS)
#define MOD_SPECIAL(retailId) ((retailId) + MOD_SPECIAL_SHIFT)
#define MOD_NUM_EQUIP_DEFS 228
// Pickups and drops use combined ids: hand id, or NUM_HAND_ITEMS + body id.
// New hand items can't use 169.. there (those are body items), so they get
// combined ids from MOD_DROP_HAND_BASE on (ITEMDROP = 0x80 + combined).
#define MOD_DROP_HAND_BASE (NUM_HAND_ITEMS + BODY_ITEMS_CAP)
// The Saturn's new weapons (weaponId 60-63) are in BIN/WEAPON2.BIN
// (src/dra/cd.c, mods/sotn-ultimate/tools/build_saturn_weapons.sh)
#define MOD_FIRST_WEAPON2 60
// Meal ticket pickups carry an equip id in 7 bits; the new foods use these
// codes instead (src/weapon/w_021.c), equip ids 126/127 are never food
#define MOD_MEAL_TICKET_NEW 126
// The Saturn's new stages take unused stage slots (normal / inverted castle
// pairs must be X / X | 0x20). Underground Garden = 0x11, built as the unused
// TE1 disc files (mods/sotn-ultimate/tools/build_gdn.sh).
#define MOD_STAGE_GDN 0x11
// Saturn port: the Cursed Prison (Saturn STAGE_16), in the unused stage
// slot 0x10 (STAGE_NO0_ALT, referenced nowhere), built as the TE2 files
#define MOD_STAGE_PRS 0x10
// Saturn port: the inverted castle's pair (RSTAGE15 / RSTAGE16), forced to
// X | STAGE_INVERTEDCASTLE_FLAG: the shared teleport table serves both
// castles. Soul Prison = 0x30 (TE4 files,
// mods/sotn-ultimate/tools/build_rprs.sh), Hell Garden = 0x31 (TE3 files,
// mods/sotn-ultimate/tools/build_rgdn.sh). lba rows 0x30/0x31 were unused
// fillers.
#define MOD_STAGE_RPRS 0x30
#define MOD_STAGE_RGDN 0x31
#if MOD_STAGE_RPRS != (MOD_STAGE_PRS | STAGE_INVERTEDCASTLE_FLAG) ||           \
    MOD_STAGE_RGDN != (MOD_STAGE_GDN | STAGE_INVERTEDCASTLE_FLAG)
#error "the inverted stages must be the normal ones | 0x20"
#endif
// The Hell Garden (MOD_STAGE_RGDN) exists on the disc (was used by the old
// Saturn-stage Library card test chain; unused now)
#define MOD_HAS_RGDN
// New teleports (D_800A245C in src/dra/5087C.c), appended after the 131
// retail ones (0x00..0x82; src/dra/5087C.c asserts the count). As on the
// Saturn: Castle Entrance shaft (2,44) and the warp room (2,45) lead into the
// Garden, and back.
#define MOD_TP_FIRST 0x83
#define MOD_TP_NP3_TO_GDN 0x83
#define MOD_TP_GDN_TO_NP3 0x84
#define MOD_TP_GDN_TO_WRP 0x85
#define MOD_TP_WRP_TO_GDN 0x86
// the Cursed Prison's links (Saturn teleports 0x49..0x4C)
#define MOD_TP_NO4_TO_PRS 0x87
#define MOD_TP_PRS_TO_NO4 0x88
#define MOD_TP_NO0_TO_PRS 0x89
#define MOD_TP_PRS_TO_NO0 0x8A
// the first visit's Entrance (NO3) shaft into the Garden (the Saturn's
// STAGE_0X has the shaft too)
#define MOD_TP_NO3_TO_GDN 0x8B
// Test aid: the Library card warps along the game's dialogue scenes instead
// (off normally; src/dra/5087C.c ModDlgWarp, list in test_checklist.md
// "Dialogue warp chain"). Hold L2 during the card's flash to repeat the last
// stop, R2 to go back one. Turn it OFF before any release build.
#include "mod_ptbr_build.h"
// test aids (warp chain, cards, gift): OFF since 2026-11-17 (the user: the
// whole game is tested; DRA needed the room for the Richter / Maria
// Classic balance and the held-START menu)
// #define MOD_SATURN_STAGE_TEST
// Test aid, with MOD_SATURN_STAGE_TEST: the Library card walks the areas
// with a first-visit name banner instead of the dialogue scenes, the
// banners' "seen" flags cleared at each warp (src/dra/5087C.c)
// #define MOD_TEST_AREA_NAMES // off
#if defined(MOD_SATURN_STAGE_TEST)
// its arrival teleports that no retail one covers
#define MOD_TP_DLG_FERRY1 0x8C // Underground Caverns room 25, west lake
#define MOD_TP_DLG_FERRY2 0x8D // Underground Caverns room 23, east lake
#define MOD_TP_DLG_DAI 0x8E    // Royal Chapel room 0 (Maria), right door
#define MOD_TP_DLG_NZ0 0x8F    // Alchemy Lab room 1 (Maria), right edge
#define MOD_TP_END 0x90
#else
#define MOD_TP_END 0x8C
#endif
// Test aid: loading a save adds the new items that work so far
// (src/save_mgr.h ModItemsTestGift). Off for normal builds.
// #define MOD_SATURN_ITEMS_TEST // test item gift: off

// Test aid (this branch only, never merged): reach the ending fast. Loading
// a file in SEL's file menu with L1+R1 held until the game starts puts
// Alucard in the Dracula fight room of the inverted castle (RBO6 room
// (31,30), the arrival of teleport 0x08) with the good route's flags and
// Dracula's HP at 1 (ModTestEnding, mods/sotn-ultimate/src/menu/
// sel_text_cd.c: it runs from SEL's text reader area, SEL's .text is full).
// No stats are set: use the "Max stats" cheat. Without L1+R1 the load is
// normal; the save keeps its own Ending option.
#define MOD_TEST_ENDING_SHORTCUT

// The cut Outer Wall "Ghost" (flaming skull, record 0xB1, NO1 entity 0x51,
// src/st/no1/unk_54400.c): no retail room places it. On: NO1 room 13 (the
// tower, layout 14, src/st/no1/mod_layout.h from
// mods/sotn-ultimate/tools/gen_mod_layouts.py) gets three of them, and each
// appears only in some weathers (g_CastleFlags[NO1_WEATHER]: params bits 0-2
// = rain / clear / fog), plus the name "Ghost Skull"
// (mods/sotn-ultimate/tools/gen_menu_text.py; retail has another Ghost,
// 0x09C) and a Librarian entry No.165 at the end of the list (bit 164, set by
// NO1's src/st/collision.h; text mods/sotn-ultimate/tools/
// gen_saturn_bestiary.py, picture BIN/MONSTER2.BIN record 19 from
// mods/sotn-ultimate/tools/ghost_portrait.py). Comment out to get NO1 exactly
// as before (and no name, no list entry).
// #define MOD_OUTER_WALL_GHOST // the Ghost Skull: off

// Soul Prison Wight, PS1-style effects
// (mods/sotn-ultimate/src/enemies/e_mod_wight.h, palettes from
// mods/sotn-ultimate/tools/wight_ps1.py via rprs_assets.py). SPIRIT: the death
// spirit is the Wight's own standing frame in yellow, additive and stretched
// the Saturn's way, instead of the Saturn's low-res frame 71 polygon. GLOW:
// the olive spirit layer of its sprites (palette indices 14/15) becomes an
// additive pulsing yellow copy of the frame.
#define MOD_WIGHT_PS1_SPIRIT
#define MOD_WIGHT_PS1_GLOW
// Underground Garden / Hell Garden: the PS1 Castle Entrance's art for their
// stairs and stonework (the Saturn art narrowed to 256 px makes them uneven):
// mods/sotn-ultimate/tools/gdn_tile_swap.py, the chosen cells in
// mods/sotn-ultimate/tools/gdn_ps1_tiles. Read by the asset tools only.
#define MOD_GDN_PS1_TILES
// Cursed Prison / Soul Prison: their staircases (step teeth, rim, stringer)
// drawn from the PS1 Underground Caverns' stairs and recoloured into each
// cell's palette, and the Prison corridor's ceiling slopes from the Soul
// Prison's clean floor slopes:
// mods/sotn-ultimate/tools/gdn_tile_swap.py with the cells in
// mods/sotn-ultimate/tools/prs_ps1_tiles. Read by the asset tools only.
#define MOD_PRS_PS1_TILES
#include "mod_ptbr_build.h"
#if defined(MOD_PTBR)
#define MOD_PTBR_BLOB ((u32*)0x801F0000)
#define MOD_PTBR_MAGIC 0x31425450
#define MOD_PTBR_MAX 0x7800
#define MOD_PTBR_CODE 0x801F0090
#define MOD_PTBR_TEXT_PT()                                                     \
    (MOD_PTBR_BLOB[1] == MOD_PTBR_MAGIC && !MOD_PTBR_BLOB[2])
#endif
// The Saturn's New Game character select (src/st/sel/2C048.c): Maria's
// portrait, and she can be chosen.
#define MOD_SATURN_MARIA
// START skips any dialogue / cutscene from a fresh game.
// Retail allows the skip only once the scene's "seen" bit in
// g_Settings.D_8003CB04 is set (or g_GameClearFlag); the Saturn discs use the
// same rule. Those bits are read ONLY by the skip checks (every stage, boss
// and ST0 cutscene, C and asm), so DRA starts with all of them set instead of
// 0 (boot init in 42398.c, new game / Richter init in 5F60C.c); loading a
// save ORs the saved bits in (save_mgr.h), so they stay set. The skip runs
// the rest of the script in fast mode, so scene results stay the same.
// Saves keep the bits (harmless: they only allow the skip).
#define MOD_SKIP_ANY_CUTSCENE
#define MOD_ALL_SCENES_SEEN 0xFFFFFFFF
// Richter's alternate costume (the character select's Richter "Saturn"
// version). Stored in g_Status.D_80097C40, which only Alucard
// (Muramasa kill count) and Maria (second subweapon) use, so it survives a
// Richter-mode save/load without changing the save layout. SEL writes it on
// every Richter start (0 = normal costume, also on the retail "RICHTER" name
// path); the prologue's Richter plays in Alucard's game, so it never matches
// there. src/dra/cd.c loads BIN/RIC2.BIN
// (mods/sotn-ultimate/tools/build_ric2.py) instead of RIC.BIN when it is set:
#define MOD_RIC_COSTUME2_MAGIC 0x32434952 // "RIC2"
#define MOD_RIC_COSTUME2()                                                     \
    (g_PlayableCharacter == PLAYER_RICHTER &&                                  \
     g_Status.D_80097C40 == MOD_RIC_COSTUME2_MAGIC)
// Per-game mod choices made on the character select, kept in
// g_Status.saveName[11]: saveName is 12 bytes but only 0..9 are ever
// written (SEL's name entry writes 0..7 and zeroes 8/9, name changes strcpy
// at most 9 bytes) or read (the save summary copies 0..9), and new-game
// setup (InitStatsAndGear) never clears it, so it survives from SEL into the
// game and through save/load (whole PlayerStatus; the retail/SAT1 save
// converters copy saveName..D_80097C40 as is) without changing the save
// layout. Retail saves hold 0 there. SEL writes the byte on every new game.
#define MOD_STATUS_FLAGS g_Status.saveName[11]
// A second flags byte, g_Status.saveName[9] (same reasoning: SEL's name
// entry zeroes bytes 8 and 9 on every new game, so it is 0 before the Player
// Select sets it; every name strcpy writes at most byte 8; the save
// converters copy saveName..D_80097C40 as is; the card header's file name
// stops at byte 7 and the file list's name summary at the NUL in byte 8; the
// save summary copies byte 9 into info.name but never reads it). Retail and
// older mod saves hold 0, so every flag below clear = the behaviour before it
// existed. Written by the Player Select (every character) and, in Alucard
// games, the System screen's popup (mods/sotn-ultimate/src/menu/sysopt.c).
#define MOD_STATUS_FLAGS2 g_Status.saveName[9]
#define MOD_FLAG2_ENDING_PSP 0x01    // ending theme: PSP "Mournful Serenade"
#define MOD_FLAG2_SCRIPT_RETRANS 0x02 // script and font: fan retranslation
#define MOD_FLAG2_SUBTITLES 0x04     // subtitles for the voice-only lines
// Script = PSP (the PSP port's text with every dub). Script = PS1 is both
// script bits clear, so saves made before the Script left the Dub (their
// "Default") load as PS1 (Gerardo, 2026-11-20)
#define MOD_FLAG2_SCRIPT_PSP 0x08
#define MOD_FLAG2_SCRIPTS (MOD_FLAG2_SCRIPT_RETRANS | MOD_FLAG2_SCRIPT_PSP)
#define MOD_ENDING_PSP() (MOD_STATUS_FLAGS2 & MOD_FLAG2_ENDING_PSP)
#define MOD_SCRIPT_RETRANS() (MOD_STATUS_FLAGS2 & MOD_FLAG2_SCRIPT_RETRANS)
#define MOD_SCRIPT_PSP() (MOD_STATUS_FLAGS2 & MOD_FLAG2_SCRIPT_PSP)
#define MOD_SUBTITLES_ON() (MOD_STATUS_FLAGS2 & MOD_FLAG2_SUBTITLES)
// Ending = PSP: the staff roll (src/st/sel/cutscene.c func_801B79D4) is the PS1
// table without the three blocks that credit "I Am the Wind" (SEL's
// cutscene_credits_psp, gen_credits_psp.py) and scrolls slower, to last as
// long as "Mournful Serenade" (276.0 s). The PS1 roll counts ticks (76 a
// line, +24 an ENTRY, +48 a SECTION, 1 px per 4 ticks); this one counts
// pixels (the same 19 / +6 / +12 px, so the layout is the PS1's whatever the
// speed) and one px takes 6, 5, 5, 5 ticks (5.25 on average, like the PSP's
// own {6,5,6,5}); the END wait is in ticks (the roll does not scroll then).
// tools/check_credits_roll.py simulates both rolls and parses these.
#define MOD_CREDITS_PSP_LINE 19
#define MOD_CREDITS_PSP_ENTRY 6
#define MOD_CREDITS_PSP_SECTION 12
#define MOD_CREDITS_PSP_PERIOD_LONG 6
#define MOD_CREDITS_PSP_PERIOD_SHORT 5
#define MOD_CREDITS_PSP_END_TICKS 1474
// where the table lives: SEL's dead config copy (src/st/sel/config_us.c) from
// file offset 0x25FC, MOD_CREDITS_PSP_AREA bytes reserved (the table is 1397;
// gen_credits_psp.py / the build refuse a bigger one). The text packs start at
// 0x3000, so 0x25FC + AREA .. 0x3000 stays free.
#define MOD_CREDITS_PSP_AREA 0x5A0
// Saturn port: Alucard sprinting with the Godspeed Shoes (his sprint runs
// in player step 0x13 = Player_FlameWhip, the same number as on the
// Saturn). The Saturn's doors open in that step too (warp 0x060DEEB8).
#define MOD_SPRINTING()                                                        \
    (PLAYER.step == 0x13 && g_PlayableCharacter == PLAYER_ALUCARD)
#define MOD_FLAG_BOSS_RIC_SATURN 1 // Alucard game: boss Richter's Saturn look
#define MOD_FLAG_MARIA_PSP 2       // Maria game: PSP version (BIN/MARIA2.BIN)
#define MOD_BOSS_RIC_SATURN()                                                  \
    (g_PlayableCharacter == PLAYER_ALUCARD &&                                  \
     (MOD_STATUS_FLAGS & MOD_FLAG_BOSS_RIC_SATURN))
#define MOD_MARIA_PSP() (MOD_STATUS_FLAGS & MOD_FLAG_MARIA_PSP)
// the PSP Maria's prize drops as on the PSP (its e_collect.h): the cross,
// stopwatch, rebound stone and agunea drops (items 16, 18, 20, 22) are
// small hearts (item 0); the others show her own subweapons
// (mods/sotn-ultimate/src/maria_psp/ mar2.c swaps their frames)
#define MOD_MARIA_PSP_NO_SUBWPN(id)                                            \
    (MOD_MARIA_PSP() && (id) >= 16 && (id) < 23 && !((id) & 1))
// Alucard game: the PSP Maria fight in the Castle Center (src/dra/cd.c
// loads BIN/CENP.BIN, mods/sotn-ultimate/tools/build_cenp.sh, instead of
// CEN.BIN)
#define MOD_FLAG_MARIA_BOSS_PSP 4
#define MOD_MARIA_BOSS_PSP()                                                   \
    (g_PlayableCharacter == PLAYER_ALUCARD &&                                  \
     (MOD_STATUS_FLAGS & MOD_FLAG_MARIA_BOSS_PSP))
// her PSP stats where the PSP's own record (PSP dra.bin enemy 0x190 "Maria
// Renard") differs from the mod's 0x198 (the Saturn boss's, HP 400 on both,
// weak DARK on both, no exp or drops): the CENP fight's damage (cen_psp/
// mod_cenp.c CenpDealDamage) and the Library page (lib/e_shop.c); her
// contact attack 25 is mod_cenp.c CENP_ATTACK
#define MOD_PSP_MARIA_ENEMY 0x198
#define MOD_PSP_MARIA_LEVEL 46
#define MOD_PSP_MARIA_DEFENSE 10
#define MOD_PSP_MARIA_STRONG 0x1000 // ELEMENT_HOLY
#define MOD_PSP_MARIA_IMMUNE 0x0200 // ELEMENT_STONE
// PSP dub toggle (Player Select, every character): bit set = the PS1 dub and
// script ("classic"), clear = the PSP English dub and script, so retail and
// older mod saves (0) get the PSP dub. Voices: src/dra/sound.c ModXaConfig
// (the PSP recordings' table: mods/sotn-ultimate/tools/repack_xa.py); scripts:
// the stages' SetCutsceneScript swaps a retail script for its PSP copy
// (generated mod_psp_script.h, mods/sotn-ultimate/tools/psp_script.py; CEN:
// mod_psp_cen.h)
#define MOD_FLAG_PS1_DUB 8
// SOTN Ultimate add-on: a cutscene's SCRIPT_UNKNOWN_11 waits for the voice with DRA's
// xa_play_ck (func_80131F68), which is also true while XA music plays, and
// no voice ever ends that: a script that reaches the wait after an entity has
// started music (the voice-held copies run longer than retail) waits for
// ever (DRE's Succubus, 2026-11-30). This is busy only while a stop is in
// progress (D_8013B61C) or a voice, not a music config, streams
// (g_PlayingXaBgmId: a config index, music 1..0x40 and the mod's
// 0x233..0x24B, src/dra/mod_xa_music.h)
#define MOD_XA_IDX (*(volatile s16*)0x8013901C)
#define MOD_XA_IS_MUSIC(i)                                                     \
    ((u16)((i) - 1) < 0x40 || (u16)((i) - 0x233) < 0x19)
#define MOD_CUT_VOICE_BUSY()                                                   \
    (*(volatile s32*)0x8013B61C || (MOD_XA_IDX && !MOD_XA_IS_MUSIC(MOD_XA_IDX)))
#define MOD_PSP_DUB_ON() (!(MOD_STATUS_FLAGS & MOD_FLAG_PS1_DUB))
// PSP Maria game: her two subweapon slots are stored in the two-slot layout
// (mods/sotn-ultimate/src/maria_psp/mar2.c: D_80097C40 = front, subWeapon =
// back). Clear = a new game (SEL rewrites the byte) or a save from before the
// two slots (subWeapon = her only subweapon, D_80097C40 = anything: it is
// Alucard's Muramasa counter): MarPsxInit converts that (back = the Doll, as a
// PSP new game) and sets the bit
#define MOD_FLAG_MARIA_SUB2 0x10
#define MOD_PSP_XA_FIRST 0x358 // first / last voice id with a PSP version
#define MOD_PSP_XA_LAST 0x532
// The third dub, "JP" (Player Select "Dub" row: PSP / PS1 / JP): the
// Japanese voices (the PSP's Japanese recordings; Maria's CEN scene: the
// Saturn's takes) with the PSP English script as subtitles. Bit set and
// MOD_FLAG_PS1_DUB clear = JP; MOD_PSP_DUB_ON() stays true (the PSP script
// copies, and the PSP sound banks where the Japanese clips are the same);
// the voices (sound.c ModXaConfig), the grunts and the banks whose clips
// differ (BIN/JP_SD.BIN, src/dra/cd.c) check MOD_JP_DUB_ON() first
#define MOD_FLAG_JP_DUB 0x20
#define MOD_JP_DUB_ON()                                                        \
    ((MOD_STATUS_FLAGS & (MOD_FLAG_PS1_DUB | MOD_FLAG_JP_DUB)) ==              \
     MOD_FLAG_JP_DUB)
// Player Select "Balance" row (every character): bit set = the PS1 balance,
// clear = the Saturn's, so new games and retail / older mod saves (0) get the
// Saturn's. The DRA tables hold the PS1 values; src/dra/game_handlers.c
// ModApplyBalance writes the chosen equipment / enemy fields
// (mods/sotn-ultimate/tools/ gen_saturn_balance.py) every frame of play. PS1
// balance also brings back Alucard's time-stop dim (src/dra/692E8.c BP_120),
// which the Saturn lacks.
#define MOD_FLAG_PS1_BALANCE 0x40
// Richter / Maria game: the Succubus, Minotaur & Werewolf and Death can be
// fought (their time attack records are real victories). Unset in a save
// from before 2026-11-15, whose records the game's start set: the title's
// load clears them once (src/save_mgr.h ApplySaveData), then sets this
#define MOD_FLAG_BOSSES_ON 0x80
#define MOD_PS1_BALANCE() (MOD_STATUS_FLAGS & MOD_FLAG_PS1_BALANCE)
// Richter and the Marias have a pause menu, Alucard's trimmed
// (mods/sotn-ultimate/src/menu/menu_mod_charmenu.h), and their own button
// set-up, in both balances. Ultimate: START opens it. Classic: START gives
// the retail PAUSE banner; held MOD_PAUSE_HOLD frames while paused, their
// menu (src/dra/5087C.c; user, 2026-11-17). Never at the prologue.
#define MOD_CHAR_MENU()                                                        \
    (g_PlayableCharacter != PLAYER_ALUCARD && g_StageId != STAGE_ST0)
#define MOD_PAUSE_HOLD 90 // 1.5 s
// Richter / a Maria with the Ultimate balance (Player Select "Classic" =
// MOD_FLAG_PS1_BALANCE = the retail rules): every room open
// (src/menu/game_handlers_mod_access.h, the stage hooks), the Succubus,
// Minotaur & Werewolf and Death fightable, 100 HP, running in save rooms,
// Richter's stagger cancel (user, 2026-11-17)
#define MOD_RIC_ULTIMATE()                                                     \
    (g_PlayableCharacter != PLAYER_ALUCARD && !MOD_PS1_BALANCE())
// the menu open is theirs (set when it opens: src/dra/menu.c)
#define MOD_IN_CHAR_MENU() (g_ModDub.charMenu)
// the main box's rows (MOD_ALU_ROWS: src/dra/menu.c, 6 with the Bestiary,
// menu_mod_sysopt.h)
#define MOD_MAIN_ROWS() (MOD_IN_CHAR_MENU() ? 2 : MOD_ALU_ROWS)
// its drawing code, src/menu/charmenu.c (after ARC_F2.BIN's loaded part), read
// into g_Pix[1] while the menu is open (the demo-key load with g_LoadOvlIdx
// MOD_CHARMENU_OVL, src/dra/cd.c): the magic, then its entries
#define MOD_CHARMENU_MAGIC 0x554E4D43
#define MOD_CHARMENU_MAGIC_STR "0x554E4D43"
#define MOD_CHARMENU_OVL 0x7E
// the add-on's pause menu Bestiary screen (mods/sotn-ultimate/src/menu/
// bestiary_blob.h): read the same way, 12 sectors after charmenu.c's, to the
// familiar's code area (idle while the menu is open)
#define MOD_BEST_OVL 0x7D
#define MOD_BEST_OVL_ADDR 0x80170000
#define MOD_BEST_SIZE 0x7000
#define OFF_BIN_BESTIARY (OFF_BIN_CHARMENU + 12)
// its size: g_Pix[1] to [3] (24 KB; tools/build_charmenu.sh checks it)
#define MOD_CHARMENU_SIZE 0x6000
typedef struct {
    u32 magic;
    void (*main)(void* ctx, s32 x, s32 y); // the main box's rows
    void (*stats)(void* ctx);              // the status screen
    void (*sysDraw)(void* ctx);            // MenuSystemDraw
    void (*sysStep)(void);                 // MENU_STEP_SYSTEM
    void (*btnDraw)(void* ctx);            // MenuButtonConfigDraw
    void (*btnStep)(void);                 // MENU_STEP_SYSTEM_BUTTONS
    s32 (*popDraw)(void* ctx);  // MenuSoundConfigDraw: Extra settings' popup
    void (*cmdDraw)(void* ctx); // MenuSpellsDraw: Commands
    void (*cmdStep)(void);      // MENU_STEP_SPELL_INIT: Commands
} ModCharMenuBlob;
// Richter's / the Marias' own button set-up (their menu's System screen),
// saved with the game: one word each in g_Settings.timeAttackRecords'
// unused slots 28..30 (zero at a new game; the time attack reads 0..27
// only). 3 bits per action f (Alucard's row order, the default button
// g_ButtonMask[f]): its button ^ f, so 0 = the default buttons. Applied in
// gameplay by src/dra/pads.c (MOD_CHAR_MENU: not at the prologue)
#define MOD_PAD_CHAR()                                                         \
    (g_PlayableCharacter == PLAYER_RICHTER ? 0 : MOD_MARIA_PSP() ? 1 : 2)
#define MOD_PAD_WORD(c) (g_Settings.timeAttackRecords[28 + (c)])
#define MOD_CHARMENU_BLOB ((ModCharMenuBlob*)g_Pix[1])
#define MOD_CHARMENU_OK() (MOD_CHARMENU_BLOB->magic == MOD_CHARMENU_MAGIC)
// The Saturn's third hand ("Holder", its equipment[2];
// mods/sotn-ultimate/src/items/mod_holder.h): Saturn balance, Alucard only. Its
// item id is kept in saveName[10] (name entry writes 0..9, the save summary
// copies 0..9; cleared at new game in InitStatsAndGear). Equip menu row
// MOD_HOLDER_SLOT (after the 7 retail slots), button config action 8 (default
// L2, virtual PAD_L2)
#define MOD_HOLDER_ITEM g_Status.saveName[10]
#define MOD_HOLDER_ON()                                                        \
    (!MOD_PS1_BALANCE() && g_PlayableCharacter == PLAYER_ALUCARD)
#define MOD_HOLDER_SLOT 7
// The pause menu System screen's "Ultimate settings" row (Alucard games):
// a popup with the Player Select's four Alucard options
// (mods/sotn-ultimate/src/mod_sysopt/ sysopt.c,
// mods/sotn-ultimate/tools/build_sysopt.sh). Its code follows Alucard's sprites
// in BIN/ARC_F2.BIN (retail ARC_F.BIN + the code, a new file at the disc's
// end: no file before it moves; src/dra/cd.c g_LbaBinAlucard loads it,
// MOD_ARC_F_LEN bytes from 0x8013C000 = up to the familiar overlay at
// 0x80170000, a RAM range only Alucard games use this way). DRA's three
// stubs (src/config_us.h) check the magic, its header's first word: the
// address its %hi loads, (ADDR + 0x8000) & ~0xFFFF (build_sysopt.sh checks
// it and that no other player file holds it there). Header: magic, the
// three entries, then the row's info bar text (menu.c D_800A2D48[7])
#define MOD_SYSOPT_ADDR 0x8016DBF0
#define MOD_SYSOPT_MAGIC 0x80170000
#define MOD_SYSOPT_MAGIC_STR "0x80170000"
#define MOD_SYSOPT_BAR_TEXT (MOD_SYSOPT_ADDR + 28)
// the Quit row's (sysopt.c's header, after the bar text's 42 bytes;
// menu.c D_800A2D48[8])
#define MOD_SYSOPT_QUIT_TEXT (MOD_SYSOPT_BAR_TEXT + 42)
// the third hand's code there too (src/items/holder_code.c): its table in the
// file's last 16 bytes (tools/build_sysopt.sh): magic, use, food entity
#define MOD_HOLDER_TBL ((u32*)(0x80170000 - 16))
#define MOD_HOLDER_MAGIC 0x484F4C44
#define MOD_ARC_F_LEN 0x34000 // ARC_F2.BIN: up to 0x80170000
// The JP dub's tables are SEL rodata (no room in DRA): SEL copies them into
// g_ModDub.jp every frame its menu runs (src/st/sel/2C048.c Update), which
// every way into a game passes (new game, the prologue, load, after the
// ending or a game over); DRA plays the JP versions only once magic is set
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
// Text packs (mods/sotn-ultimate/tools/text_packs.py, applier
// mods/sotn-ultimate/src/menu/text_pack.h): DRA's names and descriptions for
// one script. A pack is a whole state over the bytes and pointers any pack
// touches: copies over DRA's own string pool (in place) or into the overflow
// rooms below, and table pointers. SEL applies the chosen one when it differs
// from the one applied (every frame its menu runs, so every way into a game);
// in Alucard games the System screen's popup applies it when the Dub or
// Script row changes (mods/sotn-ultimate/src/menu/sysopt.c). DRA has no code
// for it.
#define MOD_TEXT_PACK_PS1 0 // the PS1 script (the PS1 dub)
#define MOD_TEXT_PACK_PSP 1 // the PSP script (Script = PSP)
#define MOD_TEXT_PACK_RT 2  // the fan retranslation (Script = Retrans)
// puts back the built DRA's bytes and pointers over all RT writes: Default
// after RT is this, then the script's pack
#define MOD_TEXT_PACK_RESTORE 3
#define MOD_TEXT_PACKS 4 // directory slots in a chunk
#define MOD_TEXT_PACK_SCRIPT()                                                 \
    (MOD_SCRIPT_PSP() ? MOD_TEXT_PACK_PSP : MOD_TEXT_PACK_PS1)
// The retranslation pack exists only when the builder had the patched
// Japanese disc's files (disks/jpre, mods/sotn-ultimate/tools/text_rt.py):
// MOD_TEXT_RT_ON, in a header text_packs.py --header makes before the
// compile. Without it Script = Retrans shows the PS1 text.
// MOD_TEXT_RT_READY (text_pack.h) is that and SD/TXT_RT.BIN in lba_us.h.
#include "mod_text_rt.h"
#define MOD_TEXT_PACK_WANTED()                                                 \
    (MOD_TEXT_RT_READY && MOD_SCRIPT_RETRANS() ? MOD_TEXT_PACK_RT              \
                                               : MOD_TEXT_PACK_SCRIPT())
// g_ModDub.textPack: the pack applied (0: none or half applied)
#define MOD_TEXT_TAG(pack) (0x54585400 | (pack))
// The chunks: 8 KB (one DRA CdFile_DemoKey read: 4 sectors to DEMO_KEY_PTR
// 0x801E8000) in SEL.BIN's dead copy of DRA's config tables (file offset
// 0x25FC-0xA50C, src/st/sel/config_us.c; its first MOD_CREDITS_PSP_AREA bytes are the Ending = PSP staff roll), written there after the link
// (text_packs.py --apply). The first at the first whole sector of that copy
// whose distance to BIN/DEMOKEY.BIN (src/dra/cd.c g_LbaBinDemokey,
// check_cd_lba.py) is a multiple of 4: CdFile_DemoKey reads sector loc +
// 4 * g_LoadOvlIdx, so g_LoadOvlIdx = MOD_TEXT_CD_IDX + chunk and no CdFile
// changes. SEL reads them in its own RAM (MOD_TEXT_SEL_CHUNK).
#define MOD_TEXT_MAGIC 0x4B505854 // "TXPK"
// The stages' shared text code (step 6b, mods/sotn-ultimate/src/menu/
// main_text.c): in the boot executable over libgpu's unused debug font
// (kanjiclut + D_8002BA18, src/main/psxsdk/libgpu/font.c), a table of its
// entries first. The stages' BlitChar, BottomCornerText and EntityRelicOrb /
// EntityMessageBox text loops call them (Script = Retrans: the RT fonts).
// (kanjiclut starts at 0x8002B818; the code is linked 16-aligned, as gcc's
// .text is, 8 bytes in: the first build put it there 8 bytes early)
#define MOD_MAIN_TEXT_ADDR 0x8002B820
#define MOD_MAIN_TEXT_LEN 0x9F8
#define MOD_MAIN_TEXT(k) (*(void**)(MOD_MAIN_TEXT_ADDR + 4 * (k)))
#define MOD_MAIN_TEXT_BLIT 0   // BlitChar(str, xOffset, pix, stride)
#define MOD_MAIN_TEXT_RELIC 1  // msgLen = (pre, name, pix): "Obtained X"
#define MOD_MAIN_TEXT_BOX 2    // (str, pix, width): a message box's lines
#define MOD_MAIN_TEXT_CORNER 3 // BottomCornerText(str, leftAlign)
// The file select's area names in the retranslation (step 6b): the last
// MOD_SEL_RT_PLACES_LEN bytes of that dead copy (the chunks stop before
// them), written with the chunks by text_packs.py --apply when the build has
// the retranslation: magic, u16 offsets by stage id (0: none, the US name),
// then "line 1" 0xFF 0 "line 2" 0xFF 0 each (_S encoding). A save made with
// Script = Retrans (MOD_FLAG2_SCRIPT_RETRANS in its info.name[9]) shows them
// (src/st/sel/32D6C.c marks its summary's stage with MOD_SEL_STAGE_RT).
#define MOD_SEL_RT_PLACES_LEN 0x300
#define MOD_SEL_RT_PLACES (0x80180000 + 0x25FC + 0x7F10 - MOD_SEL_RT_PLACES_LEN)
#define MOD_SEL_RT_PLACES_MAGIC 0x54524C50 // "PLRT"
// Just before them (the chunks stop at MOD_SEL_PSP_COPY): the endings'
// Script = PSP copy (psp_script.py --apply writes it; no room in SEL's code).
// SEL's own RAM while the endings play, so a script's jumps reach it
#define MOD_SEL_PSP_COPY 0x8018998C
#define MOD_SEL_PSP_COPY_LEN 0x880 // (to MOD_SEL_RT_PLACES)
#define MOD_SEL_STAGE_RT 0x100
// and one made with Script = PSP (its name where the PSP's differs)
#define MOD_SEL_STAGE_PSP 0x200
#define MOD_TEXT_CHUNK_LEN 0x2000
#define MOD_TEXT_DEMOKEY_LBA 0x7415
#define MOD_TEXT_BLOB_FIRST 6 // (0x25FC + MOD_CREDITS_PSP_AREA + 0x7FF) / 0x800
#define MOD_TEXT_SECTOR                                                        \
    (MOD_TEXT_BLOB_FIRST +                                                     \
     ((MOD_TEXT_DEMOKEY_LBA - ST_SEL_BIN_OFF - MOD_TEXT_BLOB_FIRST) & 3))
#define MOD_TEXT_CD_IDX                                                        \
    ((ST_SEL_BIN_OFF + MOD_TEXT_SECTOR - MOD_TEXT_DEMOKEY_LBA) / 4)
#define MOD_TEXT_SEL_CHUNK(c)                                                  \
    ((const u8*)(0x80180000 + (MOD_TEXT_SECTOR + 4 * (c)) * 0x800))
// The RT pack's chunks: SD/TXT_RT.BIN, after the last original file (no other
// file moves), read by the same CdFile_DemoKey entry: chunk 0 at its first
// sector whose distance to DEMOKEY is a multiple of 4 (text_packs.py
// rt_layout), each chunk in 4 whole sectors. SEL reads it at the start of an
// RT game (ModTextReady), the System popup when the Script row changes.
#define MOD_TEXT_RT_FIRST ((MOD_TEXT_DEMOKEY_LBA - OFF_SD_TXT_RT) & 3)
#define MOD_TEXT_RT_CD_IDX                                                     \
    ((OFF_SD_TXT_RT + MOD_TEXT_RT_FIRST - MOD_TEXT_DEMOKEY_LBA) / 4)
// The overflow rooms in g_ModDub (resident in every game: DRA's BSS) for
// strings that do not fit in place; text_packs.py fills them in this order
// (A first: the old fixed-text room, so the PS1 / PSP packs' strings keep
// their step 3 addresses)
#define MOD_TEXT_OVF_A_OFF 1868
#define MOD_TEXT_OVF_A_LEN 768
#define MOD_TEXT_OVF_B_OFF 1224
#define MOD_TEXT_OVF_B_LEN 644
// Room C is not in g_ModDub (Ultimate v1.5's state took that space): it is
// in main.exe's free 8 KB, after the endings' RT copy (MOD_RT_EXT_COPY) and
// before ModRtExt's line; only the RT pack writes it, as it writes the rest
// of that reserve (text_packs.py rt_ext_blob stops before it)
#define MOD_TEXT_OVF_C_ADDR 0x800377D0
#define MOD_TEXT_OVF_C_LEN 1452
// DRA's dead VSync-effect buffers (4 KB, src/dra/47BB8.c), at a fixed address
// (SEL, sysopt and save_mgr.h use it; check_psp_dub.py checks it)
#define MOD_DUB_STATE ((ModDubState*)0x8013644C)
// DRA's CD sound command state (src/dra/sound.c; BSS, which MOD_DRA_PAD
// keeps at its retail addresses), for SEL's text pack reader (sel_text_cd.c):
// no XA command queued (g_CdSoundCommandQueuePos) or running (D_801390A0)
// when it starts a read. check_text_packs.py checks them against dra.elf
#define MOD_CD_SND_QUEUE_POS (*(volatile s16*)0x801396F4)
#define MOD_CD_SND_BUSY (*(volatile u8*)0x801390A0)
// SEL's text pack reader (src/st/sel/mod_text_cd.inc) in its dead config
// copy, right after the PSP staff roll (MOD_CREDITS_PSP_AREA); the text
// packs start at file offset 0x3000 (MOD_TEXT_BLOB_FIRST)
#define MOD_TEXT_CD_AREA 0x400
// Script = Retrans: the retranslation's 12 px proportional font for the text
// DRA draws with the BIOS font (src/dra/menu.c func_800F99B8: descriptions,
// help lines, relic and spell names, save messages). Its code
// (mods/sotn-ultimate/src/menu/rt_font.c, ModRtText first), width table and
// glyphs are written by the RT pack into the RAM between DRA's BSS end and
// the player file (DRA.BIN's boot-time sound bank, dead after boot), so they
// are there exactly when g_ModDub.textPack is MOD_TEXT_TAG(MOD_TEXT_PACK_RT):
// func_800F99B8 checks that, then calls MOD_RT_FONT_ADDR
// (mods/sotn-ultimate/tools/build_rtfont.sh checks the addresses)
#define MOD_RT_FONT_ADDR 0x8013B6A0
#define MOD_RT_FONT_END 0x8013C000
#define MOD_RT_GLYPHS 112
// Script = Retrans: the retranslation's 8 px proportional font for DRA's 8x8
// menu font (mods/sotn-ultimate/src/menu/rt_font8.c): ModRt8Char at
// MOD_RT8_ADDR, after rt_font.c's code and font in the same room, and the
// advance of each US character in the room's last MOD_RT8_CHARS bytes; the
// glyphs are the font page's tiles from MOD_RT8_TILE0
// (mods/sotn-ultimate/tools/gen_rt_font8.py). MenuDrawChar's ch with
// MOD_RT8_FINAL set is a tile ModRt8Char has already chosen
#define MOD_RT8_ADDR 0x8013BF3C
// Script = Retrans, the endings (SEL: no room there): main.exe's free 8 KB
// (FntOpen's unused sprite buffer tail, BSS: ram-and-space-reserves.md)
// holds, written by the RT pack, ModRtExt (mods/sotn-ultimate/src/menu/
// rt_ext.c, built by build_rtfont.sh) and at MOD_RT_EXT_COPY the endings'
// RT copy (u32 length, u32 the retail script's address, then the script,
// resolved for MOD_RT_EXT_RUN: a
// script's jumps reach 0x801xxxxx only, so ModRtExt(-1, ...) copies it
// there, after the 12 px drawing's strip at DEMO_KEY_PTR, when it starts).
// The line being typed is kept at MOD_RT_EXT_LINE (84 B + its s32 length).
#define MOD_RT_EXT_ADDR 0x80035E20 // (16-aligned: the reserve starts at 0x80035E18)
#define MOD_RT_EXT_COPY 0x80036220
#define MOD_RT_EXT_LINE 0x80037D80
#define MOD_RT_EXT_END 0x80037E18
#define MOD_RT_EXT_RUN 0x801E8600
#define MOD_RT_EXT_RUN_END 0x801EA000
#define MOD_RT_EXT_SCRIPT (-1) // ModRtExt's operations (rt_ext.c)
#define MOD_RT_EXT_NAME (-2)
#define MOD_RT8_CHARS 0x60
#define MOD_RT8_TILE0 0x60
#define MOD_RT8_FINAL 0x100
// and the patch's element symbols (the Librarian's Strong / Immune / Weak /
// Absorb rows), 11 tiles from here (text_rt.py RT_ICON_CODES)
#define MOD_RT_ICON_TILE0 0xC0
// The US "・" (tile 0x65, under the RT 8 px font's tiles 0x60-0xBF, both
// font files) copied to tile 0xCC ("ふ", unused in US text): the System
// screen's locked rows (src/config_us.h g_MenuStr[19]) use that one
#define MOD_US_DOT_TILE 0xCC
#define MOD_GRATE_MAX 128
#define MOD_GRATE_MAGIC 0x47520000
typedef struct {
    u32 cfg[4]; // ModXaConfig's redirected XaMusicConfig
    ModJpDubTable jp;
    u32 textPack; // MOD_TEXT_TAG of the text pack applied
    u8 textOvfB[MOD_TEXT_OVF_B_LEN];
    u8 textOvfA[MOD_TEXT_OVF_A_LEN];
    // DRA's StoreSaveData, set every frame (game_handlers.c UpdateGame):
    // SEL's saves go through it (save_mgr.h)
    void* storeSave;
    // the castle-access hook's room key and scan countdown
    // (src/menu/game_handlers_mod_access.h): here, not in DRA's BSS, so
    // g_ModDub keeps the address SEL writes to
    u32 accessRoom;
    s32 accessScan;
    // the pause menu open is Richter's / a Maria's, and where its file is
    // (src/menu/menu_mod_charmenu.h: 0 not asked, 1 reading, 2 done)
    u8 charMenu;
    u8 charMenuLoad;
    // their Extra settings changed the costume / version: 1 to load (the
    // menu's exit), 2 loading, 3 loaded (src/menu/menu_mod_charmenu.h
    // ModCharSwapLoad / ModCharSwap)
    u8 charSwap;
    u8 pauseHold; // frames START held while paused (src/dra/5087C.c)
    // the grate tiles the castle-access hook took out (they are the stage
    // overlay's own room data: out until the stage reloads), with their
    // tiles, so a switch to Classic (src/menu/charmenu.c PopBalance) puts
    // them back: grateStage = MOD_GRATE_MAGIC | the stage they are in
    u32 grateStage;
    u32 grateCount;
    struct {
        u16* p;
        u16 v;
        u16 pad;
    } grate[MOD_GRATE_MAX];
    // the add-on's pause menu Bestiary: 1 while it reads from the disc (its
    // screen's file or a picture): src/dra/menu.c's Start waits, so the
    // menu's exit (which reads the familiar over its file) cannot cut in
    u8 bestBusy;
    // a cross-castle warp's room + 1 until the other warp stage's entity
    // takes it (src/castle/warp_picker.h)
    u8 warpTo;
    u8 pad[2];
    // (the text packs' room C left for these: MOD_TEXT_OVF_C_ADDR)
    u8 unused[4096 - 16 - sizeof(ModJpDubTable) - 4 - MOD_TEXT_OVF_B_LEN -
              MOD_TEXT_OVF_A_LEN - sizeof(void*) - 12 - 8 -
              MOD_GRATE_MAX * 8 - 4];
} ModDubState;
extern ModDubState g_ModDub;
