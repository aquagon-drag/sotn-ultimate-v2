// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: the PSP's "Quit" (its pause menu: Resume /
// Quicksave / Quit) as the last System row, in Alucard's System list
// (src/menu/sysopt.c, row 7) and Richter's / the Marias' (src/menu/
// charmenu.c, row 4). X on it asks ("Quit? X"), X again quits; moving
// off the row takes the question back. (A box
// like the Extra settings popups did not fit Alucard's file: sysopt.c has
// a few hundred bytes left.) Quitting goes back to the title screen as the
// game over does (HandleGameOver: the music out, then Game_Title, whose step 0 clears the stage, the entities and the
// primitives), once the music has stopped; here also the sound scripts the pause saved dropped (UnpauseSfxScripts would bring
// them back in the next game) and the menu's flag cleared.
// (include/sfx.h's values: charmenu.c has its own SFX defines, not sfx.h)
#ifndef SET_UNK_80
#define SET_UNK_80 0x80
#endif
void SetGameState(GameState gameState);
void PlaySfx(s16 sfxId); // (DRA's: a jal, smaller than through g_api)
extern s16 g_CurrentSfxScriptSfxIdCopy[];
bool func_80131F68(void); // xa_play_ck: a stop going on, or XA playing
static s32 g_QuitArm = 0; // 1: the row asks; 2 on: quitting (frames)

// the last X: the music out (as the game over; PlaySfx(SET_UNK_80) sets
// D_8013B61C at once, so xa_play_ck is true until the stop has run), then
// QuitPoll waits for silence before the title screen: its file load must not
// meet the stop's CD commands (quitting at once crashed wherever music
// played; fine in the silent save rooms). Until then the menu takes no
// input, nor Start (bestBusy holds DRA's Start: src/dra/menu.c)
static void QuitRow(s32 onRow) {
    if (g_QuitArm < 2) {
        if (!onRow) {
            g_QuitArm = 0;
            return;
        }
        if (!(g_pads[0].tapped & PAD_CROSS)) {
            return;
        }
        if (!g_QuitArm) {
            g_QuitArm = 1; // (the row's label answers: no sound, no room)
        } else {
            PlaySfx(SET_UNK_80);
            MOD_DUB_STATE->bestBusy = 1;
            g_QuitArm = 2;
        }
    }
    g_pads[0].tapped = 0; // (the list's own X would buzz)
}

// every frame the System window draws: once silent, the title
static void QuitPoll(void) {
    if (g_QuitArm != 2 || func_80131F68()) {
        return;
    }
    g_QuitArm = 0;
    MOD_DUB_STATE->bestBusy = 0;
    // (no SET_XA_PLAYBACK, unlike the game over: here it would resume the
    // stream the pause menu paused (SET_UNK_10, CD_SOUND_COMMAND_12): the old
    // music came back and held the CD, the title's load never ran)
    // (its four s16 as two words: at 0x8013B678 in DRA's BSS, 8-aligned)
    ((u32*)g_CurrentSfxScriptSfxIdCopy)[0] = 0;
    ((u32*)g_CurrentSfxScriptSfxIdCopy)[1] = 0;
    D_800973EC = 0;
    SetGameState(Game_Title);
}
#define QUIT_LABEL() (g_QuitArm ? _S("Quit? X") : _S("Quit"))
