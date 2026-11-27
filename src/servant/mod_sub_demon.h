// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the Demon's subtitles (mod_sub.h).
// Written by the subtitle generator (_wsl/edit/sub/gen_fam_sub.py): text
// from the transcripts (claude/familiar-subtitles.md); XA boxes start
// at the decoded clips' pauses (4-frame units since the stream started),
// call-outs hold for the clip + 20 frames (at least 60), in 4-frame units.
// Boxes are split by \f, lines by \n.
const char* const g_ModSubStr[] = { // (not static: mod_sub.s reads it)
    "Command me,\nmy lord and master!",
    "Pleased to meet you.\nI am ready to serve.",
    "Pleased to meet you, Master.\nNow, let us go.",
    "I'm ready to serve, master.",
    "Sorry to keep you waiting.\nI am now prepared.",
    "I apologize\nfor making you wait.Now, let us go.",
    "Hmm, a switch.\nWhy don't I press it and see?",
    "Hmm? There is a switch.\nPerhaps I should press it.",
    "Hmm, why is there\na switch here?Shall I try pressing it?",
    "Hmm, this switch hasn't\nbeen pressed yet.",
    "Hmm? This switch still\nhasn't been pressed.",
    "Take that!",
    "Go!",
    "Die!",
    "Fire Spear!",
    "Ice Spear!",
    "Frost Spear!",
    "Thunder Spear!",
    "Lightning Spear!",
    "Thunder Blade!",
    "Eat!",
    "Take this!",
};
const ModSubLine g_ModSubLines[] = { // (not static: mod_sub.s reads it)
    {0x4E8, {{0, 0, {0, 0, 0}}, {1, 0, {0, 0, 0}}, {2, 0, {0, 0, 0}}}},
    {0x4ED, {{3, 0, {0, 0, 0}}, {4, 0, {0, 0, 0}}, {5, 0, {31, 0, 0}}}},
    {0x4EE, {{6, 0, {0, 0, 0}}, {7, 0, {0, 0, 0}}, {8, 0, {50, 0, 0}}}},
    {0x4EF, {{9, 0, {0, 0, 0}}, {7, 0, {0, 0, 0}}, {10, 0, {0, 0, 0}}}},
    {0x8A1, {{11, 18, {0, 0, 0}}, {12, 15, {0, 0, 0}}, {12, 15, {0, 0, 0}}}},
    {0x8A2, {{13, 18, {0, 0, 0}}, {13, 16, {0, 0, 0}}, {13, 18, {0, 0, 0}}}},
    {0x8A3, {{14, 23, {0, 0, 0}}, {14, 23, {0, 0, 0}}, {14, 28, {0, 0, 0}}}},
    {0x8A4, {{15, 22, {0, 0, 0}}, {15, 22, {0, 0, 0}}, {16, 28, {0, 0, 0}}}},
    {0x8A5, {{17, 25, {0, 0, 0}}, {17, 25, {0, 0, 0}}, {18, 32, {0, 0, 0}}}},
    {0x8A6, {{18, 27, {0, 0, 0}}, {18, 27, {0, 0, 0}}, {19, 23, {0, 0, 0}}}},
    {0x8A7, {{20, 15, {0, 0, 0}}, {20, 15, {0, 0, 0}}, {21, 15, {0, 0, 0}}}},
};
