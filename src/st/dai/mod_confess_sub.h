// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate add-on (step 14): the confessional priest's subtitles,
// written by mods/sotn-ultimate edit (see e_confessional.c ModSub*).
// Per dub (PS1, PSP, JP): the frame each box starts (the clips' pauses)
// and its lines: US = ASCII for the 8x8 font, RT = text_rt.to_bios bytes
// for the RT pack's ModRtText.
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
static const char* const g_ModSubRt[3][3][2] = {
    {{"Come son\201C rest here\201D", ""}, {"In the name of the Father\201C", "the Son\201C and the Holy Spirit\201D"}, {"Amen\201D", ""}},
    {{"Rest your weary soul here\201D", ""}, {"May the Father\201C the Son and", "the Holy Ghost be with you\201D"}, {"Amen\201D", ""}},
    {{"Feel free to rest here", "for a while\201D"}, {"In the name of the Father\201C", "the Son\201C and the Holy Spirit\201D"}, {"Amen\201D", ""}},
};
