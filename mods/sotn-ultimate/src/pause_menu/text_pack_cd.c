// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate: the Script row's text packs, read and applied while
// the pause menu's System screen is up. Alucard's sysopt.c and Richter's / the
// Marias' charmenu.c call it every frame of theirs, through the resident
// module's header (include/mod/resident.h textPack): 1 on the frame a pack is
// done (the info bar's text again, in the new text's font).
// Links into: the resident module's code in the language area (tools/
// build_resident.sh LANGF).
//
// DRA's names and descriptions follow the Script: the text pack
// (include/mod/addon.h MOD_TEXT_*, the applier in text_pack.h, as SEL applies
// it at every game start / load). The PS1 / PSP / restore packs' chunks are
// in SEL.BIN's dead config copy on the disc, the retranslation's in
// SD/TXT_RT.BIN; each is read by DRA's CdFile_DemoKey load (0x2000 bytes,
// copied to DEMO_KEY_PTR by its callback) with its entry lent for the read,
// as the Bestiary's (exit.c BestCd, which also gives it back, every frame,
// in or out of the menu). From the retranslation to another text
// it takes two passes: the restore pack (every chunk), then that text's.
// Started as soon as the wanted pack is not the one applied (the bank loads
// wait for the CD); applied on the first frame the CD is idle again.
// g_LoadOvlIdx gets its value back. The pack is latched: a change made
// meanwhile loads again after. A chunk that fails the check is not applied,
// and a read that has not ended MOD_TEXT_CD_WAIT vblanks after it started is
// stopped (MOD_TEXT_CD_STOP; DRA's loader would wait for ever): each a fail,
// after which the pass starts again; after four it is given up until another
// Script is chosen. g_ModDub.textPack is 0 until the last chunk is in: DRA's
// Start and the popup's close wait (src/dra/menu.c)
#include <game.h>
#include <disk.h>
#include <lba.h>
#include "text_pack.h"
#define TEXT_BUF ((const u8*)0x801E8000) // DEMO_KEY_PTR
// (words, so check_text_packs.py reads what runs)
const s32 g_ModTextCdLba = MOD_TEXT_CD_LBA;
const s32 g_ModTextRtCdIdx = MOD_TEXT_RT_CD_IDX;
static s32 g_TextLoad = 0;  // 1 + the chunk on its way (0: none)
static s32 g_TextPack = 0;  // the pack this pass applies
static s32 g_TextNext = 0;  // 1 + the pack of the pass after it (0: none)
static s32 g_TextOvl = 0;   // g_LoadOvlIdx before the load
static s32 g_TextFails = 0; // chunks that failed the check or timed out
static s32 g_TextWant = -1; // the pack last asked for
static s32 g_TextT0 = 0;    // VSync(-1) when the read started
extern u8 g_BestCd;          // exit.c: a lent load is on its way
void BestCd(s32 what, s32 ovl, u32 loc, u32 size);
s32 ModMenuTextPack(void) {
    s32 c;
    s32 tag = MOD_DUB_STATE->textPack;
    s32 want = MOD_TEXT_PACK_WANTED();

    if (tag) {
        g_TextLoad = 0; // (left by a reset while it ran: the tag is 0 then)
    }
    if (g_TextLoad) {
        if (g_BestCd || g_CdStep != CdStep_None || g_IsUsingCd) {
            // past its time (text_pack.h): stopped, a failed chunk
            if (VSync(-1) - g_TextT0 > MOD_TEXT_CD_WAIT) {
                MOD_TEXT_CD_STOP();
                g_LoadOvlIdx = g_TextOvl;
                g_TextLoad = 0;
                g_TextFails++;
            }
            return 0;
        }
        c = g_TextLoad - 1;
        g_TextLoad = 0;
        g_LoadOvlIdx = g_TextOvl;
        if (!ModTextChunkOk(TEXT_BUF, c)) {
            g_TextFails++;
            return 0;
        }
        ModTextRun(TEXT_BUF, g_TextPack);
        if (c + 1 < TEXT_BUF[9]) {
            c++; // its next chunk
        } else if (g_TextNext) {
            g_TextPack = g_TextNext - 1; // the next pass
            g_TextNext = 0;
            c = 0;
        } else {
            MOD_DUB_STATE->textPack = MOD_TEXT_TAG(g_TextPack);
            return 1;
        }
    } else {
        if (want != g_TextWant) {
            g_TextWant = want;
            g_TextFails = 0;
        }
        // four failed chunks: given up (the tag says done: a 0 tag holds
        // the menu open)
        if (g_TextFails >= 4) {
            MOD_DUB_STATE->textPack = MOD_TEXT_TAG(want);
            return 0;
        }
        if (tag == MOD_TEXT_TAG(want) || g_BestCd || g_CdStep != CdStep_None ||
            g_IsUsingCd) {
            return 0;
        }
        g_TextPack = want;
        g_TextNext = 0;
        // (the tags of PS1 (0) and PSP (1) differ in bit 0 only)
        if (g_TextPack != MOD_TEXT_PACK_RT &&
            (tag & ~1) != MOD_TEXT_TAG(MOD_TEXT_PACK_PS1)) {
            // from the retranslation (or half applied): restore first
            g_TextNext = g_TextPack + 1;
            g_TextPack = MOD_TEXT_PACK_RESTORE;
        }
        MOD_DUB_STATE->textPack = 0; // (until its last chunk is applied)
        c = 0;
    }
    g_TextOvl = g_LoadOvlIdx;
    BestCd(3, 0,
           4 * c + (g_TextPack == MOD_TEXT_PACK_RT
                        ? MOD_TEXT_DEMOKEY_LBA + 4 * g_ModTextRtCdIdx
                        : g_ModTextCdLba),
           MOD_TEXT_CHUNK_LEN);
    g_TextLoad = c + 1;
    g_TextT0 = VSync(-1);
    return 0;
}
