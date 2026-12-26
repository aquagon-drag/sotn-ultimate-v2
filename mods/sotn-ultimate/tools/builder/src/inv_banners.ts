// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate: mods/sotn-ultimate/tools/inv_banners.py. The area
// name banners the other discs have none of (the inverted castle's, the
// Garden's and the Prison's), and the normal castle's Retrans ones in Title
// Case, set in the lettering of the player's own discs (the patched Japanese
// disc's blackletter, the PSP's swash italic). Its tables: src/inv_tables.ts.
import { PSP_DRAWN, PSP_TEXT, RT_CUT, RT_DRAWN, RT_SMALL } from "./inv_tables.ts";

// a letter: (x, y) -> 1-15, y 0 on the baseline's row
type Letter = Map<number, number>;
export type Font = Map<string, Letter>;
type Img = number[][];

const key = (x: number, y: number): number => (y + 128) * 2048 + x + 1024;
const X = (k: number): number => (k & 2047) - 1024;
const Y = (k: number): number => (k >> 11) - 128;
const minOf = (a: Iterable<number>): number => {
    let m = Infinity;
    for (const v of a) {
        m = Math.min(m, v);
    }
    return m;
};
const maxOf = (a: Iterable<number>): number => {
    let m = -Infinity;
    for (const v of a) {
        m = Math.max(m, v);
    }
    return m;
};
const xsOf = (g: Letter): number[] => [...g.keys()].map(X);
const ysOf = (g: Letter): number[] => [...g.keys()].map(Y);
function letter(F: Font, c: string): Letter {
    const g = F.get(c);
    if (!g) {
        throw new Error("banner: no letter " + c);
    }
    return g;
}
// Python's round(): halves to the even number
function pyRound(v: number): number {
    const f = Math.floor(v);
    const d = v - f;
    return d > 0.5 || (d === 0.5 && f & 1) ? f + 1 : f;
}

const rowsOf = (blk: number[]): Img => Array.from({ length: 128 }, (_, y) => blk.slice(y * 128, y * 128 + 128));

// the ink of columns x0-x1 (and their faint edges), rows y0-y1
function cut(img: Img, x0: number, x1: number, y0: number, y1: number, base: number): Letter {
    const out: Letter = new Map();
    for (let y = y0; y <= y1; y++) {
        for (let x = Math.max(x0 - 1, 0); x < Math.min(x1 + 2, img[0].length); x++) {
            if (img[y][x]) {
                out.set(key(x - x0, y - base), img[y][x]);
            }
        }
    }
    return out;
}

// a drawn letter: hex digits, "." empty, "=" base's pixel
function over(text: string[], top: number, base: Letter | null, dx = 0): Letter {
    const out: Letter = new Map();
    text.forEach((line, y) => [...line].forEach((c, x) => {
        if (c === ".") {
            return;
        }
        const v = c === "=" ? base?.get(key(x + dx, y + top)) : parseInt(c, 16);
        if (v === undefined) {
            throw new Error("banner: a drawn letter's base");
        }
        out.set(key(x, y + top), v);
    }));
    return out;
}

// --- the retranslation's --------------------------------------------------
// grown by s about the baseline (8x8 samples a pixel), then crisper
function scaled(g: Letter, s: number): Letter {
    const out: Letter = new Map();
    const xs = xsOf(g);
    const ys = ysOf(g);
    for (let y = Math.trunc(minOf(ys) * s) - 2; y < Math.trunc((maxOf(ys) + 1) * s) + 3; y++) {
        for (let x = Math.trunc(minOf(xs) * s) - 2; x < Math.trunc((maxOf(xs) + 1) * s) + 3; x++) {
            let a = 0;
            for (let j = 0; j < 8; j++) {
                for (let i = 0; i < 8; i++) {
                    a += g.get(key(Math.floor((x + (i + 0.5) / 8) / s),
                                   Math.floor((y - 1 + (j + 0.5) / 8) / s + 1))) ?? 0;
                }
            }
            if (a / 64 >= 0.8) {
                const v = (Math.min(15, pyRound(a / 64 * 1.08)) - 2.2) * 1.4;
                if (v >= 0.6) {
                    out.set(key(x, y), Math.min(15, pyRound(v)));
                }
            }
        }
    }
    return out;
}

// art: stage -> the decompressed banner; card: the title card
export function rtFont(art: Map<string, number[]>, card: number[]): Font {
    const img = new Map<string, Img>();
    for (const [s, b] of art) {
        img.set(s, rowsOf(b).slice(0, 39).map((r) => (s === "chi" ? r.slice(0, 120) : r)));
    }
    img.set("st0", rowsOf(card));
    const F: Font = new Map();
    for (const [c, [s, ...at]] of Object.entries(RT_CUT)) {
        F.set(c, cut(img.get(s)!, ...at));
    }
    for (const [c, [s, ...at]] of Object.entries(RT_SMALL)) {
        F.set(c, scaled(cut(img.get(s)!, ...at), 14 / 12.4));
    }
    for (const [c, [b, dx, text]] of Object.entries(RT_DRAWN)) {
        F.set(c, over(text, -12, letter(F, b), dx));
    }
    return F;
}

