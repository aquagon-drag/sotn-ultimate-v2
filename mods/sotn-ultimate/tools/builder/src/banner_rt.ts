// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate: mods/sotn-ultimate/tools/gen_banner_rt.py. The
// area-name banners under Script = Retrans (the fan retranslation's English
// blackletter art, from the player's patched Japanese disc's stage overlays)
// and Script = PSP (the PSP's own art, from PSPBIN/<s>.bin on the UMD,
// resampled to 75% width / 125% height for a 4:3 screen), and ST0's
// prologue title card ("Final Stage") from both. Each picture is the
// compressed 128x128 4bpp block for VRAM 256,64, found through the overlay's
// graphics banks (or the PSP's one-entry banner table) and checked by the
// hash of its decompressed picture. Several-word Retrans names in Title Case,
// and the areas without a banner on those discs: src/inv_banners.ts.
import { md5 } from "./md5.ts";
import { pspBanner, pspFont, rtBanner, rtFont, rtStrip } from "./inv_banners.ts";
import { LANG, NAMES, RT_TITLE } from "./inv_tables.ts";

type Read = (path: string) => Promise<Uint8Array>;

const BASE = 0x80180000;
const XY = 0x00400100;
const WH = 0x00800080; // GFX_ENTRY(256, 64, 128, 128, ...)
const PSP_BASE = 0x091CBF80;
const US_FX = 2;
const US_W = 232;
const US_H = 40;
// stage: [effect (0 shutter, 1 drum, 2 the US banner's own), md5[:8] of the
// decompressed RT and PSP pictures] (gen_banner_rt.py STAGES)
const STAGES: Record<string, [number, string, string]> = {
    are: [0, "7dafee53", "5e1239ce"], cat: [0, "ca0e610a", "b029a808"],
    chi: [1, "d89e1610", "3f26d692"], dai: [0, "8fa2d97a", "36bb995e"],
    dre: [0, "1f47139c", "8ca4edf6"], lib: [0, "42074c01", "51c26493"],
    no1: [0, "e4c7c75b", "b006dc70"], no2: [0, "72d22158", "d4915c93"],
    nz0: [1, "ed164dac", "ae25b9d5"], nz1: [0, "2e4a2896", "b4b931b5"],
    no0: [2, "6be08b1b", "e7e06128"], no4: [2, "ba6eb912", "8bcd8e62"],
    top: [0, "2f7550c1", "8895ffb6"],
};
// the file each stage's banners are in, its generated header, its link map:
// the ones without room for them in their overlay (US_FX, inv_banners.py LANG)
// are in the resident module's language area (gen_banner_rt.py LANG_H)
export const LANG_FILE = "BIN/ULTIMATE.BIN";
const OWN: Record<string, string> = { gdn: "TE1", prs: "TE2", rgdn: "TE3", rprs: "TE4" };
const inLang = (s: string): boolean => STAGES[s]?.[0] === US_FX || LANG.includes(s);
const discOf = (s: string): string => {
    const S = OWN[s] ?? s.toUpperCase();
    return "ST/" + S + "/" + S + ".BIN";
};
export const BANNER_SOURCES = [...Object.keys(STAGES), ...Object.keys(NAMES)].filter((s) => !inLang(s)).map((s) => ({
    disc: discOf(s), header: (NAMES[s]?.[0] ?? "src/st/" + s) + "/mod_banner_rt.h",
    map: s in OWN ? "build/us/mod/" + s + "/st" + s + ".map" : "build/us/st" + s + ".map",
}));
const PSP_AS_IS = ["chi"];
const TCARD = ["d5ef53d5", "00e85610", "f54cafe8"];

const u32 = (d: Uint8Array, o: number): number =>
    (d[o] | (d[o + 1] << 8) | (d[o + 2] << 16) | (d[o + 3] << 24)) >>> 0;
const md8 = (b: Uint8Array | number[]): string => md5(Uint8Array.from(b)).slice(0, 8);

function indexOf(d: Uint8Array, pat: Uint8Array, from = 0): number {
    outer: for (let i = from; i + pat.length <= d.length; i++) {
        for (let j = 0; j < pat.length; j++) {
            if (d[i + j] !== pat[j]) {
                continue outer;
            }
        }
        return i;
    }
    return -1;
}

