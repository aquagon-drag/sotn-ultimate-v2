// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate: the core of mods/sotn-ultimate/tools/text_rt.py
// (and rt_names.py) for the builder. Script = Retrans text comes from the
// player's patched Japanese disc: the patch's encodings (ENC8 / ENC12 with
// its DTE pairs, read from its DRA.BIN), this project's names (RENAME), the
// US encodings the game draws (toS: the 8x8 _S codes; toBios: the BIOS
// renderer's), and Gerardo's wording decisions (rt_overrides.tsv rows, in the
// release manifest).

// rt_names.py RENAME
const RENAME: [string, string][] = [
    ["Val Manw\u00eb", "Valmanway"],
    ["Ralph C. Belmont", "Trevor Belmont"],
    ["Ralph", "Trevor"],
];
export function rename(text: string): string {
    for (const [a, b] of RENAME) {
        text = text.split(a).join(b);
    }
    return text;
}

export const DRA_BASE = 0x800A0000;
export const LIB_BASE = 0x80180000;
const JP_DTE = 0x40C50;
const ENC8_SUB: Record<number, string> = {
    0x07: ",", 0x1B: "'", 0x20: "\u00e8", 0x3B: "\u00e0", 0x3C: "\u00e8", 0x3D: "\u00e9", 0x3E: "\u00ec",
    0x3F: "\u00f2", 0x40: "\u00f9", 0x5B: "\u00e4", 0x5C: "\u014d", 0x5D: "\u016b", 0x5E: "\u00fc", 0x5F: " ",
    0x60: "ae", 0x61: "\u00eb", 0x62: "il", 0x63: "ll", 0x64: "li", 0x65: "a ", 0x66: "e ",
    0x68: "o ", 0x69: " d", 0x6A: "el", 0x6C: "di", 0x6D: " c", 0x6E: "ti", 0x6F: "ri",
};
const ENC12_SET = " !\"(),'\u00e0\u00e8\u00e9\u00ec\u00f2\u00f9\u00c8:?-.0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
const ENC12_EXTRA: Record<number, string> = { 0x70: "+", 0x72: "\u2193", 0x73: "\u2191", 0x74: "\u2192", 0x75: "\u2198", 0x77: "%" };

// the US encodings
const PLAIN: Record<string, string> = {
    "\u00e0": "a", "\u00e4": "a", "\u00e8": "e", "\u00e9": "e", "\u00eb": "e", "\u00ec": "i", "\u00f2": "o",
    "\u014d": "o", "\u00f9": "u", "\u016b": "u", "\u00fc": "u", "\u00c8": "E",
};
const ACCENT8: Record<string, number> = { "\u00e0": 0x3C, "\u00e4": 0x5B, "\u014d": 0x5C, "\u016b": 0x5D };
const ACCENT_BIOS: Record<string, number[]> = { "\u00e0": [0x81, 0xAD] };
const S_CHARS = " !\"#$%&'()+,-./0123456789:=?ABCDEFGHIJKLMNOPQRSTUVWXYZ[]_abcdefghijklmnopqrstuvwxyz~";
const S_CODE: Record<string, number> = { "\"": 0x02, "'": 0x07 };
const SJIS: Record<string, number[]> = {
    ",": [0x81, 0x43], ".": [0x81, 0x44], ":": [0x81, 0x46], "?": [0x81, 0x48], "!": [0x81, 0x49],
    "/": [0x81, 0x5E], "'": [0x81, 0x66], "\"": [0x81, 0x68, 0x81, 0x68], "(": [0x81, 0x69],
    ")": [0x81, 0x6A], "[": [0x81, 0x6D], "]": [0x81, 0x6E], "+": [0x81, 0x7B], "-": [0x81, 0x7C],
    "%": [0x81, 0x93], "\u2192": [0x81, 0xA8], "\u2190": [0x81, 0xA9], "\u2191": [0x81, 0xAA], "\u2193": [0x81, 0xAB],
    "\u2198": [0x81, 0x5F],
};
for (let d = 0; d < 10; d++) {
    SJIS[String(d)] = [0x82, 0x4F + d];
}

// the US 8x8 _S bytes (no terminator)
export function toS(text: string): number[] {
    const out: number[] = [];
    for (let c of text) {
        if (c in ACCENT8) {
            out.push(ACCENT8[c]);
            continue;
        }
        c = PLAIN[c] ?? c;
        if (!S_CHARS.includes(c)) {
            throw new Error("no 8x8 glyph for " + JSON.stringify(c) + " in " + JSON.stringify(text));
        }
        out.push(S_CODE[c] ?? c.charCodeAt(0) - 0x20);
    }
    return out;
}

