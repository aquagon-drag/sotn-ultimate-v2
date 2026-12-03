// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: the Castle Keep talk with Richter and Maria after
// Richter is saved, as in the JP PS1 and the PSP (the US cut it, but its
// English takes stayed on the disc: voice slots 0x3FC Richter, 0x3FD Maria).
// Back in the normal castle's Keep, Up near one of them plays their line.
// They stay until Alucard leaves the Reverse Keep (Gerardo, 2026-12-03):
// a room of the Reverse Clock Tower or the Anti-Chapel was loaded (castle
// flag TOP_TALK_FLAG, set by their InitRoomEntities: create_entity.h
// MOD_TOP_TALK_LEAVE), or (saves from before that) a map cell just past
// one of those two exits is explored. The corridors between the Keep and
// them are cells of both stages, so the map alone cannot tell. (The Keep's
// third neighbour, its own warp room, is not leaving it.) The two scripts below are the PS1 Script's (the US
// takes' wording); psp_script.py makes their PSP, PS1-hold and Retrans
// copies from the voice ids (C_ARRAYS, as CEN's Saturn fight). Included by
// src/st/top/cutscene.c after its .bss.
#if defined(MOD_SATURN) && defined(VERSION_US)
#define MOD_TOP_TALK
#ifndef MOD_RO
#define MOD_RO __attribute__((section(".rodata")))
#endif

// clang-format off
u8 g_ModTopTalkRic[] MOD_RO = {
    PLAY_SOUND(0x10), SCRIPT_UNKNOWN_11(), SET_POS(60, 28), LOAD_PORTRAIT(0x80189434, 1),
    SET_PORTRAIT(2, 129), SCRIPT_UNKNOWN_11(), PLAY_SOUND(0x3FC), WAIT_FOR_SOUND(), SET_SPEED(2),
    'S', 'h', 'a', 'f', 't', ',', ' ', 't', 'h', 'e', ' ', 'd', 'a', 'r', 'k', LINE_BREAK(),
    SET_WAIT(4),
    'p', 'r', 'i', 'e', 's', 't', ',', ' ', 'i', 's', ' ', 'i', 'n', ' ', 't', 'h', 'e',
    LINE_BREAK(), SET_WAIT(4), 'o', 't', 'h', 'e', 'r', ' ', 'c', 'a', 's', 't', 'l', 'e', '.',
    LINE_BREAK(), SET_WAIT(24),
    'H', 'e', '\'', 's', ' ', 't', 'r', 'y', 'i', 'n', 'g', ' ', 't', 'o', LINE_BREAK(),
    SET_WAIT(4),
    'r', 'e', 's', 'u', 'r', 'r', 'e', 'c', 't', ' ', 'D', 'r', 'a', 'c', 'u', 'l', 'a', '.',
    LINE_BREAK(), SET_WAIT(24),
    'Y', 'o', 'u', ' ', 'm', 'u', 's', 't', ' ', 'h', 'u', 'r', 'r', 'y', '!', SET_WAIT(56),
    SCRIPT_UNKNOWN_11(), NEXT_DIALOG(), CLOSE_DIALOG(), SET_FLAG(2), SCRIPT_UNKNOWN_11(),
    SCRIPT_UNKNOWN_20(0x11), END_CUTSCENE(),
};
u8 g_ModTopTalkMar[] MOD_RO = {
    PLAY_SOUND(0x10), SCRIPT_UNKNOWN_11(), SET_POS(60, 28), LOAD_PORTRAIT(0x801886B4, 0),
    SET_PORTRAIT(1, 0), SCRIPT_UNKNOWN_11(), PLAY_SOUND(0x3FD), WAIT_FOR_SOUND(), SET_SPEED(2),
    'B', 'e', ' ', 'c', 'a', 'r', 'e', 'f', 'u', 'l', ',', ' ', 'A', 'l', 'u', 'c', 'a', 'r', 'd', '.',
    LINE_BREAK(), SET_WAIT(24), 'I', '\'', 'l', 'l', ' ', 'p', 'r', 'a', 'y', ' ', 'f', 'o', 'r',
    LINE_BREAK(), SET_WAIT(4), 'y', 'o', 'u', 'r', ' ', 's', 'o', 'u', 'l', '.', SET_WAIT(56),
    SCRIPT_UNKNOWN_11(), NEXT_DIALOG(), CLOSE_DIALOG(), SET_FLAG(2), SCRIPT_UNKNOWN_11(),
    SCRIPT_UNKNOWN_20(0x11), END_CUTSCENE(),
};

// clang-format on

