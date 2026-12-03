# SPDX-License-Identifier: AGPL-3.0-or-later
"""Script = Retrans: the names this project spells differently from the fan
retranslation (romhacking.net #1427), decided 2026-11-25. Applied to every
retranslation text the build takes: the patched disc's DRA tables and
cutscene lines (text_rt.py Jp, rt_script.py) and tools/retrans/*.json
(psp_script.py, prologue_scroll.py)."""

RENAME = (
    ("Val Manwë", "Valmanway"),  # the sword (US / PSP spelling)
    ("Ralph C. Belmont", "Trevor Belmont"),  # the prologue scroll (Gerardo, 2026-12-03)
    ("Ralph", "Trevor"),         # Trevor C. Belmont, as in the US and PSP releases
)


def rename(text):
    for a, b in RENAME:
        text = text.replace(a, b)
    return text


def rename_json(v):
    if isinstance(v, str):
        return rename(v)
    if isinstance(v, list):
        return [rename_json(x) for x in v]
    if isinstance(v, dict):
        return {k: rename_json(x) for k, x in v.items()}
    return v
