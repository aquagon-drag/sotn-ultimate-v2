// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the HalfFaerie's subtitles (mod_sub.h).
// Written by the subtitle generator (_wsl/edit/sub/gen_fam_sub.py): text
// from the transcripts (claude/familiar-subtitles.md); XA boxes start
// at the decoded clips' pauses (4-frame units since the stream started),
// call-outs hold for the clip + 20 frames (at least 60), in 4-frame units.
// Boxes are split by \f, lines by \n.
const char* const g_ModSubStr[] = { // (not static: mod_sub.s reads it)
    "I've been looking forward to\nthis since I was an egg! I'lldo my best for you, Alucard!",
    "I've been waiting for this\nsince I was inside an egg! I'myours, Alucard!",
    "Let's do our best, Alucard!",
    "I am with you, Alucard.",
    "Go, go!",
    "Let's go!",
    "OK, let's give it our all!",
    "Are you ready?",
    "There is... something behind\nthis wall!",
    "I don't like this wall.",
    "This clearly looks fishy. What\ndo you think?",
    "Isn't this kind of odd?",
    "You'd surely be able to enter\nthis gap as mist.",
    "Um, it's so dark we can't see\nanything. You should transforminto THAT in moments like\nthis!",
    "Potion!",
    "Pain, pain, go away!",
    "I won't let you die!",
    "You mustn't die!",
    "No medicine left!",
    "No more left!",
};
const ModSubLine g_ModSubLines[] = { // (not static: mod_sub.s reads it)
    {0x4A1, {{0, 0, {56, 0, 0}}, {1, 0, {41, 0, 0}}, {0, 0, {56, 0, 0}}}},
    {0x4A4, {{2, 0, {0, 0, 0}}, {3, 0, {0, 0, 0}}, {2, 0, {0, 0, 0}}}},
    {0x4A5, {{4, 0, {0, 0, 0}}, {5, 0, {0, 0, 0}}, {4, 0, {0, 0, 0}}}},
    {0x4A7, {{6, 0, {0, 0, 0}}, {7, 0, {0, 0, 0}}, {6, 0, {0, 0, 0}}}},
    {0x4A8, {{8, 0, {0, 0, 0}}, {9, 0, {0, 0, 0}}, {8, 0, {0, 0, 0}}}},
    {0x4B8, {{10, 0, {0, 0, 0}}, {11, 0, {0, 0, 0}}, {10, 0, {0, 0, 0}}}},
    {0x4BC, {{12, 0, {0, 0, 0}}, {11, 0, {0, 0, 0}}, {12, 0, {0, 0, 0}}}},
    {0x4D4, {{13, 0, {56, 0, 0}}, {11, 0, {0, 0, 0}}, {13, 0, {56, 0, 0}}}},
    {0x893, {{14, 15, {0, 0, 0}}, {14, 18, {0, 0, 0}}, {14, 15, {0, 0, 0}}}},
    {0x894, {{15, 26, {0, 0, 0}}, {15, 28, {0, 0, 0}}, {15, 26, {0, 0, 0}}}},
    {0x895, {{16, 22, {0, 0, 0}}, {17, 25, {0, 0, 0}}, {16, 22, {0, 0, 0}}}},
    {0x896, {{18, 27, {0, 0, 0}}, {19, 23, {0, 0, 0}}, {18, 27, {0, 0, 0}}}},
};