// DRA DecompressData (src/dra/4AEA4.c): 8 dictionary bytes, nibble ops;
// [the 0x4000 nibbles, the bytes read] or [null, 0]
export function decompress(d: Uint8Array, off: number): [number[] | null, number] {
    const dic = d.subarray(off, off + 8);
    let rp = (off + 8) * 2;
    const out: number[] = [];
    const rn = (): number => {
        const b = d[rp >> 1] ?? 0;
        const v = rp & 1 ? b & 15 : b >> 4;
        rp++;
        return v;
    };
    const fill = (v: number, k: number): void => {
        for (let i = 0; i < k; i++) {
            out.push(v);
        }
    };
    for (;;) {
        const op = rn();
        if (op === 0) {
            const a = rn();
            const b = rn();
            fill(0, a * 16 + b + 0x13);
        } else if (op === 1) {
            out.push(rn());
        } else if (op === 2) {
            fill(rn(), 2);
        } else if (op === 3) {
            out.push(rn());
            out.push(rn());
        } else if (op === 4) {
            out.push(rn());
            out.push(rn());
            out.push(rn());
        } else if (op === 5) {
            const c = rn();
            const n = rn();
            fill(c, n + 3);
        } else if (op === 6) {
            fill(0, rn() + 3);
        } else if (op <= 14) {
            const ch = dic[op - 7];
            if ((ch & 0xF0) === 0x20) {
                fill(ch & 15, 2);
            } else if ((ch & 0xF0) === 0x10) {
                out.push(ch & 15);
            } else if ((ch & 0xF0) === 0x60) {
                fill(0, (ch & 15) + 3);
            }
        } else {
            const r = out.slice(0, 0x4000);
            while (r.length < 0x4000) {
                r.push(0);
            }
            return [r, ((rp + 1) >> 1) - off];
        }
        if (out.length > 0x8000) {
            return [null, 0];
        }
    }
}

function find(d: Uint8Array, want: string): Uint8Array | null {
    const rd = (a: number): number => u32(d, a - BASE);
    const tbl = rd(BASE + 0x24);
    for (let bi = 0; bi < 64; bi++) {
        const bank = rd(tbl + 4 * bi);
        if (!(BASE <= bank && bank < BASE + d.length - 4) || rd(bank) !== 4) { // GFX_BANK_COMPRESSED
            continue;
        }
        let e = bank + 4;
        for (let k = 0; k < 64; k++) {
            if (rd(e) === 0xFFFFFFFF) {
                break;
            }
            if (rd(e) === XY && rd(e + 4) === WH) {
                const off = rd(e + 8) - BASE;
                const [blk, n] = decompress(d, off);
                if (blk && md8(blk) === want) {
                    return d.slice(off, off + n);
                }
            }
            e += 12;
        }
    }
    return null;
}

function findPsp(d: Uint8Array, want: string): Uint8Array | null {
    const pat = new Uint8Array(12);
    const dv = new DataView(pat.buffer);
    dv.setUint32(0, 4, true);
    dv.setUint32(4, XY, true);
    dv.setUint32(8, WH, true);
    for (let i = indexOf(d, pat); i >= 0; i = indexOf(d, pat, i + 1)) {
        const off = u32(d, i + 12) - PSP_BASE;
        if (u32(d, i + 16) === 0xFFFFFFFF && 0 < off && off < d.length) {
            const [blk, n] = decompress(d, off);
            if (blk && md8(blk) === want) {
                return d.slice(off, off + n);
            }
        }
    }
    return null;
}

// DecompressData's format from nibbles; no dictionary
export function encode(nib: number[]): Uint8Array {
    const ops: number[] = [];
    const n = nib.length;
    let i = 0;
    while (i < n) {
        const v = nib[i];
        let r = 1;
        while (i + r < n && nib[i + r] === v) {
            r++;
        }
        let k: number;
        if (v === 0 && r >= 19) {
            k = Math.min(r, 274);
            ops.push(0, (k - 0x13) >> 4, (k - 0x13) & 15);
        } else if (v === 0 && r >= 3) {
            k = Math.min(r, 18);
            ops.push(6, k - 3);
        } else if (r >= 3) {
            k = Math.min(r, 18);
            ops.push(5, v, k - 3);
        } else if (r === 2) {
            k = 2;
            ops.push(2, v);
        } else {
            k = 1;
            while (k < 3 && i + k < n && !(i + k + 1 < n && nib[i + k] === nib[i + k + 1])) {
                k++;
            }
            ops.push(k + (k > 1 ? 1 : 0), ...nib.slice(i, i + k));
        }
        i += k;
    }
    ops.push(15);
    if (ops.length & 1) {
        ops.push(0);
    }
    const out = new Uint8Array(8 + ops.length / 2);
    for (let j = 0; j < ops.length; j += 2) {
        out[8 + j / 2] = (ops[j] << 4) | ops[j + 1];
    }
    return out;
}