// where the scene left them (assets/st/top/cutscene_events.yaml; Maria a
// step right of the spot where she knelt), in room pixels
#define TOP_TALK_RIC_X 832
#define TOP_TALK_MAR_X 880
#define TOP_TALK_Y 951
#define TOP_TALK_NEAR 0x28 // the PSP trigger's reach
// the scene's own entity slots
#define TOP_TALK_CUT (STAGE_ENTITY_START + 0x89)
#define TOP_TALK_RIC (STAGE_ENTITY_START + 0x8A)
#define TOP_TALK_MAR (STAGE_ENTITY_START + 0x8B)
// g_CastleMap (main.exe BSS, not in the stage links)
#define TOP_TALK_MAP ((u8*)0x8006BB74)
// the reverse map cells just outside the Reverse Keep: the Keep's normal
// neighbours (assets/st/*/rooms.json: NZ1, DAI) mirrored (63 - x, 63 - y),
// as RTOP mirrors TOP; RDAI has no rooms.json (job 876)
static const u8 g_ModTopTalkExit[][2] = {
    {22, 53},                                     // Reverse Clock Tower
    {34, 50}, {34, 52}, {34, 53}, {35, 50}, {35, 52}, {36, 51}, // Anti-Chapel
};
// set on entering the Reverse Clock Tower or the Anti-Chapel (also in
// src/st/rnz1/create_entity.c and src/st/rdai/create_entity.c); unused by
// the US game (the PSP's talk uses it)
#define TOP_TALK_FLAG 0xE2
#define TOP_TALK_ABS(x) ((x) < 0 ? -(x) : (x))

void func_pspeu_092496C8(Entity* self); // Richter, Maria: the PSP's
void func_pspeu_092497B0(Entity* self); // (post_richter_cutscene.c)
void CreateEntityFromCurrentEntity(u16 entityId, Entity* entity);

static u32 g_ModTopTalk; // the script the next EntityCutscene plays (0: the scene)

// Alucard left the Reverse Keep (the cells as DRA marks them: 5087C.c)
static s32 ModTopTalkGone(void) {
    u32 i, x, y;

    if (g_CastleFlags[TOP_TALK_FLAG]) {
        return 1;
    }
    for (i = 0; i < sizeof(g_ModTopTalkExit) / sizeof(g_ModTopTalkExit[0]); i++) {
        x = g_ModTopTalkExit[i][0];
        y = g_ModTopTalkExit[i][1];
        if (TOP_TALK_MAP[(x >> 2) + y * 16 + 2 * 4 * WIDTH_OF_MAP_ROW_IN_BYTES] &
            (1 << ((3 - (x & 3)) * 2))) {
            return 1;
        }
    }
    return 0;
}

static void ModTopTalkCtl(Entity* self) {
    Entity* player = &PLAYER;
    s16 dr, dm, d;

    switch (self->step) {
    case 1:
        if (player->step >= 2 || !(g_pads[0].tapped & PAD_UP) ||
            g_Entities[TOP_TALK_CUT].entityId) {
            break;
        }
        dr = player->posX.i.hi - g_Entities[TOP_TALK_RIC].posX.i.hi;
        dm = player->posX.i.hi - g_Entities[TOP_TALK_MAR].posX.i.hi;
        d = TOP_TALK_ABS(dm) < TOP_TALK_ABS(dr) ? dm : dr;
        if (d >= TOP_TALK_NEAR || d <= -TOP_TALK_NEAR) {
            break;
        }
        g_ModTopTalk =
            (u32)(TOP_TALK_ABS(dm) < TOP_TALK_ABS(dr) ? g_ModTopTalkMar
                                                      : g_ModTopTalkRic);
        g_CutsceneFlags = 0;
        g_PauseAllowed = false;
        g_unkGraphicsStruct.pauseEnemies = true;
        g_Player.padSim = PAD_NONE;
        g_Player.demo_timer = 1;
        // turn to the speaker
        if (d < 0 ? player->facingLeft : !player->facingLeft) {
            g_Player.padSim = d < 0 ? PAD_RIGHT : PAD_LEFT;
        }
        CreateEntityFromCurrentEntity(E_CUTSCENE, &g_Entities[TOP_TALK_CUT]);
        self->step = 2;
        break;
    case 2:
        g_Player.padSim = PAD_NONE;
        g_Player.demo_timer = 1;
        if (g_CutsceneFlags & 4) { // (the script's SET_FLAG(2))
            g_PauseAllowed = true;
            g_unkGraphicsStruct.pauseEnemies = false;
            self->step = 1;
        }
        break;
    }
}

// EntityCutscene's step 0 once the scene was played: this entity becomes
// the talk's controller (1), or there is nothing to do here (0)
static s32 ModTopTalkStart(Entity* self) {
    Entity* e;

    if (g_PlayableCharacter != PLAYER_ALUCARD ||
        !g_CastleFlags[INVERTED_CASTLE_UNLOCKED] || ModTopTalkGone()) {
        return 0;
    }
    e = &g_Entities[TOP_TALK_RIC];
    CreateEntityFromCurrentEntity(E_UNK_25, e);
    e->pfnUpdate = func_pspeu_092496C8;
    e->posX.i.hi = TOP_TALK_RIC_X - g_Tilemap.scrollX.i.hi;
    e->posY.i.hi = TOP_TALK_Y - g_Tilemap.scrollY.i.hi;
    e = &g_Entities[TOP_TALK_MAR];
    CreateEntityFromCurrentEntity(E_UNK_26, e);
    e->pfnUpdate = func_pspeu_092497B0;
    e->posX.i.hi = TOP_TALK_MAR_X - g_Tilemap.scrollX.i.hi;
    e->posY.i.hi = TOP_TALK_Y - g_Tilemap.scrollY.i.hi;
    g_ModTopTalk = 0;
    self->pfnUpdate = ModTopTalkCtl;
    self->step = 1;
    return 1;
}
#endif
