// SPDX-License-Identifier: AGPL-3.0-or-later
#include "wrp.h"

// SOTN Ultimate add-on: no door opening for a cross-castle warp's
// arrival (src/castle/warp_picker.h)
#define MOD_RED_DOOR_WARP 1
#include "../e_red_door.h"

#if defined(MOD_ULTIMATE)
// Saturn port: room table copies and the sixth warp room's layout (rodata,
// after the stage's data section, which must not move)
#include "mod_rooms.h"
#include "mod_layout.h"
#endif
