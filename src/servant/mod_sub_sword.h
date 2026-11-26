// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the Sword's subtitles (mod_sub.h).
// Written by the subtitle generator (_wsl/edit/sub/gen_fam_sub.py): text
// from the transcripts (claude/familiar-subtitles.md); XA boxes start
// at the decoded clips' pauses (frames since the stream started),
// call-outs hold for the clip + 20 frames (at least 60).
// Boxes are split by \f, lines by \n.
static const char* const g_ModSubStr[] = {
    "Have you power enough to\nwield me?",
    "Are you worthy to wield me?",
    "Do you possess the capability\nto wield me?",
    "I won't let you get in my\nway.",
    "I shan't allow you to hold me\nback.",
    "You have grown mighty, my\nmaster. I grant you my power.",
    "Bravo. You must be one\nforetold to wield me.",
    "Such wonderful skills. I\nacknowledge you as my masterand will lend you my\nstrength.",
    "It's my pleasure.",
    "It is an honor to serve.",
    "'Tis an honor.",
    "Slash!",
    "Cut!",
    "Slice!",
    "Render!",
    "Cleave!",
    "Tear open the heavens!",
    "There is nothing I cannot\ncut!",
    "Dark Edge!",
    "Darkness Edge!",
    "Gather, brother soul blades!",
    "The power of all upon one.",
    "A hundred blades made unto\none... Gather here!",
};
static const ModSubLine g_ModSubLines[] = {
    {0x4FB, {{0, 0, {0, 0, 0}}, {1, 0, {0, 0, 0}}, {2, 0, {0, 0, 0}}}},
    {0x4FC, {{3, 0, {0, 0, 0}}, {1, 0, {0, 0, 0}}, {4, 0, {0, 0, 0}}}},
    {0x4FE, {{5, 0, {0, 0, 0}}, {6, 0, {0, 0, 0}}, {7, 0, {225, 0, 0}}}},
    {0x4FF, {{8, 0, {0, 0, 0}}, {9, 0, {0, 0, 0}}, {10, 0, {0, 0, 0}}}},
    {0x8B2, {{11, 85, {0, 0, 0}}, {11, 76, {0, 0, 0}}, {12, 60, {0, 0, 0}}}},
    {0x8B3, {{13, 80, {0, 0, 0}}, {14, 74, {0, 0, 0}}, {15, 60, {0, 0, 0}}}},
    {0x8B4, {{16, 106, {0, 0, 0}}, {16, 106, {0, 0, 0}}, {17, 127, {0, 0, 0}}}},
    {0x8B5, {{18, 85, {0, 0, 0}}, {18, 85, {0, 0, 0}}, {19, 79, {0, 0, 0}}}},
    {0x8B6, {{20, 133, {0, 0, 0}}, {21, 157, {0, 0, 0}}, {22, 194, {0, 0, 0}}}},
};
