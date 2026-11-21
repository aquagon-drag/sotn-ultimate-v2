// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: the area-name banner follows Script. Under Retrans it
// is the fan retranslation's blackletter art (the patched Japanese disc's,
// copied at build time by mods/sotn-ultimate/tools/gen_banner_rt.py into the
// stage's mod_banner_rt.h, which the stage includes first) with the Japanese
// effects: the "shutter", or the drum in the Alchemy Laboratory and the
// Abandoned Mine. PS1 / PSP keep the US banner. The banner plays once per
// save (g_CastleFlags), so the Script at the first visit decides; the choice
// is latched when the popup starts.
#if MOD_BANNER_RT
#define EntityStageNamePopup ModStageNameUs
#endif
#include "e_stage_name_us.h"
#if MOD_BANNER_RT
#undef EntityStageNamePopup

// Everything here is read-only data: the stage's .data must not move (the mod
// patches it by address, mods/sotn-ultimate/tools/psp_script.py)
static u_long* const g_ModBannerRtBank[] = {
    (u_long*)GFX_BANK_COMPRESSED,
    GFX_ENTRY(256, 64, 128, 128, g_ModBannerRtGfx),
    GFX_TERMINATE(),
};

// Queue the art over the US picture (same VRAM block; nothing else uses it).
// LoadGfxAsync keeps only the bank's entries, so the table is swapped back
// at once; the upload happens next frame, while the box is still opening.
static void ModBannerRtLoad(void) {
    GfxBank* bank[1];
    GfxBank** banks = g_api.o.gfxBanks;

    bank[0] = (GfxBank*)(void*)g_ModBannerRtBank;
    g_api.o.gfxBanks = bank;
    g_api.LoadGfxAsync(ANIMSET_OVL(0));
    g_api.o.gfxBanks = banks;
}

#if MOD_BANNER_DRUM
#include "mod_stage_name_drum.h"
#else
#include "mod_stage_name_shutter.h"
#endif

// The choice, latched at the start in an ext field neither banner uses outside
// TEK (no new BSS either)
#define MOD_BANNER_JP(e) ((e)->ext.stpopupj.firstPixelColumnPrim)

void EntityStageNamePopup(Entity* self) {
    if (!self->step) {
        MOD_BANNER_JP(self) = (Primitive*)(MOD_SCRIPT_RETRANS() != 0);
    }
    if (MOD_BANNER_JP(self)) {
        ModStageNameJp(self);
    } else {
        ModStageNameUs(self);
    }
}
#endif
