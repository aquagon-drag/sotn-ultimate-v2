// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate: the retranslation's bytes in SD/TXT_RT.BIN (the
// RT text pack, mods/sotn-ultimate/tools/text_packs.py: the strings, the save
// messages, the 12 px font and the 8 px advances, the endings' copy), in
// ST/LIB/LIB.BIN (text_rt.lib_rt's mod_lib_rt.h) and in the cutscenes' RT
// copies (psp_script.py), made from the player's patched Japanese disc. node/txt_rt_recipe.py lists, for
// the release, where each one comes from: a source is a run of a JP file's
// bytes, as they are or decoded and encoded again as the pack has it (src/
// text_rt.ts); a run puts a stretch of a source at a file offset. The chunks'
// checksums are made again over them; the rest of the file is in the patch.
import { rt8Table } from "./rt_font8.ts";
import type { TextRun } from "./psp_text.ts";
import { decodeRun, encodeLenient, Jp } from "./text_rt.ts";

// [JP file, "8" | "12" | "12l" | "raw" | "adv", offset, bytes, "s" | "b" | ""]
export type TxtRtSrc = [string, string, number, number, string];
export interface TxtRtRecipe {
    srcs: TxtRtSrc[];
    // per disc file: TXT_RT.BIN's chunks [start, size, the sum of their other words]
    files: Record<string, { csums: [number, number, number][] }>;
}

// the patched JP disc's files the sources read
export function txtRtFiles(r: TxtRtRecipe): string[] {
    return [...new Set(["DRA.BIN", ...r.srcs.map((s) => s[0])])];
}

// the span's bytes, run after run (a run [dst, -1, chunk, 2]: that chunk's checksum)
export function txtRtBytes(files: Map<string, Uint8Array>, r: TxtRtRecipe, path: string, runs: TextRun[]): Uint8Array {
    const csums = r.files[path].csums;
    const jp = new Jp(files.get("DRA.BIN")!);
    const made = new Map<number, Uint8Array>();
    const src = (k: number): Uint8Array => {
        let b = made.get(k);
        if (!b) {
            const [f, enc, o, n, to] = r.srcs[k];
            const data = files.get(f)!;
            b = enc === "raw" ? data.slice(o, o + n)
                : enc === "adv" ? Uint8Array.from(rt8Table(data).map(([, a]) => a))
                : Uint8Array.from(encodeLenient(decodeRun(jp, data, o, n, enc), to));
            made.set(k, b);
        }
        return b;
    };
    const out = new Uint8Array(runs.reduce((s, x) => s + x[3], 0));
    const sums = csums.map(([, , base]) => base);
    const csumAt: [number, number][] = [];
    let at = 0;
    for (const [dst, k, o, n] of runs) {
        if (k < 0) {
            csumAt.push([at, o]);
        } else {
            const b = src(k);
            if (o + n > b.length) {
                throw new Error("SD/TXT_RT.BIN: source " + k + " is shorter than the release's");
            }
            const c = csums.findIndex(([s, size]) => dst >= s + 8 && dst + n <= s + size);
            for (let j = 0; j < n; j++) {
                out[at + j] = b[o + j];
                if (c >= 0) {
                    sums[c] += ((dst + j) & 1) ? b[o + j] << 8 : b[o + j];
                }
            }
        }
        at += n;
    }
    for (const [a, c] of csumAt) {
        out[a] = sums[c] & 0xFF;
        out[a + 1] = (sums[c] >> 8) & 0xFF;
    }
    return out;
}
