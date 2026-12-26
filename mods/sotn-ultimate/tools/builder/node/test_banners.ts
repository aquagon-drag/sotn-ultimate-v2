// SPDX-License-Identifier: AGPL-3.0-or-later
// node mods/sotn-ultimate/tools/builder/node/test_banners.ts
//   src/banner_rt.ts against gen_banner_rt.py's generated headers, and
//   BIN/F_GAME.BIN (Gold frame, 8 px glyphs) against the build's, from disks/
import * as fs from "node:fs";
import * as path from "node:path";
import { BANNER_SOURCES, buildBanners, LANG_FILE } from "../src/banner_rt.ts";
import { goldFrame } from "../src/mar_hud.ts";
import { rtFont8 } from "../src/rt_font8.ts";
import { arrayBytes, parseCArrays } from "./c_arrays.ts";
import { ROOT } from "./util.ts";

const read = (dir: string) => async (p: string) => new Uint8Array(fs.readFileSync(path.join(ROOT, "disks", dir, p)));
const t0 = Date.now();
const got = await buildBanners(read("jpre"), read("psp"));
const ms = Date.now() - t0;
let ok = 0;
let bad = 0;
for (const b of [...BANNER_SOURCES, { disc: LANG_FILE, header: "build/us/mod/resident/banner_data.h" },
                 { disc: "ST/ST0/ST0.BIN", header: "src/st/st0/mod_title_card.h" }]) {
    for (const a of parseCArrays(path.join(ROOT, b.header), [])) {
        const k = b.disc + "@" + a.name;
        if (Buffer.from(arrayBytes(a)).equals(Buffer.from(got.get(k) ?? []))) {
            ok++;
        } else {
            bad++;
            console.log("DIFFERS " + k);
        }
        got.delete(k);
    }
}
console.log("banners: %d identical, %d differ, %d made with no array (%d ms)", ok, bad, got.size, ms);
const us = await read("us")("BIN/F_GAME.BIN");
const f = rtFont8(goldFrame(us.slice()), us.slice(0x30000, 0x32000), await read("jpre")("DRA.BIN"), await read("jpre")("BIN/F_GAME.BIN"));
const same = Buffer.from(f).equals(fs.readFileSync(path.join(ROOT, "build/us/F_GAME.BIN")));
console.log("F_GAME.BIN: %s", same ? "identical" : "DIFFERENT");
process.exit(bad || got.size || !same ? 1 : 0);
