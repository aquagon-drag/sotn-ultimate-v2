// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate: included by src/st/e_life_up.h (EntityLifeUpSpawn, every
// boss's Max HP Up / relic reward light; at file scope, in place)
//
// Its 8 rings of 24 sparkles without the 384 primitives: retail worked out
// each sparkle alone (3 matrices, 5 GTE transforms) and had RenderPrimitives
// copy it, about 40% of a frame, on top of whatever the boss had left: the
// slowdown (SOTN Ultimate add-on, Gerardo, 2026-12-25; the GTE-free maths
// before it: aquagon-drag/sotn-ultimate-v2, e614d5ea3 / 15f76b922). The
// sparkles of a ring turn, close in and shrink together, so all but their
// place in the ring follows from the ring's age, and they are written
// straight into the frame's drawing list, as the subtitles are.
// Same picture. (With the time stopped the entity does not run, so the
// sparkles are not drawn until it does; retail's stood still.)
//
// A sparkle's centre is (r, 0, 0) turned by Rx * Ry * Rz (its first column)
// at z + 0x200, seen at H = 0x200; its corners the centre +/- the scaled
// half-size seen again at H / z, as retail's second pass: 93% of corners
// within 1 px of retail's, the rest within 4 (checked, 2026-12-09).

// a ring's distance from the reward by its age, until it is under 8: from 128
// at speed -5, slowing by 3.5/16 a frame to -3/16. (Retail reads the
// position's fraction back as signed, which takes 1 more off about every
// second frame: these are its values, read in play.)
// (const: .data ahead of a cutscene script must not grow, tools/psp_script.py)
static const u8 g_ModLifeUpDist[] = {
    123, 118, 113, 108, 104, 100, 96, 92, 88, 84, 81, 78, 76,
    73, 70, 68, 66, 64, 63, 62, 60, 59, 58, 58, 57, 56,
    55, 54, 54, 54, 53, 52, 51, 51, 51, 50, 49, 48, 47,
    47, 46, 45, 44, 43, 43, 43, 42, 41, 40, 40, 40, 39,
    38, 37, 36, 36, 35, 34, 33, 32, 32, 32, 31, 30, 29,
    29, 29, 28, 27, 26, 25, 25, 24, 23, 22, 21, 21, 21,
    20, 19, 18, 18, 18, 17, 16, 15, 14, 14, 13, 12, 11,
    10, 10, 10, 9, 8,
};

// ring j on its frame; returns 1 once it has closed
static s32 ModLifeUpRing(Entity* self, s32 j) {
    s32 age = self->ext.lifeUpSpawn.modFrame - (j ? j * 2 - 1 : 1);
    s32 cz[8], sz[8];
    s32 cx, sx, cy, sy, syz, px, py, pz, dist, half, r, n, k, m, x, y;
    s32 baseX, baseY;
    u32 clut;
    u32* w;
    u_long* ot;

    if (age >= LEN(g_ModLifeUpDist)) {
        return 1;
    }
    dist = g_ModLifeUpDist[age];
    half = ((0x1000 - age * 0x10) * 8) >> 12;
    cx = rcos(age * 0x10);
    sx = rsin(age * 0x10);
    for (k = 0; k < 8; k++) {
        cz[k] = rcos(k * ROT(45) + age * 8);
        sz[k] = rsin(k * ROT(45) + age * 8);
    }
    baseX = self->posX.i.hi + g_cameraOffsetX;
    baseY = self->posY.i.hi + g_cameraOffsetY;
    clut = g_ClutIds[PAL_UNK_194] << 16;
    ot = (u_long*)&g_CurrentBuffer->ot[0xC0];
    w = (u32*)&g_CurrentBuffer->polyGT4[g_GpuUsage.gt4];
    for (m = 0; m < 3; m++) {
        cy = rcos(m * (s32)ROT(118.125) + age * 0x20);
        sy = rsin(m * (s32)ROT(118.125) + age * 0x20);
        for (k = 0; k < 8; k++) {
            if (g_GpuUsage.gt4 >= MAX_POLY_GT4_COUNT) {
                return 0;
            }
            syz = (sy * cz[k]) >> 12;
            px = (((cy * cz[k]) >> 12) * dist) >> 12;
            py = ((((cx * sz[k]) >> 12) + ((sx * syz) >> 12)) * dist) >> 12;
            pz = 0x200 +
                 ((((sx * sz[k]) >> 12) - ((cx * syz) >> 12)) * dist >> 12);
            r = 0x2000000 / pz; // 0x200 / z in 16.16 (z: 0x200 +/- 123)
            px = ((px * r) >> 16) * r;
            py = ((py * r) >> 16) * r;
            n = half * r;
            x = (baseX + ((px - n) >> 16)) & 0xFFFF;
            px = (baseX + ((px + n) >> 16)) & 0xFFFF;
            y = (baseY + ((py - n) >> 16)) << 16;
            py = (baseY + ((py + n) >> 16)) << 16;
            // a POLY_GT4, unshaded (so its other colours are not used), its
            // blend a quarter added
            w[1] = 0x3F000000;
            w[2] = y | x;
            w[3] = clut | 0x5000;
            w[5] = y | px;
            w[6] = ((0x1A + 0x60) << 16) | 0x5010;
            w[8] = py | x;
            w[9] = 0x6000;
            w[11] = py | px;
            w[12] = 0x6010;
            w[0] = 0x0C000000 | (*ot & 0xFFFFFF);
            *ot = (*ot & 0xFF000000) | ((u32)w & 0xFFFFFF);
            w += sizeof(POLY_GT4) / 4;
            g_GpuUsage.gt4++;
        }
    }
    return 0;
}
