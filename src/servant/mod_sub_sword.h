// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the Sword's subtitles (mod_sub.h).
// Written by the subtitle generator (_wsl/edit/sub/gen_fam_sub.py): text
// from the transcripts (claude/familiar-subtitles.md); XA boxes start
// at the decoded clips' pauses (4-frame units since the stream started),
// call-outs hold for the clip + 20 frames (at least 60), in 4-frame units.
// Boxes are split by \f, lines by \n.
const char* const g_ModSubStr[] = { // (not static: mod_sub.s reads it)
    "Have you power\nenough to wield me?",
    "Are you worthy to wield me?",
    "Do you possess\nthe capability to wield me?",
    "I won't let you get in my way.",
    "I shan't allow you\nto hold me back.",
    "You have grown mighty,\nmy master.I grant you my power.",
    "Bravo. You must be one\nforetold to wield me.",
    "Such wonderful skills.I acknowledge you as my master\nand will lend you my strength.",
    "It's my pleasure.",
    "It is an honor to serve.",
    "'Tis an honor.",
    "Slash!",
    "Cut!",
    "Slice!",
    "Render!",
    "Cleave!",
    "Tear open the heavens!",
    "There is nothing I cannot cut!",
    "Dark Edge!",
    "Darkness Edge!",
    "Gather, brother soul blades!",
    "The power of all upon one.",
    "A hundred blades made\nunto one... Gather here!",
};
const ModSubLine g_ModSubLines[] = { // (not static: mod_sub.s reads it)
    {0x4FB, {{0, 0, {0, 0, 0}}, {1, 0, {0, 0, 0}}, {2, 0, {0, 0, 0}}}},
    {0x4FC, {{3, 0, {0, 0, 0}}, {1, 0, {0, 0, 0}}, {4, 0, {0, 0, 0}}}},
    {0x4FE, {{5, 0, {35, 0, 0}}, {6, 0, {0, 0, 0}}, {7, 0, {31, 0, 0}}}},
    {0x4FF, {{8, 0, {0, 0, 0}}, {9, 0, {0, 0, 0}}, {10, 0, {0, 0, 0}}}},
    {0x8B2, {{11, 22, {0, 0, 0}}, {11, 19, {0, 0, 0}}, {12, 15, {0, 0, 0}}}},
    {0x8B3, {{13, 20, {0, 0, 0}}, {14, 19, {0, 0, 0}}, {15, 15, {0, 0, 0}}}},
    {0x8B4, {{16, 27, {0, 0, 0}}, {16, 27, {0, 0, 0}}, {17, 32, {0, 0, 0}}}},
    {0x8B5, {{18, 22, {0, 0, 0}}, {18, 22, {0, 0, 0}}, {19, 20, {0, 0, 0}}}},
    {0x8B6, {{20, 34, {0, 0, 0}}, {21, 40, {0, 0, 0}}, {22, 49, {0, 0, 0}}}},
};