function checked(nib: number[]): Uint8Array {
    const enc = encode(nib);
    const back = decompress(enc, 0)[0]!;
    if (back.some((v, i) => v !== nib[i])) {
        throw new Error("banner: encode");
    }
    return enc;
}

// the PSP's 256x32 name (VRAM rows 0-31 | rows 32-63) as a lookup
function nameOf(blk: number[]): { L: (x: number, y: number) => number; cx: number; cy: number } {
    const L = (x: number, y: number): number =>
        0 <= x && x < 256 && 0 <= y && y < 32 ? blk[(y + (x >= 128 ? 32 : 0)) * 128 + (x & 127)] : 0;
    let x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
    for (let y = 0; y < 32; y++) {
        for (let x = 0; x < 256; x++) {
            if (L(x, y)) {
                x0 = Math.min(x0, x); x1 = Math.max(x1, x);
                y0 = Math.min(y0, y); y1 = Math.max(y1, y);
            }
        }
    }
    return { L, cx: (x0 + x1 + 1) / 2, cy: (y0 + y1 + 1) / 2 };
}

// the name scaled by sx, sy about its centre, 4x4 supersampled
function pspRescale(blk: number[], sx: number, sy: number): number[] {
    const { L, cx, cy } = nameOf(blk);
    const out = new Array<number>(0x4000).fill(0);
    for (let y = 0; y < 32; y++) {
        for (let x = 0; x < 256; x++) {
            let acc = 0;
            for (let j = 0; j < 4; j++) {
                for (let i = 0; i < 4; i++) {
                    const px = cx + (x + (i + 0.5) / 4 - 128) / sx;
                    const py = cy + (y + (j + 0.5) / 4 - 16) / sy;
                    acc += L(Math.floor(px), Math.floor(py));
                }
            }
            const v = Math.floor((acc + 8) / 16);
            if (v) {
                out[(y + (x >= 128 ? 32 : 0)) * 128 + (x & 127)] = v;
            }
        }
    }
    return out;
}

function pspArt(data: Uint8Array, drum: boolean, stage: string): Uint8Array {
    if (PSP_AS_IS.includes(stage)) {
        return data;
    }
    const blk = decompress(data, 0)[0]!;
    return checked(pspRescale(blk, 0.75 / (drum ? 0.875 : 1), drum ? 1.0 : 1.25));
}

// a US_W x US_H picture -> the US banner's block: left half at u 4-119,
// v 0-39; right half at u 8-123, v 64-103 (src/st/e_stage_name_us.h)
function usLayout(img: number[][]): number[] {
    const out = new Array<number>(0x4000).fill(0);
    for (let y = 0; y < US_H; y++) {
        for (let x = 0; x < 116; x++) {
            out[y * 128 + 4 + x] = img[y][x];
            out[(64 + y) * 128 + 8 + x] = img[y][116 + x];
        }
    }
    return out;
}

const blank = (): number[][] => Array.from({ length: US_H }, () => new Array<number>(US_W).fill(0));

// the retranslation's 128x39 picture, centred in the US window
function usFromRt(data: Uint8Array): number[] {
    const blk = decompress(data, 0)[0]!;
    const img = blank();
    for (let y = 0; y < 39; y++) {
        for (let x = 0; x < 128; x++) {
            img[y][52 + x] = blk[y * 128 + x];
        }
    }
    return usLayout(img);
}

