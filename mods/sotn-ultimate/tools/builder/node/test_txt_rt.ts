// SPDX-License-Identifier: AGPL-3.0-or-later
// src/txt_rt.ts against the build: node/txt_rt_recipe.py's recipe, the
// patched JP files from disks/jpre, build/us/TXT_RT.BIN rebuilt from the file
// with the runs blanked
import { execFileSync } from "node:child_process";
import * as fs from "node:fs";
import * as path from "node:path";
import { md5 } from "../src/md5.ts";
import { txtRtBytes, txtRtFiles } from "../src/txt_rt.ts";

const ROOT = path.resolve(import.meta.dirname, "../../../../..");
const r = JSON.parse(execFileSync(path.join(ROOT, ".venv/bin/python"),
    [path.join(ROOT, "mods/sotn-ultimate/tools/builder/node/txt_rt_recipe.py")],
    { cwd: ROOT, encoding: "utf8", maxBuffer: 64 << 20 }));
const jpre = process.env.MOD_JPRE_DIR || path.join(ROOT, "disks/jpre");
const files = new Map(txtRtFiles(r).map((f) => [f, new Uint8Array(fs.readFileSync(path.join(jpre, f)))]));
let bad = 0;
const BUILT: Record<string, string> = { "SD/TXT_RT.BIN": "TXT_RT.BIN", "BIN/CENP.BIN": "CENP.BIN" };
for (const disc of Object.keys(r.files)) {
    const built = BUILT[disc] ?? path.basename(disc);
    const rec = r.files[disc];
    const file = new Uint8Array(fs.readFileSync(path.join(ROOT, "build/us", built)));
    if (md5(file) !== rec.md5) {
        throw new Error(disc + ": recipe md5");
    }
    const text = txtRtBytes(files, r, disc, rec.runs);
    const blank = file.slice();
    for (const [dst, , , n] of rec.runs) {
        blank.fill(0, dst, dst + n);
    }
    let o = 0;
    for (const [dst, , , n] of rec.runs) {
        blank.set(text.subarray(o, o + n), dst);
        o += n;
    }
    const ok = md5(blank) === md5(file);
    bad += ok ? 0 : 1;
    console.log("txt_rt: %s %d bytes in %d runs, rebuilt file %s", disc, text.length, rec.runs.length,
                ok ? "identical" : "DIFFERENT");
}
process.exit(bad ? 1 : 0);
