// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: the area-name banner follows Script.
// - Retrans: the fan retranslation's blackletter art (from the patched
//   Japanese disc) with the Japanese PS1 effects;
// - PSP: the PSP's own art (from the PSP disc) with the PSP's effects;
// - PS1: the US banner.
// The shutter everywhere, the drum in the Alchemy Laboratory and the Abandoned
// Mine; the Marble Gallery and the Underground Caverns have no room for those
// effects (MOD_BANNER_US_FX): their Retrans / PSP art is laid out for the US
// banner, which draws it. mods/sotn-ultimate/tools/gen_banner_rt.py copies the art at build time
// into the stage's mod_banner_rt.h (included first; never committed); without
// a disc that Script keeps the US banner. The banner plays once per save
// (g_CastleFlags), so the Script at the first visit decides; the choice is
// latched when the popup starts.
#if MOD_BANNER_RT || MOD_BANNER_PSP
#define EntityStageNamePopup ModStageNameUs
#endif
#include "e_stage_name_us.h"
#if MOD_BANNER_RT || MOD_BANNER_PSP
#undef EntityStageNamePopup

// Queue the art over the US picture (same VRAM block; nothing else uses it).
// LoadGfxAsync keeps only the bank's entries, so the table is swapped back
// at once; the upload happens next frame, while the box is still opening.
// Everything here is read-only data: the stage's .data must not move (the mod
// patches it by address, mods/sotn-ultimate/tools/psp_script.py)
static void ModBannerLoad(u_long* const* gfx) {
    GfxBank* bank[1];
    GfxBank** banks = g_api.o.gfxBanks;

    bank[0] = (GfxBank*)(void*)gfx;
    g_api.o.gfxBanks = bank;
    g_api.LoadGfxAsync(ANIMSET_OVL(0));
    g_api.o.gfxBanks = banks;
}

#if MOD_BANNER_RT
static u_long* const g_ModBannerRtBank[] = {
    (u_long*)GFX_BANK_COMPRESSED,
    GFX_ENTRY(256, 64, 128, 128, g_ModBannerRtGfx),
    GFX_TERMINATE(),
};
#if MOD_BANNER_US_FX
#elif MOD_BANNER_DRUM
#include "mod_stage_name_drum.h"
#else
#include "mod_stage_name_shutter.h"
#endif
#endif

#if MOD_BANNER_PSP
static u_long* const g_ModBannerPspBank[] = {
    (u_long*)GFX_BANK_COMPRESSED,
    GFX_ENTRY(256, 64, 128, 128, g_ModBannerPspGfx),
    GFX_TERMINATE(),
};
#if MOD_BANNER_US_FX
#elif MOD_BANNER_DRUM
#include "mod_stage_name_drum_psp.h"
#else
#include "mod_stage_name_shutter_psp.h"
#endif
#endif

#if MOD_BANNER_US_FX
// The US banner with the Script's art, queued as it starts (drawn from its
// second step on, after the upload)
void EntityStageNamePopup(Entity* self) {
    if (!self->step && g_DemoMode == Demo_None && !g_CastleFlags[STAGE_FLAG]) {
#if MOD_BANNER_RT
        if (MOD_SCRIPT_RETRANS()) {
            ModBannerLoad(g_ModBannerRtBank);
        }
#endif
#if MOD_BANNER_PSP
        if (MOD_SCRIPT_PSP()) {
            ModBannerLoad(g_ModBannerPspBank);
        }
#endif
    }
    ModStageNameUs(self);
}
#else
// The choice (1 Retrans, 2 PSP, 0 US), latched at the start in an ext field
// no banner uses outside TEK (no new BSS either)
#define MOD_BANNER_MODE(e) ((e)->ext.stpopupj.firstPixelColumnPrim)

void EntityStageNamePopup(Entity* self) {
    if (!self->step) {
        MOD_BANNER_MODE(self) =
            (Primitive*)(MOD_SCRIPT_RETRANS() ? 1 : MOD_SCRIPT_PSP() ? 2 : 0);
    }
    switch ((s32)MOD_BANNER_MODE(self)) {
#if MOD_BANNER_RT
    case 1:
        ModStageNameRt(self);
        return;
#endif
#if MOD_BANNER_PSP
    case 2:
        ModStageNamePsp(self);
        return;
#endif
    }
    ModStageNameUs(self);
}
#endif // MOD_BANNER_US_FX
#endif