// the BIOS renderer's bytes (no terminator)
export function toBios(text: string): number[] {
    const out: number[] = [];
    for (let c of text) {
        if (c in ACCENT_BIOS) {
            out.push(...ACCENT_BIOS[c]);
            continue;
        }
        c = PLAIN[c] ?? c;
        if (c === " " || (c >= "a" && c <= "z") || (c >= "A" && c <= "Z")) {
            out.push(c.charCodeAt(0));
        } else if (c in SJIS) {
            out.push(...SJIS[c]);
        } else {
            throw new Error("no BIOS mapping for " + JSON.stringify(c) + " in " + JSON.stringify(text));
        }
    }
    return out;
}

const u32 = (d: Uint8Array, o: number): number =>
    (d[o] | (d[o + 1] << 8) | (d[o + 2] << 16) | (d[o + 3] << 24)) >>> 0;

// the patch's text decoder (text_rt.py class Jp), from its DRA.BIN
export class Jp {
    readonly d: Uint8Array;
    readonly dte: [number, number][];
    constructor(dra: Uint8Array) {
        this.d = dra;
        this.dte = Array.from({ length: 128 }, (_, i): [number, number] => [dra[JP_DTE + 2 * i], dra[JP_DTE + 2 * i + 1]]);
    }
    u32(off: number): number {
        return u32(this.d, off);
    }
    enc8(ptr: number): string {
        let o = ptr - DRA_BASE;
        let out = "";
        while (this.d[o] !== 0 && this.d[o] !== 0xFF) {
            const c = this.d[o];
            if (c in ENC8_SUB) {
                out += ENC8_SUB[c];
            } else if (c < 0x5F) {
                out += String.fromCharCode(c + 0x20);
            } else {
                throw new Error("ENC8 0x" + c.toString(16) + " at 0x" + o.toString(16));
            }
            o++;
        }
        return rename(out);
    }
    g12(c: number): string {
        if (c in ENC12_EXTRA) {
            return ENC12_EXTRA[c];
        }
        if (c >= 0x20 && c < 0x20 + ENC12_SET.length) {
            return ENC12_SET[c - 0x20];
        }
        throw new Error("ENC12 glyph 0x" + c.toString(16));
    }
    enc12(ptr: number): string {
        return rename(this.enc12At(this.d, ptr - DRA_BASE, false));
    }
    // ENC12 at byte o of data (lib: text_rt.lib_enc12, which skips codes 2-0x1F)
    enc12At(data: Uint8Array, o: number, lib: boolean): string {
        let out = "";
        while (data[o]) {
            const c = data[o];
            if (c === 1) {
                out += "\n";
            } else if (c >= 0x80) {
                const [a, b] = this.dte[c - 0x80];
                out += this.g12(a) + this.g12(b);
            } else if (!lib || c >= 0x20) {
                out += this.g12(c);
            }
            o++;
        }
        return out;
    }
}

// text_rt.lib_enc12: an overlay's ENC12 string (no renaming)
export function libEnc12(jp: Jp, data: Uint8Array, ptr: number): string {
    return jp.enc12At(data, ptr - LIB_BASE, true);
}

// Gerardo's wording decisions (disks/jpre/rt_overrides.tsv, carried by the
// manifest): "table\tindex\tfield" -> [action rt | us | text, text]
export type Overrides = Map<string, [string, string | null]>;
export function overridesOf(rows: [string, string, string | null][] | undefined): Overrides {
    return new Map((rows ?? []).map(([k, a, t]) => [k, [a, t]]));
}

// --- the file select's places (text_rt.sel_places / sel_places_blob) ------
const SEL_PLACE_TAB = 0x22B8;
const SEL_PLACE_CHARS = 12;
export const SEL_PLACES_LEN = 0x300;
// include/game_mod.h MOD_SEL_RT_PLACES: the last 0x300 bytes of SEL's dead config copy
export const SEL_PLACES_OFF = 0x25FC + 0x7F10 - SEL_PLACES_LEN;
const PLACE_LOWER = new Set(["a", "an", "and", "at", "by", "for", "in", "of", "on", "or", "the", "to"]);

