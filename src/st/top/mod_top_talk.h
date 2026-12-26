// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on: the text of the Castle Keep talks (Richter's, then
// Maria's; mods/sotn-ultimate/src/castle/top_mod_keep_talk.h runs them as the
// PSP does). These are the PS1 Script's (the US takes' wording, voices 0x3FC
// and 0x3FD); psp_script.py makes their PSP, PS1-hold and Retrans copies from
// the voice ids (C_ARRAYS, as CEN's Saturn fight).
#ifndef MOD_RO
#define MOD_RO __attribute__((section(".rodata")))
#endif

// clang-format off
u8 g_ModTopTalkRic[] MOD_RO = {
    WAIT_FOR_FLAG(0), PLAY_SOUND(0x10), SCRIPT_UNKNOWN_11(), SET_POS(60, 28), LOAD_PORTRAIT(0x80189434, 1),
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
    WAIT_FOR_FLAG(0), PLAY_SOUND(0x10), SCRIPT_UNKNOWN_11(), SET_POS(60, 28), LOAD_PORTRAIT(0x801886B4, 1),
    SET_PORTRAIT(1, 1), SCRIPT_UNKNOWN_11(), PLAY_SOUND(0x3FD), WAIT_FOR_SOUND(), SET_SPEED(2),
    'B', 'e', ' ', 'c', 'a', 'r', 'e', 'f', 'u', 'l', ',', ' ', 'A', 'l', 'u', 'c', 'a', 'r', 'd', '.',
    LINE_BREAK(), SET_WAIT(24), 'I', '\'', 'l', 'l', ' ', 'p', 'r', 'a', 'y', ' ', 'f', 'o', 'r',
    LINE_BREAK(), SET_WAIT(4), 'y', 'o', 'u', 'r', ' ', 's', 'o', 'u', 'l', '.', SET_WAIT(56),
    SCRIPT_UNKNOWN_11(), NEXT_DIALOG(), CLOSE_DIALOG(), SET_FLAG(2), SCRIPT_UNKNOWN_11(),
    SCRIPT_UNKNOWN_20(0x11), END_CUTSCENE(),
};

// clang-format on
