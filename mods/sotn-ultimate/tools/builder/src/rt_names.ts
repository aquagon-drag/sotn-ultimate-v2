// SPDX-License-Identifier: AGPL-3.0-or-later
// SOTN Ultimate Alternate: the area names made from the patched Japanese disc
// (mods/sotn-ultimate/tools/gen_warp_names.py warp_names / font_widths and
// text_rt.py sel_places_blob): build/us/mod/warp_names.h (the warp picker's
// names, compiled into WRP and RWRP) and MOD_SEL_RT_PLACES in SEL (the file
// select's and the Select map's Retrans names).
import { Jp, SEL_PLACES_OFF, selPlaces, selPlacesBlob, toS, type Overrides } from "./text_rt.ts";

// gen_warp_names.py ROOMS: (stage id for the Retrans name, PS1 name, PSP name or null)
const ROOMS: [number, string, string | null][][] = [
    [[0x07, "Entrance", null], [0x05, "Abandoned Mine", "Abandoned Pit to the Catacomb"],
     [0x01, "Outer Wall", null], [0x0B, "Castle Keep", null],
     [0x04, "Olrox's Quarters", null], [0x11, "Underground Garden", null]],
    [[0x27, "Reverse Entrance", null], [0x25, "Cave", null],
     [0x21, "Reverse Outer Wall", null], [0x2B, "Reverse Keep", null],
     [0x24, "Death Wing's Lair", null], [0x31, "Hell Garden", null]],
];
export const RT_NAME_FILES = ["ST/WRP/WRP.BIN", "ST/RWRP/RWRP.BIN"];
export const SEL_FILES = ["ST/SEL/SEL.BIN", "BIN/SELRIC2.BIN"];

// gen_warp_names.font_widths: each 8x8 tile's blank left columns << 4 | advance,
// from the US F_GAME.BIN's font page
function fontWidths(fgame: Uint8Array): Uint8Array {
    const page = fgame.subarray(0x30000, 0x32000);
    const w = new Uint8Array(256);
    for (let t = 0; t < 256; t++) {
        const cols: number[] = [];
        for (let x = 0; x < 8; x++) {
            for (let y = 0; y < 8; y++) {
                const b = page[((t >> 4) * 8 + y) * 64 + (t & 15) * 4 + (x >> 1)];
                if ((b >> ((x & 1) * 4)) & 15) {
                    cols.push(x);
                }
            }
        }
        w[t] = t === 0 ? 2 : !cols.length ? 8 : (Math.min(...cols) << 4) | (Math.max(...cols) - Math.min(...cols) + 2);
    }
    return w;
}

export function buildRtNames(jpDra: Uint8Array, jpSel: Uint8Array, usFgame: Uint8Array, ov: Overrides): Map<string, Uint8Array> {
    const places = selPlaces(new Jp(jpDra), jpSel, ov);
    const out = new Map<string, Uint8Array>();
    const blob = selPlacesBlob(places);
    for (const f of SEL_FILES) {
        out.set(f + "@sel_rt_places", blob);
    }
    const fontW = fontWidths(usFgame);
    for (const f of RT_NAME_FILES) {
        ROOMS.forEach((rooms, c) => {
            for (let s = 0; s < 3; s++) {
                rooms.forEach(([st, ps1, psp], r) => {
                    let text = ps1;
                    if (s === 1) {
                        text = psp ?? ps1;
                    } else if (s === 2) {
                        const rt = places.get(st);
                        text = rt ? rt.filter((x) => x).join(" ") : ps1;
                    }
                    out.set(f + "@g_WpName_" + c + "_" + s + "_" + r, Uint8Array.from([...toS(text), 0xFF, 0x00]));
                });
            }
        });
        out.set(f + "@g_WpFontW", fontW);
    }
    return out;
}

export { SEL_PLACES_OFF };