// {stage: [line 1, line 2]} from the patched disc's ST/SEL/SEL.BIN
export function selPlaces(jp: Jp, sel: Uint8Array, ov: Overrides): Map<number, [string, string]> {
    const out = new Map<number, [string, string]>();
    for (let st = 0; st < 80; st++) {
        let name = libEnc12(jp, sel, u32(sel, SEL_PLACE_TAB + 4 * st)).trim();
        const [act, text] = ov.get("place\t" + st + "\tname") ?? ["rt", null];
        if (act === "us") {
            continue;
        }
        if (act === "text") {
            name = text!;
        }
        if (!name) {
            continue;
        }
        name = name.split(" ").map((w, k) => (k && PLACE_LOWER.has(w) ? w : w.slice(0, 1).toUpperCase() + w.slice(1))).join(" ");
        if (name.includes("/")) {
            const i = name.indexOf("/");
            const two: [string, string] = [name.slice(0, i).trim(), name.slice(i + 1).trim()];
            if (two.some((s) => s.length > SEL_PLACE_CHARS + 1)) {
                throw new Error("file select name: " + name);
            }
            out.set(st, two);
            continue;
        }
        if (name.length <= SEL_PLACE_CHARS) {
            out.set(st, [name, ""]);
            continue;
        }
        const words = name.split(" ");
        const cuts: [string, string][] = [];
        for (let k = words.length - 1; k > 0; k--) {
            const c: [string, string] = [words.slice(0, k).join(" "), words.slice(k).join(" ")];
            if (c[0].length <= SEL_PLACE_CHARS && c[1].length <= SEL_PLACE_CHARS) {
                cuts.push(c);
            }
        }
        if (!cuts.length) {
            throw new Error("file select name does not fit two lines: " + name);
        }
        out.set(st, cuts[0]);
    }
    return out;
}

// MOD_SEL_RT_PLACES's bytes ("PLRT", 80 u16 offsets, the lines)
export function selPlacesBlob(places: Map<number, [string, string]>): Uint8Array {
    const head = new Uint8Array(4 + 160);
    head.set([0x50, 0x4C, 0x52, 0x54]); // "PLRT"
    const body: number[] = [];
    for (const st of [...places.keys()].sort((a, b) => a - b)) {
        const [a, b] = places.get(st)!;
        const at = head.length + body.length;
        head[4 + 2 * st] = at & 0xFF;
        head[5 + 2 * st] = at >> 8;
        body.push(...toS(a), 0xFF, 0x00, ...toS(b), 0xFF, 0x00);
    }
    // (the room's bytes after it stay: the dead copy's retail data)
    const out = new Uint8Array(head.length + body.length);
    if (out.length > SEL_PLACES_LEN) {
        throw new Error("file select names: " + out.length + " bytes");
    }
    out.set(head);
    out.set(body, head.length);
    return out;
}



// node/txt_rt_recipe.py's sources: n patch bytes at data[o] decoded ("8":
// ENC8; "12": ENC12, 0x01 a new line; "12l": lib_enc12, codes 2-0x1F left
// out), renamed
export function decodeRun(jp: Jp, data: Uint8Array, o: number, n: number, enc: string): string {
    let out = "";
    for (let k = o; k < o + n; k++) {
        const c = data[k];
        if (enc === "8") {
            if (c in ENC8_SUB) {
                out += ENC8_SUB[c];
            } else if (c < 0x5F) {
                out += String.fromCharCode(c + 0x20);
            } else {
                throw new Error("ENC8 0x" + c.toString(16) + " at 0x" + k.toString(16));
            }
        } else if (c === 1) {
            out += "\n";
        } else if (enc === "12l" && c < 0x20) {
            // (lib_enc12)
        } else if (c >= 0x80) {
            const [a, b] = jp.dte[c - 0x80];
            out += jp.g12(a) + jp.g12(b);
        } else {
            out += jp.g12(c);
        }
    }
    return rename(out);
}

// the text in a US encoding ("s": toS, "b": toBios, "a": ASCII with PLAIN's
// letters), the characters it lacks left out
export function encodeLenient(text: string, to: string): number[] {
    const out: number[] = [];
    for (const c of text) {
        if (to === "a") {
            const p = PLAIN[c] ?? c;
            if (p >= " " && p <= "~") {
                out.push(p.charCodeAt(0));
            }
            continue;
        }
        try {
            out.push(...(to === "s" ? toS(c) : toBios(c)));
        } catch {
            // (no code for it)
        }
    }
    return out;
}
