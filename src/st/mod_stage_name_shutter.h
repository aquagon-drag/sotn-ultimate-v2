// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: Retrans: the Japanese "shutter" banner (src/st/e_stage_name_jp.h
// resolved for VERSION_HD, the Japanese PS1 geometry: one 128x39 picture; TEK
// removed)
// Generated once from the decompiled source by the add-on's banner work
// (mk_headers.py); included by mod_stage_name_rt.h only, after
// e_stage_name_us.h (clashing names renamed or #undef'd first).

extern EInit g_EInitInteractable;


#ifndef STAGE_FLAG
#define STAGE_FLAG NULL_STAGE_FLAG
#endif

#ifdef STAGE_NAME_BOX_MARGIN
#undef STAGE_NAME_BOX_LEFT_X
#define STAGE_NAME_BOX_LEFT_X STAGE_NAME_BOX_MARGIN
#undef STAGE_NAME_BOX_RIGHT_X
#define STAGE_NAME_BOX_RIGHT_X 256 - STAGE_NAME_BOX_MARGIN
#else
#undef STAGE_NAME_BOX_LEFT_X
#define STAGE_NAME_BOX_LEFT_X 8
#undef STAGE_NAME_BOX_RIGHT_X
#define STAGE_NAME_BOX_RIGHT_X 248
#endif

#undef NUM_PRIMS

#define NUM_PRIMS 181
#undef TEXT_X
#define TEXT_X 192
#undef TEXT_Y
#define TEXT_Y 177
#undef TEXT_V
#define TEXT_V 20
#undef BOX_BOTTOM_Y
#define BOX_BOTTOM_Y 198
#undef BOX_INITIAL_Y
#define BOX_INITIAL_Y 176
#undef PRIM_LEFT_SIDE_X
#define PRIM_LEFT_SIDE_X 64
#undef PRIM_RIGHT_SIDE_X
#define PRIM_RIGHT_SIDE_X 192
#undef PRIM_BOTTOM_Y
#define PRIM_BOTTOM_Y 196
#undef PRIM_BOTTOM_V
#define PRIM_BOTTOM_V 39

enum ModStageNameRtSteps {
    RT_STAGE_NAME_INIT = 0,
    RT_STAGE_NAME_RENDER = 1,
    RT_STAGE_NAME_WAIT = 2,
    RT_STAGE_NAME_WIPE_AWAY = 18,
    RT_STAGE_NAME_SET_FLAG = 32,
};

enum ModStageNameRtSubSteps {
    RT_STAGE_NAME_RENDER_INIT,
    RT_STAGE_NAME_DRAW_BOX,
    RT_STAGE_NAME_DRAW_TEXT,
    RT_STAGE_NAME_VERTICAL_REVEAL,
    RT_STAGE_NAME_HOLD_TEXT,
};

// While all stages have EntityStageNamePopup, only stages that display the
// banner use these functions