const put = (out: Letter, k: number, v: number): void => {
    out.set(k, Math.max(out.get(k) ?? 0, v));
};

// one free column between letters, eight between words
function rtLine(F: Font, text: string): Letter {
    const out: Letter = new Map();
    const overhang: Record<string, number> = { I: 3, T: 2 };
    let x = 0;
    for (const ch of text) {
        if (ch === " ") {
            x += 7;
            continue;
        }
        const g = letter(F, ch);
        const ink = [...g].filter(([, v]) => v > 3).map(([k]) => X(k));
        const a = minOf(ink);
        for (const [k, v] of g) {
            put(out, key(x + X(k) - a, Y(k)), v);
        }
        x += maxOf(ink) - a + 2 - (overhang[ch] ?? 0);
    }
    return out;
}

// a w x h picture of the name, centred (the US banner's window)
export function rtStrip(F: Font, text: string, w: number, h: number): Img {
    const o = rtLine(F, text);
    const a = minOf(xsOf(o));
    const b = maxOf(xsOf(o));
    const out = Array.from({ length: h }, () => new Array<number>(w).fill(0));
    for (const [k, v] of o) {
        out[Y(k) + 25][X(k) + Math.floor((w - (b - a + 1)) / 2) - a] = v;
    }
    return out;
}

// two halves of 39 rows, at rows 0 and 40: 128 columns each, or the drum's 120
export function rtBanner(F: Font, text: string, drum: boolean): number[] {
    const w = drum ? 120 : 128;
    const o = rtLine(F, text);
    const a = minOf(xsOf(o));
    const b = maxOf(xsOf(o));
    const off = w - Math.floor((b - a + 1) / 2) - a;
    const out = new Array<number>(0x4000).fill(0);
    for (const [k, v] of o) {
        const x = X(k) + off;
        const y = Y(k) + 25;
        if (y < 0 || y >= 39 || b - a + 1 > 2 * w) {
            throw new Error("banner: " + text);
        }
        out[x < w ? y * 128 + x : (40 + y) * 128 + x - w + 128 - w] = v;
    }
    return out;
}

// --- the PSP's ------------------------------------------------------------
const PSP_BASE = 19;

function shapes(img: Img, level: number): Set<number>[] {
    const seen = new Set<number>();
    const out: Set<number>[] = [];
    const W = img[0].length;
    const H = img.length;
    for (let x = 0; x < W; x++) {
        for (let y = 0; y < H; y++) {
            if (img[y][x] <= level || seen.has(key(x, y))) {
                continue;
            }
            const todo = [key(x, y)];
            const pts = new Set<number>();
            seen.add(key(x, y));
            while (todo.length) {
                const p = todo.pop()!;
                pts.add(p);
                for (let c = X(p) - 1; c <= X(p) + 1; c++) {
                    for (let e = Y(p) - 1; e <= Y(p) + 1; e++) {
                        if (c >= 0 && c < W && e >= 0 && e < H && !seen.has(key(c, e)) && img[e][c] > level) {
                            seen.add(key(c, e));
                            todo.push(key(c, e));
                        }
                    }
                }
            }
            out.push(pts);
        }
    }
    return out;
}

// dots and specks joined to the nearest letter, left to right by body
function letters(all: Set<number>[]): Set<number>[] {
    const big = all.filter((p) => p.size > 14);
    for (const p of all.filter((q) => q.size <= 14)) {
        const cx = [...p].reduce((s, k) => s + X(k), 0) / p.size;
        let best = big[0];
        let d = Infinity;
        for (const q of big) {
            const n = minOf([...q].map((k) => Math.abs(X(k) - cx)));
            if (n < d) {
                d = n;
                best = q;
            }
        }
        p.forEach((k) => best.add(k));
    }
    const left = (p: Set<number>): number => minOf([...p].filter((k) => Y(k) >= 11 && Y(k) <= 20).map(X));
    return big.sort((a, b) => left(a) - left(b));
}

// the shape with its faint edge, from column 0
function pspLetter(img: Img, pts: Set<number>, others: Set<number>[]): Letter {
    const g: Letter = new Map();
    for (const p of pts) {
        g.set(p, img[Y(p)][X(p)]);
    }
    for (const p of pts) {
        for (let c = X(p) - 1; c <= X(p) + 1; c++) {
            for (let e = Y(p) - 1; e <= Y(p) + 1; e++) {
                const k = key(c, e);
                if (c >= 0 && c < img[0].length && e >= 0 && e < img.length && img[e][c] && !g.has(k) &&
                    !others.some((q) => q.has(k))) {
                    g.set(k, img[e][c]);
                }
            }
        }
    }
    const a = minOf(xsOf(g));
    return new Map([...g].map(([k, v]) => [key(X(k) - a, Y(k) - PSP_BASE), v]));
}

