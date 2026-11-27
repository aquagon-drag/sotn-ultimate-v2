// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the NoseDemon's subtitles (mod_sub.h).
// Written by the subtitle generator (_wsl/edit/sub/gen_fam_sub.py): text
// from the transcripts (claude/familiar-subtitles.md); XA boxes start
// at the decoded clips' pauses (4-frame units since the stream started),
// call-outs hold for the clip + 20 frames (at least 60), in 4-frame units.
// Boxes are split by \f, lines by \n.
const char* const g_ModSubStr[] = { // (not static: mod_sub.s reads it)
    "Hellooo, everybody!\nHow are we all doing tonight?Hm? You're my master? Huh...\nI'm way better-looking.Okay, let's roll!",
    "Heyheyehey! How's\neverybody doin' tonight!?Wait a minute, huh!?\nYou are my master!?Not much of a looker, are ya?\nWell, we can't all be perfect!Off we go! Woo!",
    "And a big hello to all the\nhigh school girls out there!Hm? You're my master?\nHuh... I'm way prettier.Okay, let's roll!",
    "Castlevania fans everywhere,\nthanks for waiting!C'mon, Al-baby, chop chop!",
    "And we're back!\nHey, sorry to keep ya waiting!Ya miss me, Al?\nYeah, I thought so.Come on, you and me! Let's go!",
    "Ta-da-daaa! Let's get\nthis show on the road!",
    "Tadaa! I'm back!",
    "Ooh, a switch\nin a place like this?And now, this week's\nbig feature...Boop!",
    "Oh hey, what's this!?\nSome kinda switch!?I much prefer\nshiny red buttons!But this... WILL... DO!",
    "Oh my, nobody's pressed\nthis switch yet!Here we go... Boop!",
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
    {0x45E, {{0, 0, {53, 124, 0}}, {1, 0, {54, 104, 179}}, {0, 0, {54, 124, 0}}}},
    {0x45F, {{2, 0, {80, 123, 0}}, {1, 0, {54, 104, 179}}, {2, 0, {80, 124, 0}}}},
    {0x464, {{3, 0, {71, 0, 0}}, {4, 0, {50, 88, 0}}, {3, 0, {71, 0, 0}}}},
    {0x465, {{5, 0, {0, 0, 0}}, {6, 0, {0, 0, 0}}, {5, 0, {0, 0, 0}}}},
    {0x466, {{7, 0, {60, 92, 0}}, {8, 0, {51, 90, 0}}, {7, 0, {60, 93, 0}}}},
    {0x467, {{9, 0, {61, 0, 0}}, {8, 0, {51, 90, 0}}, {9, 0, {61, 0, 0}}}},
    {0x8AB, {{10, 23, {0, 0, 0}}, {11, 24, {0, 0, 0}}, {10, 23, {0, 0, 0}}}},
    {0x8AC, {{12, 22, {0, 0, 0}}, {12, 22, {0, 0, 0}}, {12, 22, {0, 0, 0}}}},
    {0x8AD, {{13, 20, {0, 0, 0}}, {13, 20, {0, 0, 0}}, {13, 20, {0, 0, 0}}}},
    {0x8AE, {{14, 27, {0, 0, 0}}, {14, 27, {0, 0, 0}}, {14, 27, {0, 0, 0}}}},
    {0x8AF, {{15, 25, {0, 0, 0}}, {15, 25, {0, 0, 0}}, {15, 25, {0, 0, 0}}}},
    {0x8B0, {{16, 25, {0, 0, 0}}, {16, 25, {0, 0, 0}}, {16, 25, {0, 0, 0}}}},
    {0x8B1, {{17, 15, {0, 0, 0}}, {17, 15, {0, 0, 0}}, {17, 15, {0, 0, 0}}}},
};
