// Checks build/web/apollo2.wasm against build/apollo2.exe: renders every corpus text with each synth (and voice b,
// prosody 3 with orpheus) both ways and compares the samples. Run from the repo root: node src/web/check.mjs
import { spawnSync } from "node:child_process";
import { mkdtempSync, readdirSync, readFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

const w = (await WebAssembly.instantiate(readFileSync("build/web/apollo2.wasm"), { Math })).instance.exports;
const tmp = mkdtempSync(join(tmpdir(), "apollo2-web-"));
const SYNTHS = ["orpheus", "holmes", "juno"];
const runs = [];
for (const f of readdirSync("tests/corpus").filter((f) => f.endsWith(".txt"))) {
	for (let s = 0; s < 3; s++) runs.push({ f, voice: 0, synth: s, prosody: 4 });
	runs.push({ f, voice: 1, synth: 0, prosody: 3 });
}

let bad = 0;
for (const r of runs) {
	const path = join("tests/corpus", r.f);
	const raw = readFileSync(path);
	let end = raw.findIndex((b) => b === 13 || b === 10);
	const text = raw.subarray(0, end < 0 ? raw.length : end);

	new Uint8Array(w.memory.buffer, w.web_text(), text.length + 1).set([...text, 0]);
	const n = w.web_speak(r.voice, r.synth, r.prosody);
	const got = n > 0 ? new Int16Array(w.memory.buffer, w.web_pcm(), n) : new Int16Array(0);

	const wav = join(tmp, "out.wav");
	const exe = spawnSync("build/apollo2.exe", ["-o", wav, "--synth", SYNTHS[r.synth], "--voice", "ab"[r.voice],
		"--prosody", String(r.prosody), "--text-file", path]);
	let want = new Int16Array(0), wantStatus = exe.status;
	if (exe.status === 0 || exe.status === 5) {
		const b = readFileSync(wav);
		want = new Int16Array(b.buffer.slice(b.byteOffset + 44, b.byteOffset + b.length));
	}
	const expectN = exe.status === 2 ? -2 : exe.status === 3 ? -3 : exe.status === 1 ? -1 : want.length;
	let diffs = 0, first = -1;
	if (n === expectN)
		for (let i = 0; i < got.length; i++) if (got[i] !== want[i]) { diffs++; if (first < 0) first = i; }
	const ok = n === expectN && diffs === 0 && (exe.status === 5) === !!w.web_unmodelled();
	if (!ok) bad++;
	console.log(`${ok ? "ok  " : "FAIL"} ${r.f} ${SYNTHS[r.synth]} voice ${"ab"[r.voice]} prosody ${r.prosody}: ` +
		`${n} samples (exe ${wantStatus}, ${want.length})${diffs ? `, ${diffs} differ from ${first}` : ""}`);
}
console.log(`${runs.length} runs, ${bad} failed`);
process.exit(bad ? 1 : 0);
