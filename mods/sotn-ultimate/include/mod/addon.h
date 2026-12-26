// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate (the add-on): the Script / Ending / Subtitles flags,
// the text packs, the Retrans fonts and their RAM. Part of game_mod.h (included
// in place there, which include/game.h includes at file scope): not included on
// its own. Everything of ours that used to sit between upstream's lines there
// A second flags byte, g_Status.saveName[9] (same reasoning: SEL's name
// entry zeroes bytes 8 and 9 on every new game, so it is 0 before the Player
// Select sets it; every name strcpy writes at most byte 8; the save
// converters copy saveName..D_80097C40 as is; the card header's file name
// stops at byte 7 and the file list's name summary at the NUL in byte 8; the
// save summary copies byte 9 into info.name but never reads it). Retail and
// older mod saves hold 0, so every flag below clear = the behaviour before it
// existed. Written by the Player Select (every character) and, in Alucard
// games, the System screen's popup (mods/sotn-ultimate/src/pause_menu/sysopt.c).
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
// Text packs (mods/sotn-ultimate/tools/text_packs.py, applier
// mods/sotn-ultimate/src/pause_menu/text_pack.h): DRA's names and descriptions for
// one script. A pack is a whole state over the bytes and pointers any pack
// touches: copies over DRA's own string pool (in place) or into the overflow
// rooms below, and table pointers. SEL applies the chosen one when it differs
// from the one applied (every frame its menu runs, so every way into a game);
// in Alucard games the System screen's popup applies it when the Dub or
// Script row changes (mods/sotn-ultimate/src/pause_menu/sysopt.c). DRA has no code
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
#include "../mod_text_rt.h"
#define MOD_TEXT_PACK_WANTED()                                                 \
    (MOD_TEXT_RT_READY && MOD_SCRIPT_RETRANS() ? MOD_TEXT_PACK_RT              \
                                               : MOD_TEXT_PACK_SCRIPT())
// g_ModDub.textPack: the pack applied (0: none or half applied)
#define MOD_TEXT_TAG(pack) (0x54585400 | (pack))
// The chunks: 8 KB (one DRA CdFile_DemoKey read: 4 sectors to DEMO_KEY_PTR
// 0x801E8000) in SEL.BIN's dead copy of DRA's config tables (file offset
// 0x25FC-0xA50C, src/st/sel/config_us.c; its first MOD_CREDITS_PSP_AREA bytes are the Ending = PSP staff roll), written there after the link
// (text_packs.py --apply), from the first whole sector of that copy. The pause
// menu reads chunk c at sector MOD_TEXT_CD_LBA + 4 * c by lending
// CdFile_DemoKey's entry (src/pause_menu/text_pack_cd.c). SEL reads them in its own RAM (MOD_TEXT_SEL_CHUNK).
#define MOD_TEXT_MAGIC 0x4B505854 // "TXPK"
// The stages' shared text code (step 6b, mods/sotn-ultimate/src/pause_menu/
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
#define MOD_TEXT_DEMOKEY_LBA OFF_BIN_DEMOKEY // (it moves with the files before it)
#define MOD_TEXT_BLOB_FIRST 6 // (0x25FC + MOD_CREDITS_PSP_AREA + 0x7FF) / 0x800
#define MOD_TEXT_SECTOR MOD_TEXT_BLOB_FIRST
#define MOD_TEXT_CD_LBA (ST_SEL_BIN_OFF + MOD_TEXT_SECTOR)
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
// (mods/sotn-ultimate/src/pause_menu/rt_font.c, ModRtText first), width table and
// glyphs are written by the RT pack into the RAM between DRA's BSS end and
// the player file (DRA.BIN's boot-time sound bank, dead after boot), so they
// are there exactly when g_ModDub.textPack is MOD_TEXT_TAG(MOD_TEXT_PACK_RT):
// func_800F99B8 checks that, then calls MOD_RT_FONT_ADDR
// (mods/sotn-ultimate/tools/build_rtfont.sh checks the addresses)
#define MOD_RT_FONT_ADDR 0x8013B6A0
#define MOD_RT_FONT_END 0x8013C000
#define MOD_RT_GLYPHS 112
// Script = Retrans: the retranslation's 8 px proportional font for DRA's 8x8
// menu font (mods/sotn-ultimate/src/pause_menu/rt_font8.c): ModRt8Char at
// MOD_RT8_ADDR, after rt_font.c's code and font in the same room, and the
// advance of each US character in the room's last MOD_RT8_CHARS bytes; the
// glyphs are the font page's tiles from MOD_RT8_TILE0
// (mods/sotn-ultimate/tools/gen_rt_font8.py). MenuDrawChar's ch with
// MOD_RT8_FINAL set is a tile ModRt8Char has already chosen
#define MOD_RT8_ADDR 0x8013BF3C
// Script = Retrans, the endings (SEL: no room there): main.exe's free 8 KB
// (FntOpen's unused sprite buffer tail, BSS: ram-and-space-reserves.md)
// holds, written by the RT pack, ModRtExt (mods/sotn-ultimate/src/pause_menu/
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
// Alucard's Bestiary screen (src/pause_menu/bestiary_blob.h): read as his
// menu's other files (the demo-key load, src/dra/cd.c), into the familiar's
// code area (idle while the menu is open). BIN/ARC_F2.BIN after the loaded
// part: charmenu.c (12 sectors), Richter's / the Marias' Bestiary screen
// (src/bestiary/bestiary.h MOD_BEST_SIZE), then this one
#define MOD_BEST_OVL 0x7D
#define MOD_BEST_OVL_ADDR 0x80170000
#define MOD_BEST_ALU_SIZE 0x7000
#define OFF_BIN_BESTCHAR (OFF_BIN_ARC_F2 + MOD_ARC_F_LEN / 0x800 + 12)
#define OFF_BIN_BESTIARY (OFF_BIN_BESTCHAR + 8)
