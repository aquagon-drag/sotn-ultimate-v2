// SPDX-License-Identifier: AGPL-3.0-or-later
#include "rwrp.h"
#if defined(MOD_ULTIMATE)
// SOTN Ultimate add-on: the warp picker's arrival runs first in each frame,
// before Alucard's (src/castle/warp_picker.h WarpPickPreAlucard)
#define HitDetection ModWarpHitDetection
#endif
#include "../collision.h"
#if defined(MOD_ULTIMATE)
#undef HitDetection
void WarpPickPreAlucard(void);
void HitDetection(void) {
    WarpPickPreAlucard();
    ModWarpHitDetection();
}
#endif
