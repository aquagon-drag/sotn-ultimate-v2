// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 15): the Faerie's subtitles (mod_sub.h).
// Written by the subtitle generator (_wsl/edit/sub/gen_fam_sub.py): text
// from the transcripts (claude/familiar-subtitles.md); XA boxes start
// at the decoded clips' pauses (4-frame units since the stream started),
// call-outs hold for the clip + 20 frames (at least 60), in 4-frame units.
// Boxes are split by \f, lines by \n.
const char* const g_ModSubStr[] = { // (not static: mod_sub.s reads it)
    "Thank you for giving me life.",
    "You blessed me with life.\nI'm your servant.",
    "I thank you from the bottom of\nmy heart for giving me life.",
    "Your word is my command.",
    "As master wishes.",
    "Everything is for the sake\nof my master...",
    "Let's go!",
    "You can count on me!",
    "Let's do our best.",
    "I'll follow you anywhere.",
    "Another wonderful day.",
    "Let's work hard again today.",
    "There is something\nfunny about this wall...",
    "Something about this wall...",
    "This wall looks suspicious...",
    "This is really\nsuspicious looking.",
    "Isn't this a little\nsuspicious?",
    "You know, this looks\nkind of fishy...",
    "If only you could\ntransform into mist.",
    "You could slip through this\ngap if you turned into mist.",
    "Don't forget that some animals\ncan live in complete darkness.",
    "Remember that some animals\nare fine evenin pitch-black darkness.",
};
const ModSubLine g_ModSubLines[] = { // (not static: mod_sub.s reads it)
    {0x472, {{0, 0, {0, 0, 0}}, {1, 0, {0, 0, 0}}, {2, 0, {0, 0, 0}}}},
    {0x473, {{3, 0, {0, 0, 0}}, {4, 0, {0, 0, 0}}, {5, 0, {0, 0, 0}}}},
    {0x476, {{6, 0, {0, 0, 0}}, {7, 0, {0, 0, 0}}, {8, 0, {0, 0, 0}}}},
    {0x479, {{9, 0, {0, 0, 0}}, {10, 0, {0, 0, 0}}, {11, 0, {0, 0, 0}}}},
    {0x47A, {{12, 0, {0, 0, 0}}, {13, 0, {0, 0, 0}}, {14, 0, {0, 0, 0}}}},
    {0x48A, {{15, 0, {0, 0, 0}}, {16, 0, {0, 0, 0}}, {17, 0, {0, 0, 0}}}},
    {0x48E, {{18, 0, {0, 0, 0}}, {16, 0, {0, 0, 0}}, {19, 0, {0, 0, 0}}}},
    {0x492, {{20, 0, {0, 0, 0}}, {16, 0, {0, 0, 0}}, {21, 0, {40, 0, 0}}}},
};
