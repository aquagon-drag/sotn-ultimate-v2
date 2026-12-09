// SPDX-License-Identifier: AGPL-3.0-or-later
// src/txt_rt.ts against the build: node/txt_rt_recipe.py's recipe, the
// patched JP files from disks/jpre, build/us/TXT_RT.BIN rebuilt from the file
// with the runs blanked
import { execFileSync } from "node:child_process";
import * as fs from "node:fs";
import * as path from "node:path";
import { md5 } from "../src/md5.ts";
import { TXT_RT_FILES, txtRtBytes } from "../src/txt_rt.ts";

const ROOT = path.resolve(import.meta.dirname, "../../../../..");
const r = JSON.parse(execFileSync(path.join(ROOT, ".venv/bin/python"),
    [path.join(ROOT, "mods/sotn-ultimate/tools/builder/node/txt_rt_recipe.py")],
    { cwd: ROOT, encoding: "utf8", maxBuffer: 64 << 20 }));
const file = new Uint8Array(fs.readFileSync(path.join(ROOT, "build/us/TXT_RT.BIN")));
if (md5(file) !== r.md5) {
    throw new Error("recipe md5");
}
const jpre = process.env.MOD_JPRE_DIR || path.join(ROOT, "disks/jpre");
const files = new Map(TXT_RT_FILES.map((f) => [f, new Uint8Array(fs.readFileSync(path.join(jpre, f)))]));
const text = txtRtBytes(files, r, r.runs);
const blank = file.slice();
let o = 0;
for (const [dst, , , n] of r.runs) {
    blank.fill(0, dst, dst + n);
    o += n;
}
o = 0;
for (const [dst, , , n] of r.runs) {
    blank.set(text.subarray(o, o + n), dst);
    o += n;
}
console.log("txt_rt: %d bytes in %d runs, rebuilt file %s", text.length, r.runs.length,
            md5(blank) === md5(file) ? "identical" : "DIFFERENT");
if (md5(blank) !== md5(file)) {
    process.exit(1);
}
