// SPDX-License-Identifier: AGPL-3.0-or-later
#include "rcat.h"

#define STAGE_FLAG NULL_STAGE_FLAG

#if VERSION == VER_US
#include "mod_banner_rt.h" // SOTN Ultimate add-on: banner per Script
#include "../mod_stage_name_rt.h"
#endif

#if TARGET == TARGET_PSP
#include "../e_stage_name_jp.h"
#endif
