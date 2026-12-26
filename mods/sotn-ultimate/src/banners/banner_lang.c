// SPDX-License-Identifier: AGPL-3.0-or-later
// Links into: the resident module's code in the language area (tools/
// build_resident.sh LANGF).
//
// SOTN Ultimate add-on: area name banners by Script for the areas whose
// overlays have no room for the art (src/st/mod_stage_name_rt.h
// MOD_BANNER_US_FX). The art, from the builder's own discs, is made by
// tools/gen_banner_rt.py (build/us/mod/resident/banner_data.h).
#include <game.h>

typedef struct {
    u8 stage;
    u8 script; // MOD_FLAG2_SCRIPT_*
    const u8* gfx;
} ModBannerArt;
#include "banner_data.h"

// Queues the Script's art over the US picture (same VRAM block; nothing else
// uses it), as the area's popup starts. LoadGfxAsync keeps only the bank's
// entries, so the table is swapped back at once; the upload happens next
// frame, while the box is still opening. (static: read then)
static u_long* g_BannerBank[] = {
    (u_long*)GFX_BANK_COMPRESSED,
    GFX_ENTRY(256, 64, 128, 128, NULL),
    GFX_TERMINATE(),
};
void ModBannerLang(void) {
    const ModBannerArt* a;
    GfxBank* bank[1];
    GfxBank** banks = g_api.o.gfxBanks;

    for (a = g_BannerArt; a->gfx; a++) {
        if (a->stage == g_StageId && (MOD_STATUS_FLAGS2 & a->script)) {
            g_BannerBank[3] = (u_long*)a->gfx;
            bank[0] = (GfxBank*)g_BannerBank;
            g_api.o.gfxBanks = bank;
            g_api.LoadGfxAsync(ANIMSET_OVL(0));
            g_api.o.gfxBanks = banks;
            return;
        }
    }
}