export function pspFont(art: Map<string, number[]>): Font {
    const F: Font = new Map();
    const strip = (s: string): Img => {
        const r = rowsOf(art.get(s)!);
        return Array.from({ length: 32 }, (_, y) => [...r[y], ...r[32 + y]]);
    };
    for (const [s, [level, text]] of Object.entries(PSP_TEXT)) {
        const img = strip(s);
        const ps = letters(shapes(img, level));
        if (ps.length !== text.length) {
            throw new Error("banner: the PSP's " + s);
        }
        [...text].forEach((ch, i) => {
            if (!F.has(ch)) {
                F.set(ch, pspLetter(img, ps[i], ps.filter((q) => q !== ps[i])));
            }
        });
    }
    const img = strip("no2");
    F.set("'", pspLetter(img, shapes(img, 1).filter((p) => minOf([...p].map(Y)) === 4)[0], []));
    // (the P: the R without its leg)
    F.set("P", new Map([...letter(F, "R")].filter(([k]) =>
        Y(k) <= -4 || X(k) <= (Y(k) <= -1 ? 8 : Y(k) === 0 ? 7 : 6))));
    F.set("-", over([".7FFFFFFC", ".CFFFFFF7"], -5, null));
    for (const [c, [b, text]] of Object.entries(PSP_DRAWN)) {
        F.set(c, over(text, -11, b === null ? null : letter(F, b)));
    }
    return F;
}

// the fewest free columns between two placed letters, rows within 1
function gap(g: Letter, h: Letter): number {
    const R = new Map<number, number>();
    const L = new Map<number, number>();
    for (const k of g.keys()) {
        R.set(Y(k), Math.max(R.get(Y(k)) ?? -Infinity, X(k)));
    }
    for (const k of h.keys()) {
        L.set(Y(k), Math.min(L.get(Y(k)) ?? Infinity, X(k)));
    }
    let out = Infinity;
    for (const [y, r] of R) {
        for (const d of [-1, 0, 1]) {
            out = Math.min(out, (L.get(y + d) ?? Infinity) - r - 1);
        }
    }
    return out;
}

// spaced as the PSP's own: two free columns, nine between words
function pspLine(F: Font, text: string): Letter {
    const out: Letter = new Map();
    let prev: Letter | null = null;
    let last = "";
    let word = false;
    for (const ch of text) {
        if (ch === " ") {
            word = true;
            continue;
        }
        let g = letter(F, ch);
        if (prev) {
            const k = ch === "'" ? maxOf(xsOf(prev)) + 3 - minOf(xsOf(g)) // (above the x-height: by its column)
                : last === "'" ? minOf(xsOf(prev)) + 2 - minOf(xsOf(g))
                : (word ? 9 : 2) - gap(prev, g);
            g = new Map([...g].map(([p, v]) => [key(X(p) + k, Y(p)), v]));
        }
        g.forEach((v, p) => put(out, p, v));
        prev = g;
        last = ch;
        word = false;
    }
    return out;
}

// two 128x32 halves, resampled as gen_banner_rt.py psp_art (75% / 125%; the
// drum draws at 87.5% / 125% itself)
export function pspBanner(F: Font, text: string, drum: boolean): number[] {
    const o = pspLine(F, text);
    const sx = drum ? 0.75 / 0.875 : 0.75;
    const sy = drum ? 1.0 : 1.25;
    const x0 = minOf(xsOf(o));
    const x1 = maxOf(xsOf(o));
    const cx = (x0 + x1 + 1) / 2;
    const cy = (-11 + 3 + 1) / 2;
    if ((x1 - x0 + 1) * sx > 250) {
        throw new Error("banner: " + text);
    }
    const out = new Array<number>(0x4000).fill(0);
    for (let y = 0; y < 32; y++) {
        for (let x = 0; x < 256; x++) {
            let a = 0;
            for (let j = 0; j < 4; j++) {
                for (let i = 0; i < 4; i++) {
                    a += o.get(key(Math.floor(cx + (x + (i + 0.5) / 4 - 128) / sx),
                                   Math.floor(cy + (y + (j + 0.5) / 4 - 16) / sy))) ?? 0;
                }
            }
            const v = (a + 8) >> 4;
            if (v) {
                out[(y + (x >= 128 ? 32 : 0)) * 128 + (x & 127)] = v;
            }
        }
    }
    return out;
}
