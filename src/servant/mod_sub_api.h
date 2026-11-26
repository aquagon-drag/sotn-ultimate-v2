// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the familiars' sounds go through
// ModPlaySfx (mod_sub.h: subtitles); play_sfx.h's XA lines too
#if defined(MOD_SATURN)
void ModPlaySfx(s32 id);
#define SERVANT_PLAY_SFX ModPlaySfx
#else
#define ModPlaySfx(id) g_api.PlaySfx(id)
#endif
