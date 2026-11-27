// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the NoseDemon's subtitles (mod_sub.h).
// Written by the subtitle generator (_wsl/edit/sub/gen_fam_sub.py): text
// from the transcripts (claude/familiar-subtitles.md); XA boxes start
// at the decoded clips' pauses (4-frame units since the stream started),
// call-outs hold for the clip + 20 frames (at least 60), in 4-frame units.
// Boxes are split by \f, lines by \n.
const char* const g_ModSubStr[] = { // (not static: mod_sub.s reads it)
    "Hellooo, everybody! How are we\nall doing tonight? Hm? You'remy master? Huh... I'm way\nbetter-looking. Okay, let'sroll!",
    "Heyheyehey! How's everybody\ndoin' tonight!? Wait a minute,huh!? You are my master!? Not\nmuch of a looker, are ya?Well, we can't all be perfect!\nOff we go! Woo!",
    "And a big hello to all the\nhigh school girls out there!Hm? You're my master? Huh...\nI'm way prettier. Okay, let'sroll!",
    "Castlevania fans everywhere,\nthanks for waiting! C'mon, Al-baby, chop chop!",
    "And we're back! Hey, sorry to\nkeep ya waiting! Ya miss me,Al? Yeah, I thought so. Come\non, you and me! Let's go!",
    "Ta-da-daaa! Let's get this\nshow on the road!",
    "Tadaa! I'm back!",
    "Ooh, a switch in a place like\nthis? And now, this week's bigfeature... Boop!",
    "Oh hey, what's this!? Some\nkinda switch!? I much prefershiny red buttons! But this...\nWILL... DO!",
    "Oh my, nobody's pressed this\nswitch yet! Here we go...Boop!",
    "Drop dead!",
    "Die already!",
    "Burn to ashes!",
    "Freeze!",
    "I'm gonna shock ya!",
    "Lightning Lance!",
    "This is kinda weird!",
    "Destroyed.",
};
const ModSubLine g_ModSubLines[] = { // (not static: mod_sub.s reads it)
    {0x45E, {{0, 0, {83, 124, 0}}, {1, 0, {75, 130, 0}}, {0, 0, {83, 124, 0}}}},
    {0x45F, {{2, 0, {80, 139, 0}}, {1, 0, {75, 130, 0}}, {2, 0, {80, 140, 0}}}},
    {0x464, {{3, 0, {86, 0, 0}}, {4, 0, {62, 0, 0}}, {3, 0, {71, 0, 0}}}},
    {0x465, {{5, 0, {0, 0, 0}}, {6, 0, {0, 0, 0}}, {5, 0, {0, 0, 0}}}},
    {0x466, {{7, 0, {92, 0, 0}}, {8, 0, {67, 0, 0}}, {7, 0, {93, 0, 0}}}},
    {0x467, {{9, 0, {80, 0, 0}}, {8, 0, {67, 0, 0}}, {9, 0, {80, 0, 0}}}},
    {0x8AB, {{10, 23, {0, 0, 0}}, {11, 24, {0, 0, 0}}, {10, 23, {0, 0, 0}}}},
    {0x8AC, {{12, 22, {0, 0, 0}}, {12, 22, {0, 0, 0}}, {12, 22, {0, 0, 0}}}},
    {0x8AD, {{13, 20, {0, 0, 0}}, {13, 20, {0, 0, 0}}, {13, 20, {0, 0, 0}}}},
    {0x8AE, {{14, 27, {0, 0, 0}}, {14, 27, {0, 0, 0}}, {14, 27, {0, 0, 0}}}},
    {0x8AF, {{15, 25, {0, 0, 0}}, {15, 25, {0, 0, 0}}, {15, 25, {0, 0, 0}}}},
    {0x8B0, {{16, 25, {0, 0, 0}}, {16, 25, {0, 0, 0}}, {16, 25, {0, 0, 0}}}},
    {0x8B1, {{17, 15, {0, 0, 0}}, {17, 15, {0, 0, 0}}, {17, 15, {0, 0, 0}}}},
};
