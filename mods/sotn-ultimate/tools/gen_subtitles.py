#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""SOTN Ultimate: the subtitles pack (src/subtitles/subtitles.c).

The lines the subtitle engine shows: a voice or sound id, how long the line
stays up, where it plays, who says it (the band goes over that one's head)
and its text ('\\n' starts a second row; a row holds 30 characters on the
256-wide play screen). A block of the language pack: tools/gen_jp_retrans.py
puts it after the JP text and its address in the area's last word
(game_mod.h MOD_SUB_PTR), so the resident keeps only the engine; another
language's pack would carry its own lines the same way:

  "SUB1", u16 count, u16 0, then count entries {u16 id, u16 frames, u8 stage,
  u8 flags mask, u8 flags value (MOD_STATUS_FLAGS & mask == value), u8 who,
  u16 text, u16 box text (0: none); offsets from the block's start}, then
  the texts (0-ended).

The box text: the line rewrapped for the free box beside the Librarian's
chair (rows up to 190, 13 characters a row), shown there while his menus
fill the rest of the screen.

The lines: the familiars' and the priest's in every dub (dub_subtitles.py), and
upstream's (2026-12-10; Japanese transcribed):
  - the Saturn Maria fight's spoken battle clips (Saturn SD_TMARI voices,
    Japanese in every dub);
  - the Librarian's voice-only lines and Alucard's in the shop, with the JP
    dub (its PSP Japanese takes 170a-180a; the other dubs say them in
    English).
The subtitles idea comes from the SOTN Ultimate add-on (Gerardo, aquagon-drag).
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dub_subtitles import DUB_LINES, FILLED, PRIEST  # noqa: E402  (every dub's)

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../.."))
ROW_MAX = 30
BOX_MAX = 13  # subtitles.c SUB_BOX_*

# where: (stage, MOD_STATUS_FLAGS mask, value); who: subtitles.c SUB_W_*
STAGE_CEN, STAGE_LIB, STAGE_DAI = 0x08, 0x02, 0x06  # include/game.h
FLAG_MARIA_BOSS_PSP, FLAG_JP_DUB = 0x04, 0x20  # mod/characters.h, mod/dubs.h
SAT_MARIA = (STAGE_CEN, FLAG_MARIA_BOSS_PSP, 0)  # the Saturn boss fight
LIB_JP = (STAGE_LIB, FLAG_JP_DUB, FLAG_JP_DUB)  # the Long Library, JP dub
W_NONE = 0  # no speaker: low in the middle
# the small box at the bottom between the minimap's two bottom places (17
# characters a row; the priest, 2026-12-11)
W_LOW = 4
W_FAMILIAR = 5  # the familiar (always entity 4)
FLAG_PS1_DUB = 0x08  # mod/dubs.h
DUB_VALUES = (FLAG_PS1_DUB, 0, FLAG_JP_DUB)  # PS1, PSP, JP: of both bits
# the PS1 dub with Extra settings "Missing lines" Japanese (MOD_ULT_FILL_JP):
# the familiars it fills with the Japanese takes (mod/options.h MOD_XA_FILL).
# who | FILL_JP asks the engine for that option too; such a line comes after
# the other PS1 one (the last match is shown)
FILL_JP = 0x80
# frames of a voice's line: shown while it plays (subtitles.h SUB_VOICE)
VOICE = 0x7000
LOW_MAX = 17
W_MARIA, W_LIBRARIAN, W_ALUCARD = 1, 2, 3


def cen_sfx(name):
    """an id from src/st/cen/mod_cen_sfx.h (gen_cen_sounds.py)"""
    h = open(os.path.join(ROOT, "src/st/cen/mod_cen_sfx.h")).read()
    return int(re.search(r"#define %s (0x[0-9A-Fa-f]+)" % name, h).group(1), 16)


LINES = [
    # (id, frames, where, who, text[, box text])
    (cen_sfx("MOD_SFX_MB_DASH"), 90, SAT_MARIA, W_MARIA, "Guardian Knuckle!"),
    (cen_sfx("MOD_SFX_MB_HOLY"), 90, SAT_MARIA, W_MARIA, "O Lord, pass judgment!"),
    (cen_sfx("MOD_SFX_MB_SUMMON"), 100, SAT_MARIA, W_MARIA,
     "Everyone, lend me\nyour strength!"),
    # the Librarian (src/st/lib/e_shop.c; 0x3B9: his visit script's greeting,
    # 0x3B7 the same take)
    (0x3B9, 280, LIB_JP, W_LIBRARIAN, "Oh, Lord Alucard...\nWhat else may I do for you?",
     "Oh, Lord\nAlucard...\nWhat else may\nI do for you?"),
    (0x3B7, 280, LIB_JP, W_LIBRARIAN, "Oh, Lord Alucard...\nWhat else may I do for you?",
     "Oh, Lord\nAlucard...\nWhat else may\nI do for you?"),
    (0x3A9, 90, LIB_JP, W_ALUCARD, "I'm interested in this.",  # NA_VO_AL_INTERESTED
     "I'm\ninterested\nin this."),
    (0x3B3, 195, LIB_JP, W_LIBRARIAN, "Then please, have a look\nat this.",
     "Then please,\nhave a look\nat this."),
    (0x3AD, 190, LIB_JP, W_LIBRARIAN, "Thank you very much.",  # NA_VO_ML_THANKS
     "Thank you\nvery much."),
    (0x3AE, 100, LIB_JP, W_LIBRARIAN, "Well then...", "Well then..."),
    (0x3B2, 160, LIB_JP, W_LIBRARIAN, "Please do come again.",  # NA_VO_ML_FAREWELL
     "Please do\ncome again."),
]


# the familiars' and the priest's lines, by dub (tools/dub_subtitles.py)
def dub_lines(sid, frames, cols, stage, who, filled):
    if not isinstance(frames, tuple):
        frames = (frames,) * 3
    for d, value in enumerate(DUB_VALUES):
        # (a filled familiar with the PS1 dub: the PSP's takes)
        k = 1 if filled and not d else d
        LINES.append((sid, frames[k] or VOICE, (stage, FLAG_PS1_DUB | FLAG_JP_DUB, value), who, cols[k]))
    if filled:
        LINES.append((sid, frames[0] or VOICE, (stage, FLAG_PS1_DUB | FLAG_JP_DUB, FLAG_PS1_DUB),
                      who | FILL_JP, cols[0]))


for _name, _fam in DUB_LINES.items():
    for _sid, _frames, *_cols in _fam:
        dub_lines(_sid, _frames, _cols, 0xFF, W_FAMILIAR, _name in FILLED)
dub_lines(PRIEST[0], PRIEST[1], PRIEST[2:], STAGE_DAI, W_LOW, False)
# the Nose Demon's idle lines (about 5 minutes standing still; only the
# Japanese takes speak): wording upstream's, 2026-12-14
for _sid, _frames, _text in ((0x46C, 148, "I'm kinda bored, y'know..."),
                             (0x46D, 129, "Isn't there anything to do?")):
    LINES.append((_sid, _frames, (0xFF, FLAG_JP_DUB, FLAG_JP_DUB), W_FAMILIAR, _text))
    LINES.append((_sid, _frames, (0xFF, FLAG_PS1_DUB | FLAG_JP_DUB, FLAG_PS1_DUB), W_FAMILIAR | FILL_JP, _text))


def build():
    """the block's bytes (4-aligned)"""
    head = struct.pack("<4sHH", b"SUB1", len(LINES), 0)
    ent_len = 12 * len(LINES)
    texts = b""
    ents = b""
    seen = {}
    def put(text, limit):
        nonlocal texts
        if isinstance(text, list):  # pages: (start frame, text)
            for row in "\n".join(t for _, t in text).split("\n"):
                assert len(row) <= limit, "subtitle row too long: %s" % row
            enc = text[0][1].encode("ascii")
            for start, t in text[1:]:
                assert 0 < start < 1024, start
                enc += bytes([1, max(1, start // 4)]) + t.encode("ascii")
            key = enc
            if key not in seen:
                seen[key] = len(head) + ent_len + len(texts)
                texts += enc + b"\0"
            return seen[key]
        for row in text.split("\n"):
            assert len(row) <= limit, "subtitle row too long (%d > %d): %s" % (len(row), limit, row)
            assert all(0x20 <= ord(c) < 0x7F for c in row), "not ASCII: %s" % row
        if text not in seen:
            seen[text] = len(head) + ent_len + len(texts)
            texts += text.encode("ascii") + b"\0"
        return seen[text]

    for line in LINES:
        sid, frames, where, who, text = line[:5]
        if who == W_LOW:
            for _, t in (text if isinstance(text, list) else [(0, text)]):
                for row in t.split("\n"):
                    assert len(row) <= LOW_MAX, "bottom box row too long: %s" % row
        box = put(line[5], BOX_MAX) if len(line) > 5 else 0
        ents += struct.pack("<HHBBBBHH", sid, frames, where[0], where[1], where[2], who,
                            put(text, ROW_MAX), box)
    block = head + ents + texts
    block += bytes(-len(block) % 4)
    print("subtitles: %d lines, %d bytes" % (len(LINES), len(block)))
    return block


if __name__ == "__main__":
    build()
