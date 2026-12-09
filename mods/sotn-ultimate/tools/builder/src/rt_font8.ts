// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate: mods/sotn-ultimate/tools/gen_rt_font8.py (with its
// text_rt.py helpers rt8_table / rt_font). Script = Retrans: the
// retranslation's 8 px glyphs for DRA's menu font, from the player's patched
// Japanese disc (its DRA.BIN and BIN/F_GAME.BIN), in the font page of
// BIN/F_GAME.BIN and BIN/F_GAME2.BIN (file 0x30000: 128x128 pixels, 4 bits
// each, 16x16 tiles of 8x8): tile 0x60 + each US code (rt8Table), the element
// icons from tile 0xC0, the US "・" also on tile 0xCC, and the menu's two
// one-colour CLUTs' colour 1 made transparent.
const PAGE = 0x30000;
const CLUTS = 0x40000; // 256 CLUTs of 16 colours
const FLAT_CLUTS = [0x5D, 0x5E];
const RT8_CHARS = 0x60;
const RT8_TILE0 = 0x60;
const RT_ICON_TILE0 = 0xC0;
const US_DOT_TILE = 0xCC;
const JP_FONT8_W = 0x40D50; // the patch's advance of each 8 px code (DRA.BIN)
const JP_FONT = 0x40710; // its 12 px glyphs: 8x12, 1 bit per pixel, 12 bytes each
const RT_GLYPHS = 112;
const RT8_SPACE = 0x5F;
const RT8_ACCENT: Record<number, number> = { 0x3C: 0x3B, 0x5B: 0x5B, 0x5C: 0x5C, 0x5D: 0x5D };
const S_CHARS = " !\"#$%&'()+,-./0123456789:=?ABCDEFGHIJKLMNOPQRSTUVWXYZ[]_abcdefghijklmnopqrstuvwxyz~";
const RT8_NONE = "[]_";
const RT8_CODE: Record<string, number> = { ",": 0x07, "'": 0x1B, "~": 0x0C };
const RT_ICON_CODES = [0x7C, 0x85, 0x7D, 0x84, 0x7F, 0x7E, 0x83, 0x81, 0x82, 0x7B, 0x80];

// text_rt.rt8_table: per US 8x8 code below RT8_CHARS, [the patch's tile or
// null (the US glyph), the pen's advance]
export function rt8Table(jpDra: Uint8Array): [number | null, number][] {
    const w = jpDra.subarray(JP_FONT8_W, JP_FONT8_W + 0x70);
    const out: [number | null, number][] = [];
    for (let c = 0; c < RT8_CHARS; c++) {
        const ch = String.fromCharCode(c + 0x20);
        if (ch === " ") {
            out.push([0, w[RT8_SPACE]]);
        } else if (c in RT8_ACCENT) {
            const t = RT8_ACCENT[c];
            out.push([t, w[t]]);
        } else if (S_CHARS.includes(ch) && !RT8_NONE.includes(ch)) {
            const t = RT8_CODE[ch] ?? c;
            out.push([t, w[t]]);
        } else {
            out.push([null, 8]);
        }
    }
    return out;
}

const at = (t: number, y: number): number => ((t >> 4) * 8 + y) * 64 + (t & 15) * 4;
// the 8 rows (4 bytes each) of tile t of a 0x2000-byte font page
const tile = (page: Uint8Array, t: number): Uint8Array[] =>
    Array.from({ length: 8 }, (_, y) => page.slice(at(t, y), at(t, y) + 4));
function put(buf: Uint8Array, t: number, rows: Uint8Array[]): void {
    rows.forEach((r, y) => buf.set(r, PAGE + at(t, y)));
}

// the element symbols: the patch's 12 px glyphs with ModRtText's shadow
// (right and below), the 8 rows with the most body pixels
function iconRows(glyphs: Uint8Array, code: number): Uint8Array[] {
    const g = glyphs.subarray(12 * (code - 0x20), 12 * (code - 0x20) + 12);
    const img: number[][] = [];
    let prev = 0;
    for (let r = 0; r < 13; r++) {
        const m = r < 12 ? g[r] << 8 : 0;
        const sh = ((m | prev) >> 1) | prev;
        prev = m;
        img.push(Array.from({ length: 8 }, (_, x) =>
            m & (0x8000 >> x) ? 6 : sh & (0x8000 >> x) ? 1 : 0));
    }
    let best = 0;
    let key = [-1, -1];
    for (let s = 0; s < 6; s++) {
        const rows = img.slice(s, s + 8).flat();
        const k = [rows.filter((v) => v === 6).length, rows.filter((v) => v === 1).length];
        if (k[0] > key[0] || (k[0] === key[0] && k[1] > key[1])) { // (Python max: the first best)
            best = s;
            key = k;
        }
    }
    return img.slice(best, best + 8).map((row) =>
        Uint8Array.from({ length: 4 }, (_, i) => row[2 * i] | (row[2 * i + 1] << 4)));
}

// gen_rt_font8.py's edits on one file (F_GAME or F_GAME2), in place.
// usPage: the US F_GAME.BIN's font page as on the PS1 disc
export function rtFont8(buf: Uint8Array, usPage: Uint8Array, jpDra: Uint8Array, jpFgame: Uint8Array): Uint8Array {
    put(buf, US_DOT_TILE, tile(usPage, 0x65));
    const jpPage = jpFgame.subarray(PAGE, PAGE + 0x2000);
    rt8Table(jpDra).forEach(([t], c) => {
        put(buf, RT8_TILE0 + c, t === null ? tile(usPage, c) : tile(jpPage, t));
    });
    const glyphs = jpDra.subarray(JP_FONT, JP_FONT + 12 * RT_GLYPHS);
    RT_ICON_CODES.forEach((code, k) => put(buf, RT_ICON_TILE0 + k, iconRows(glyphs, code)));
    for (const clut of FLAT_CLUTS) {
        const o = CLUTS + clut * 32 + 2;
        if (buf[o] !== buf[o + 2] || buf[o + 1] !== buf[o + 3]) {
            throw new Error("rt font8: CLUT 0x" + clut.toString(16) + " is not one colour");
        }
        buf[o] = buf[o + 1] = 0;
    }
    return buf;
}