// the PSP's name resampled (75% / 125%) into the US window, centred
function usFromPsp(data: Uint8Array, sx = 0.75, sy = 1.25): number[] {
    const { L, cx, cy } = nameOf(decompress(data, 0)[0]!);
    const img = blank();
    for (let y = 0; y < US_H; y++) {
        for (let x = 0; x < US_W; x++) {
            let acc = 0;
            for (let j = 0; j < 4; j++) {
                for (let i = 0; i < 4; i++) {
                    acc += L(Math.floor(cx + (x + (i + 0.5) / 4 - US_W / 2) / sx),
                             Math.floor(cy + (y + (j + 0.5) / 4 - US_H / 2) / sy));
                }
            }
            img[y][x] = Math.floor((acc + 8) / 16);
        }
    }
    if (img.some((row) => row[0] || row[US_W - 1])) {
        throw new Error("banner: PSP name wider than the US window");
    }
    return usLayout(img);
}

// gen_banner_rt.py array(): padded to 4 bytes
function padded(b: Uint8Array): Uint8Array {
    const out = new Uint8Array((b.length + 3) & ~3);
    out.set(b);
    return out;
}

// -> "<disc file>@<array>": the bytes of the arrays gen_banner_rt.py writes
// (the stages' mod_banner_rt.h, the language area's banner_data.h,
// src/st/st0/mod_title_card.h)
export async function buildBanners(jp: Read, psp: Read): Promise<Map<string, Uint8Array>> {
    const out = new Map<string, Uint8Array>();
    const need = <T>(v: T | null, what: string): T => {
        if (v === null) {
            throw new Error("banner art not found: " + what);
        }
        return v;
    };
    const set = (s: string, script: "Rt" | "Psp", b: Uint8Array): void => {
        out.set(inLang(s) ? LANG_FILE + "@g_Banner" + s.toUpperCase() + script
                : discOf(s) + "@g_ModBanner" + script + "Gfx", padded(b));
    };
    const rts = new Map<string, Uint8Array>();
    const psps = new Map<string, Uint8Array>();
    for (const [s, [, want, wantPsp]] of Object.entries(STAGES)) {
        rts.set(s, need(find(await jp(discOf(s)), want), "the retranslation's " + s));
        psps.set(s, need(findPsp(await psp("PSPBIN/" + s + ".bin"), wantPsp), "the PSP's " + s));
    }
    const st0Rt = need(find(await jp("ST/ST0/ST0.BIN"), TCARD[0]), "the retranslation's title card");
    // the discs' lettering, for the names set here
    const pics = (m: Map<string, Uint8Array>): Map<string, number[]> =>
        new Map([...m].map(([s, b]) => [s, decompress(b, 0)[0]!]));
    const F = rtFont(pics(rts), decompress(st0Rt, 0)[0]!);
    const Fp = pspFont(pics(psps));
    for (const [s, [fx]] of Object.entries(STAGES)) {
        const rt = rts.get(s)!;
        const p = psps.get(s)!;
        const title = RT_TITLE[s];
        if (fx === US_FX) {
            set(s, "Rt", checked(title ? usLayout(rtStrip(F, title, US_W, US_H)) : usFromRt(rt)));
            set(s, "Psp", checked(usFromPsp(p)));
        } else {
            set(s, "Rt", title ? checked(rtBanner(F, title, fx === 1)) : rt);
            set(s, "Psp", pspArt(p, fx === 1, s));
        }
    }
    for (const [s, [, name, namePsp, drum]] of Object.entries(NAMES)) {
        set(s, "Rt", checked(rtBanner(F, name, drum === 1)));
        set(s, "Psp", checked(pspBanner(Fp, namePsp, drum === 1)));
    }
    const st0 = "ST/ST0/ST0.BIN";
    out.set(st0 + "@g_ModTcardRtGfx", padded(st0Rt));
    const d = await psp("PSPBIN/st0.bin");
    const card = need(findPsp(d, TCARD[1]), "the PSP's title card");
    const o = indexOf(d, card) - 0x40;
    const pal = d.slice(o, o + 32);
    if (md8(pal) !== TCARD[2]) {
        throw new Error("banner: the PSP title card's palette");
    }
    out.set(st0 + "@g_ModTcardPspGfx", padded(card));
    const p16 = new Uint8Array(32);
    for (let k = 0; k < 16; k++) {
        const c = pal[2 * k] | (pal[2 * k + 1] << 8);
        const v = c ? c & 0x7FFF : 0;
        p16[2 * k] = v & 0xFF;
        p16[2 * k + 1] = v >> 8;
    }
    out.set(st0 + "@g_ModTcardPspPal", p16);
    return out;
}
