// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 14): the confessional priest's subtitles,
// written by mods/sotn-ultimate edit (see e_confessional.c ModSub*).
// Per dub (PS1, PSP, JP): the frame each box starts (the clips' pauses)
// and its lines (ASCII: the 8x8 font, or the patch's 8 px one under Retrans).
static const s16 g_ModSubAt[3][3] = {
    {0, 201, 462},
    {0, 153, 357},
    {0, 174, 330},
};
static const char* const g_ModSubUs[3][3][2] = {
    {{"Come son, rest here.", ""}, {"In the name of the Father,", "the Son, and the Holy Spirit."}, {"Amen.", ""}},
    {{"Rest your weary soul here.", ""}, {"May the Father, the Son and", "the Holy Ghost be with you."}, {"Amen.", ""}},
    {{"Feel free to rest here", "for a while."}, {"In the name of the Father,", "the Son, and the Holy Spirit."}, {"Amen.", ""}},
};
