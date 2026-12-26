// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: included by src/boss/bo5/e_hippogryph.c. The rays and
// sparks of the Hippogryph's death with less work (slowdown, Gerardo,
// 2026-12-25): their 111 primitives only hold their state (DRAW_HIDE) and are
// written here into the frame's drawing list, with one draw mode for all in
// place of one each, and the 31 rays' angles, 11.25 degrees apart, take 16
// sines instead of 62. Same picture.
// 32 a turn, a quarter more for the cosine (.bss: .data must not grow here,
// tools/psp_script.py)
static s32 g_ModRaySin[40];

#define DEATH_RAY_COS(i) g_ModRaySin[(i) + 8]
#define DEATH_RAY_SIN(i) g_ModRaySin[i]

static void ModHippogryphRayAngles(s32 angle) {
    s32 i, s, c;

    for (i = 0; i < 8; i++) {
        s = rsin(angle + (i << 7));
        c = rcos(angle + (i << 7));
        g_ModRaySin[i] = g_ModRaySin[i + 32] = s;
        g_ModRaySin[i + 8] = c;
        g_ModRaySin[i + 16] = -s;
        g_ModRaySin[i + 24] = -c;
    }
}

#define MOD_DEATH_XY(x, y)                                                     \
    ((((y) + g_cameraOffsetY) << 16) | (((x) + g_cameraOffsetX) & 0xFFFF))
#define MOD_DEATH_ADD(len)                                                     \
    w[0] = ((len) << 24) | (*ot & 0xFFFFFF);                                   \
    *ot = (*ot & 0xFF000000) | ((u32)w & 0xFFFFFF)

static void ModHippogryphDeathDraw(Entity* self) {
    Primitive* prim = self->ext.hippogryph.prim;
    u_long* ot = (u_long*)&g_CurrentBuffer->ot[prim->priority];
    s32 waiting = 0;
    s32 i;
    u32* w;

    if (g_GpuUsage.line + 0x1F > MAX_LINE_G2_COUNT ||
        g_GpuUsage.tile + 0x50 > MAX_TILE_COUNT ||
        g_GpuUsage.drawModes >= MAX_DRAW_MODES) {
        return;
    }
    w = (u32*)&g_CurrentBuffer->lineG2[g_GpuUsage.line];
    for (i = 0; i < 0x1F; i++, prim = prim->next) {
        w[1] = 0x52000000 | (prim->b0 << 16) | (prim->g0 << 8) | prim->r0;
        w[2] = MOD_DEATH_XY(prim->x0, prim->y0);
        w[3] = (prim->b1 << 16) | (prim->g1 << 8) | prim->r1;
        w[4] = MOD_DEATH_XY(prim->x1, prim->y1);
        MOD_DEATH_ADD(4);
        w += sizeof(LINE_G2) / 4;
        g_GpuUsage.line++;
    }
    w = (u32*)&g_CurrentBuffer->tiles[g_GpuUsage.tile];
    for (i = 0; i < 0x50; i++, prim = prim->next) {
        // burnt out; or not off yet: those lie on one spot, white with 3
        if (!prim->u0 || (prim->r1 && ++waiting > 3)) {
            continue;
        }
        w[1] = 0x62707070;
        w[2] = MOD_DEATH_XY(prim->x0, prim->y0);
        w[3] = (prim->v0 << 16) | prim->u0;
        MOD_DEATH_ADD(3);
        w += sizeof(TILE) / 4;
        g_GpuUsage.tile++;
    }
    // (put in front of them: their blend, added)
    w = (u32*)&g_CurrentBuffer->drawModes[g_GpuUsage.drawModes++];
    SetDrawMode((DR_MODE*)w, 0, 0, DRAW_TPAGE2, NULL);
    MOD_DEATH_ADD(((u8*)w)[3]);
}
