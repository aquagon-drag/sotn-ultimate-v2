// SPDX-License-Identifier: AGPL-3.0-or-later
#include "prs.h"

// Saturn port: the Saturn Prison's popup flag (g_CastleFlags[0xF8], unused
// by the PS1)
#define STAGE_FLAG 0xF8

#if VERSION == VER_US
#include "mod_banner_rt.h" // SOTN Ultimate add-on: banner per Script
#include "../../../../../src/st/mod_stage_name_rt.h"
#endif

#if TARGET == TARGET_PSP || VERSION == VER_BETA_HD
#include "../../../../../src/st/e_stage_name_jp.h"
#endif