// This is the banner version which "shutter opens" and wipes away to the left.
// psp prims 8-183 and hd prims 6-181 seem to be completely unused
static void ModStageNameRt(Entity* self) {
    Primitive* prim;
    s32 i;
    u8 primsSet;
    s32 primIndex;
    s16 starRightX;
    s16 starTopY;
    s16 boxRightX;


    switch (self->step) {
    case RT_STAGE_NAME_INIT:
        if (g_DemoMode != Demo_None || g_CastleFlags[STAGE_FLAG]) {
            DestroyEntity(self);
            return;
        }
        InitializeEntity(g_EInitInteractable);
        ModBannerLoad(g_ModBannerRtBank);
        // This is the only time stpopupj.unk8C is ever referenced
        self->ext.stpopupj.unk8C = 0;
        primIndex = g_api.AllocPrimitives(PRIM_GT4, NUM_PRIMS);
        if (primIndex == -1) {
            DestroyEntity(self);
            return;
        }
        self->primIndex = primIndex;
        self->flags |= FLAG_HAS_PRIMS;
        prim = &g_PrimBuf[primIndex];
        self->ext.stpopupj.firstTextPrim = prim;
        for (i = 0; i < 2; i++) {
            prim->tpage = SN_TPAGE;
            prim->clut = PAL_UNK_19F; // Black to white gradient
            if (i != 0) {
                prim->clut = PAL_UNK_19D; // Light grey to black gradient
            }
            prim->x2 = prim->x0 = PRIM_LEFT_SIDE_X;
            prim->y1 = prim->y0 = 157;
// This splits the two loops in the middle because that is what is happening
// functionally.  The two prims for psp together have the same left and right
// sides (conceptually) as the single prim for hd.
            prim->x3 = prim->x1 = PRIM_RIGHT_SIDE_X;
            prim->y3 = prim->y2 = PRIM_BOTTOM_Y;
            prim->u2 = prim->u0 = 0;
            prim->v0 = prim->v1 = 0;
            prim->u1 = prim->u3 = 128;
            prim->v2 = prim->v3 = PRIM_BOTTOM_V;
            prim->r0 = 120;
            prim->g0 = 120;
            prim->b0 = 168;
            if (i != 0) {
                prim->r0 = prim->b0 = prim->g0 = 0;
            }
            LOW(prim->r1) = LOW(prim->r0);
            LOW(prim->r2) = LOW(prim->r0);
            LOW(prim->r3) = LOW(prim->r0);

            prim->priority = SN_PRI(192 - i);
            prim->drawMode = DRAW_COLORS;
            if (i != 0) {
                prim->drawMode =
                    DRAW_TRANSP | DRAW_TPAGE | DRAW_COLORS | DRAW_HIDE;
            }
            prim = prim->next;
        }

        self->ext.stpopupj.firstStarPrim = prim;
        UnkPolyFunc2(prim);
        prim->tpage = 26;
        prim->clut = PAL_UNK_19E; // Black to light grey gradient
        prim->u0 = 0;
        prim->u1 = 16;
        prim->u2 = prim->u0;
        prim->u3 = prim->u1;
        prim->v0 = 64;
        prim->v1 = prim->v0;
        prim->v2 = 80;
        prim->v3 = prim->v2;
        LOH(prim->next->r2) = 14;
        LOH(prim->next->b2) = 14;
        prim->next->b3 = 128;
        prim->priority = SN_PRI(192);
        prim->drawMode = DRAW_HIDE;
        prim = prim->next;
        prim = prim->next;
        self->ext.stpopupj.boxPrim = prim;
        prim->type = PRIM_G4;
        prim->tpage = 26;
        prim->clut = PAL_FILL_WHITE; // All white palette
        prim->u0 = 0;
        prim->u1 = 64;
        prim->u2 = prim->u0;
        prim->u3 = prim->u1;
        prim->v0 = 192;
        prim->v1 = prim->v0;
        prim->v2 = 255;
        prim->v3 = prim->v2;
        prim->x2 = prim->x0 = STAGE_NAME_BOX_LEFT_X;
        prim->y1 = prim->y0 = 155;
        prim->x3 = prim->x1 = STAGE_NAME_BOX_RIGHT_X;
        prim->y3 = prim->y2 = BOX_BOTTOM_Y;
        // Top of box #102800
        prim->r0 = 16;
        prim->g0 = 40;
        prim->b0 = 0;
        LOW(prim->r1) = LOW(prim->r0);
        // Bottom of box #080038
        prim->r2 = 8;
        prim->g2 = 0;
        prim->b2 = 56;
        LOW(prim->r3) = LOW(prim->r2);
        prim->priority = SN_PRI(176);
        prim->drawMode = DRAW_TRANSP | DRAW_TPAGE | DRAW_COLORS;
        prim = prim->next;
        self->step = RT_STAGE_NAME_RENDER;
    case RT_STAGE_NAME_RENDER:
        switch (self->step_s) {
        case RT_STAGE_NAME_RENDER_INIT:
            prim = self->ext.stpopupj.firstTextPrim;
            for (i = 0; i < 2; i++) {
                prim->u0 = prim->u2 = 128;
                prim->v0 = prim->v1 = TEXT_V;
                prim->v2 = prim->v3 = prim->v0 + 2;
                prim->x3 = prim->x1 = i * 3 + TEXT_X;
                prim->x0 = prim->x2 = i * 3 + TEXT_X;
                prim->y1 = prim->y0 = i * 2 + TEXT_Y;
                prim->y3 = prim->y2 = prim->y0 + 2;
                prim = prim->next;
            }

            prim = self->ext.stpopupj.boxPrim;
            prim->x0 = prim->x2 = 128;
            prim->x1 = prim->x3 = 128;
            prim->y0 = prim->y1 = BOX_INITIAL_Y;
            prim->y2 = prim->y3 = BOX_INITIAL_Y;
            self->step_s++;
        case RT_STAGE_NAME_DRAW_BOX:
            primsSet = 0;
            prim = self->ext.stpopupj.boxPrim;
            if (prim->y0 > 155) {
                prim->y0 -= 4;
                prim->y1 = prim->y0;
                prim->y2 += 4;
                prim->y3 = prim->y2;
                primsSet |= 1;
            }

            if (prim->x0 > STAGE_NAME_BOX_LEFT_X * 2) {
                prim->x0 -= 8;
                prim->x2 = prim->x0;
                prim->x1 += 8;
                prim->x3 = prim->x1;
                primsSet |= 1;
            }

            if (!primsSet) {
                self->step_s++;
                prim = self->ext.stpopupj.firstTextPrim;
                prim = prim->next;
                prim->drawMode = DRAW_TRANSP | DRAW_TPAGE | DRAW_COLORS;
                prim = self->ext.stpopupj.firstStarPrim;
                prim->drawMode =
                    DRAW_TRANSP | DRAW_TPAGE | DRAW_TPAGE2 | DRAW_COLORS;
            }
            break;
        case RT_STAGE_NAME_DRAW_TEXT:
            prim = self->ext.stpopupj.firstTextPrim;
            for (i = 0; i < 2; i++) {
                prim->u0 -= 8;
                prim->u2 = prim->u0;
                prim->x0 -= 8;
                prim->x2 = prim->x0;
                starRightX = prim->x0;
                starTopY = prim->y0;
                prim = prim->next;
            }

            prim = self->ext.stpopupj.firstStarPrim;
            prim->next->x1 = starRightX;
            prim->next->y0 = starTopY;
            LOH(prim->next->tpage) -= 128;
            UnkPrimHelper(prim);
            prim = self->ext.stpopupj.firstTextPrim;
            if (!prim->u0) {
                self->step_s = RT_STAGE_NAME_VERTICAL_REVEAL;
            }
            break;
        case RT_STAGE_NAME_VERTICAL_REVEAL:
            prim = self->ext.stpopupj.firstStarPrim;
            PrimDecreaseBrightness(prim, 4);
            if (!(g_Timer % 2)) {
                prim = self->ext.stpopupj.firstTextPrim;
                for (i = 0; i < 2; i++) {
                    if (prim->y0 > i * 2 + 157) {
                        prim->v0--;
                        prim->v1 = prim->v0;
                        prim->y0--;
                        prim->y1 = prim->y0;
                    } else {
                        self->step_s = RT_STAGE_NAME_HOLD_TEXT;
                    }
                    if (prim->y2 < i * 2 + PRIM_BOTTOM_Y) {
                        prim->v2++;
                        prim->v3 = prim->v2;
                        prim->y2++;
                        prim->y3 = prim->y2;
                    }
                    prim = prim->next;
                }
            }
            break;
        case RT_STAGE_NAME_HOLD_TEXT:
            self->step = RT_STAGE_NAME_SET_FLAG;
            self->ext.stpopupj.timer = 32;
            break;
        }
        break;
    case RT_STAGE_NAME_WIPE_AWAY:
        if (self->step_s != 0) {
            (void)1;
            return;
        }

        prim = self->ext.stpopupj.boxPrim;
        prim->x1 -= 4; // Aligns right side of box with right side of text
        boxRightX = prim->x3 = prim->x1;
        prim = self->ext.stpopupj.firstTextPrim;
        for (i = 0; i < 2; i++) {
            if (prim->x1 > boxRightX) {
                prim->x1 -= 4;
                prim->x3 = prim->x1;
                if (prim->x1 < prim->x0) {
                    prim->drawMode = DRAW_HIDE;
                }
                prim->u1 -= 4;
                prim->u3 = prim->u1;
            }
            prim = prim->next;
        }

        prim = self->ext.stpopupj.boxPrim;
        if (prim->x0 > prim->x1) {
            DestroyEntity(self);
            return;
        }
        break;
    case RT_STAGE_NAME_SET_FLAG:
        if (!--self->ext.stpopupj.timer) {
            g_CastleFlags[STAGE_FLAG] = true;
            self->step_s = 0;
            self->step = RT_STAGE_NAME_WIPE_AWAY;
        }
        break;
    }
}
