// SPDX-License-Identifier: GPL-3.0-only
// The editor's backup against a finished firmware file in fm1-emu, over its USB:
//   node tests/emulator/backup.mjs FM1-LIVE FILE.fwsc [old: the file is from before 1.2]      (fm1-emu's `cargo build --release -p fm1-live`; fm1-dock as tests/setup.sh leaves it)
// 1. SAVE is pressed twice on the synth, and the bank it wrote is read. 2. web/fm1bank.js backs up and restores against fm1-dock's simulated
// device holding that bank, and what it sends is kept. 3. The same is sent to the real firmware: every answer has to be the simulated one's,
// and in the end its flash and its screen have the restored sound. 4. From 1.2: the drum patterns, the sequence and the kit, which the firmware itself
// answers for. Written, kept through a start, read by web/fm1bank.js, and put back after a bank, as a restore does. (With "old": that the editor is told so.)
import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { basename, resolve } from "node:path";
const [live, fwsc] = process.argv.slice(2, 4).map(p => resolve(p)), old = process.argv[4] === "old", root = new URL("../../", import.meta.url), dir = new URL("build/emulator/" + basename(fwsc, ".fwsc") + "/", root).pathname;
const { Device } = await import(new URL("fm1-dock/docs/demo.js", root));
const FM1Bank = new Function(readFileSync(new URL("web/fm1bank.js", root), "utf8") + "return FM1Bank")();
rmSync(dir, { recursive: true, force: true }); mkdirSync(dir + "work", { recursive: true });
let bad = 0; const ck = (c, t) => { console.log((c ? "ok   " : "FAIL ") + t); if (!c) bad++; };
const hex = b => Buffer.from(b).toString("hex"), u32 = v => [v & 255, v >>> 8 & 255, v >>> 16 & 255, v >>> 24 & 255];
function run(sends, keys, ms) {                     // [[ms, frame]] -> the answers to each, in order
  // (all of it twice, as the editor asks again when no answer comes: fm1-dock loses about one in a hundred, a race in its platform_poll)
  sends = sends.flatMap(([t, f]) => [[t, f], [t + 15, f]]); const seqs = [...new Set(sends.map(([, f]) => f[5]))];
  writeFileSync(dir + "sends.txt", sends.map(([t, f]) => t + ":" + hex(f)).join(";"));
  const out = execFileSync(live, ["--fwsc", fwsc, "--usb", "--lcd-only", "--flash", dir + "flash.bin", "--shot", String(Math.ceil(ms))], { cwd: dir, env: { ...process.env, FM1_USB_SEND: "@" + dir + "sends.txt", FM1_BENCH_KEYS: keys }, maxBuffer: 1 << 26 }).toString();
  const all = [...out.matchAll(/usb in: +(f0 7d 48 42[ 0-9a-f]*)/g)].map(m => FM1Bank.parse(Uint8Array.from(m[1].trim().split(" "), h => parseInt(h, 16)))).filter(Boolean);
  return seqs.flatMap(s => { const l = all.filter(a => a.seq === s); return l.length && (l[0].cmd === 2 || l[0].cmd === 0x24) ? l.slice(0, l.findIndex(a => a.d[1] === 255) + 1) : l.slice(0, 1); });
}
const T = 5000, press = (t, k) => `${t}:${k},${t + 80}:${k}^`;

// 1. a sound saved on the synth
let r = run([[T + 2500, FM1Bank.frame(0x24, 1, [])]], [press(T, "SAVE"), press(T + 500, "SAVE")].join(), T + 2800).filter(a => a.seq === 1);
ck(r.length === 2, "SAVE twice: one bank on the synth"); const slot = r[0].d[1], size = r[0].d[8] | r[0].d[9] << 8, from = [];
for (let at = 0; at < size; at += 240) from.push([Math.round(T + at / 6), FM1Bank.frame(0x25, at / 240 & 127, [slot, 0, 0, 0, ...u32(at)])]);
r = run(from, "", T + size / 6 + 300); const bank = Uint8Array.from(r.flatMap(a => [...a.d.subarray(8)])).slice(0, size);
ck(FM1Bank.known(bank), "of the kind the editor knows, " + size + " bytes"); const name = i => String.fromCharCode(...bank.slice(4 + 62 * i + 50, 4 + 62 * i + 62)).replace(/\0.*/, ""); console.log("     slot 1 is " + name(0) + ", slot 81 " + name(80));

// 2. backup, restore of another bank, backup, on the simulated device
const dev = new Device({ model: "FM-1", identity: "FM-1_9161981", dock: "1.0", package: [["SINE", 0, 0]], added: [["URANUS 16", 90000]], banks: [] }, 0x2400, null, null);
dev.banks[slot] = { name: "URANUS 16", idx: 0, data: bank.slice() };
const sent = [], said = [], port = { onmidimessage: null }; dev.input.addEventListener("midimessage", e => { said.push(FM1Bank.parse(e.data)); port.onmidimessage({ data: e.data }); });
const u = new FM1Bank.Unit(port, { send: f => { sent.push(f); dev.output.send(f); } });
const now = await u.readAll(), next = bank.slice(); next.set([..."FROM BACKUP\0"].map(c => c.charCodeAt(0)), 4 + 50); next[4 + 62 * 100] = 2;
ck(FM1Bank.same(now, [{ idx: 0, data: bank }]), "backup of it"); const read = sent.length;
await u.write({ idx: 0, data: next }, { idx: 0, data: bank }); const wrote = sent.length; ck(FM1Bank.same(await u.readAll(), [{ idx: 0, data: next }]), "restore and backup again, " + sent.length + " messages");

// 3. the same messages to the real firmware
let t = T; const times = sent.map((f, i) => { const at = t; t += f[4] === 0x26 && i === wrote - 1 ? 2500 : 40; return [at, f]; });
const cut = d => { const z = d.indexOf(0, 20); return hex(d.map((x, i) => i > z && i >= 20 ? 0 : x)); };      // (after a name's 0 the real one has whatever was there)
const real = run(times, "", t + 1500), pick = l => l.filter(a => a.cmd !== 2).map(a => a.cmd + ":" + (a.cmd === 0x24 ? a.d[1] === 255 ? hex(a.d) : cut(a.d) : a.cmd === 0x26 ? hex(a.d.subarray(0, 1)) : hex(a.d)));
const a = pick(real), b = pick(said), miss = b.findIndex((x, i) => x !== a[i]);
ck(a.length === b.length && miss < 0, "the real firmware answers all of it the same, " + a.length + " answers" + (miss < 0 ? "" : ": the first other is " + miss + "\n" + String(a[miss]).slice(0, 160) + "\n" + b[miss].slice(0, 160)));
const back = real.slice(-Math.ceil(size / 240) - 3).filter(x => x.cmd === 0x25), got = Uint8Array.from(real.filter(x => x.cmd === 0x25).slice(-Math.ceil(size / 240)).flatMap(x => [...x.d.subarray(8)])).slice(0, size);
ck(hex(got) === hex(next), "and has the restored bank in its flash");
const p2 = { onmidimessage: null }, w = new FM1Bank.Unit(p2, { send: f => { const c = { cmd: f[4], seq: f[5] }, first = real.find(x => x.cmd === c.cmd).seq; setTimeout(() => real.filter(x => x.cmd === c.cmd && x.seq === first).forEach(x => p2.onmidimessage({ data: Uint8Array.from(FM1Bank.frame(x.cmd | 0x40, c.seq, x.d)) }))); } });
ck([1, 2].includes(await w.version()) && (await w.list()).length === 1, "the editor finds URANUS 16 and its bank in the real answers");
run([], "", 7000); console.log("     its screen after the next start: " + dir + "work/lcd.ppm (slot 1 has to be FROM BACKUP)");
// 4. the rhythm. ask: [ms, command, payload] -> what the real firmware answered to each
function ask(l, ms) { const r = run(l.map(([at, c, p], i) => [at, FM1Bank.frame(c, i, p)]), "", ms); return l.map((_, i) => r.filter(a => a.seq === i)); }
const msg = f => FM1Bank.parse(f) || { cmd: f[4], seq: f[5], d: [] };      // (one without a payload is none to parse)
const M = 0x23, every = (at, l) => l.map((p, i) => [at + 40 * i, M, p]), SUM = [0, 1, 2, 3].map(i => [0x6B, i]), val = l => l.map(a => a[0] && !a[0].d[0] ? a[0].d[1] : -1);
const sum = l => { const v = l.map(a => a[0]?.d[0] === 11 ? a[0].d[1] : -1); return v.includes(-1) ? -1 : (v[0] | v[1] << 8 | v[2] << 16 | v[3] << 24) >>> 0; }, crc = b => FM1Bank.crc32(b);
// web/fm1bank.js on answers that the real firmware has given: the same question, the same answer
function replay(q, a) { const port = { onmidimessage: null }, key = (c, p) => c + ":" + hex(p), had = new Map(q.map(([, c, p], i) => [key(c, p), a[i]]));
  return new FM1Bank.Unit(port, { send: f => { const m = msg(f); setTimeout(() => (had.get(key(m.cmd, m.d)) || []).forEach(x => port.onmidimessage({ data: Uint8Array.from(FM1Bank.frame(x.cmd | 0x40, m.seq, x.d)) }))); } }); }
const head = [[T, 1, []], [T + 60, 2, []]], first = [...head, ...every(T + 200, SUM)]; let a4 = ask(first, T + 600);
if (old) {
  const w4 = replay(first, a4); ck(await w4.rhythm() === null && w4.old, "older than 1.2: the editor is told so, and leaves the rhythm alone");
} else {
  const had = sum(a4.slice(2)), mine = k => Uint8Array.from({ length: 201 }, (_, i) => i < 144 ? i * 37 + k & 255 : i === 144 ? 11 : i < 177 ? [60 + k, 255, 48, 254][i % 4] : i * 5 + k & 127), A4 = mine(1), B4 = mine(2), write = b => [0x77, 0, ...b];
  // written whole, one that cannot be refused whole, and the pattern chosen; then left alone until it is stored
  const junk = B4.slice(); junk[200] = 200; const q = every(T, [write(A4), ...SUM, write(junk), ...SUM, [0x70, 2]]); a4 = ask(q, T + 7000);
  ck(had >= 0 && had !== crc(A4) && val(a4)[0] === 0 && sum(a4.slice(1, 5)) === crc(A4), "the rhythm is written");
  ck(a4[5][0]?.d[0] === 11 && a4[5][0].d[1] === 1 && sum(a4.slice(6, 10)) === crc(A4) && val(a4)[10] === 0, "a damaged one is refused whole");
  // after a start: read byte by byte, in two halves (a message has one of 128 numbers)
  const bytes = (from, to) => Array.from({ length: to - from }, (_, i) => [0x72, from + i]), q1 = [...first, ...every(T + 400, bytes(0, 100))], q2 = every(T, bytes(100, 201));
  const both = [...ask(q1, T + 4800), ...ask(q2, T + 4400)], got4 = await replay([...q1, ...q2], both).rhythm();
  ck(got4 && hex(got4) === hex(A4), "it is there after a start, and the editor reads all 201 bytes of it");
  // a restore: another rhythm that is not stored yet, then a bank. The module starts again after the bank, and the rhythm is written last
  const n0 = sent.length; await u.write({ idx: 0, data: bank }, { idx: 0, data: next }); const w = sent.slice(n0).map(msg), t0 = T + 100, t1 = t0 + 40 * w.length + 2500;
  const q3 = [[T, M, write(B4)], ...w.map((m, i) => [t0 + 40 * i, m.cmd, [...m.d]]), ...every(t1, [...SUM, write(B4), ...SUM])]; a4 = ask(q3, t1 + 7000); const end = a4.slice(-9);
  ck(a4.slice(1, 1 + w.length).every(x => x.length && (x[0].cmd !== 0x26 || !x[0].d[0])), "a bank is written over the other"); ck([crc(A4), crc(B4)].includes(sum(end.slice(0, 4))), "the synth answers for a whole rhythm after it");
  ck(val(end)[4] === 0 && sum(end.slice(5)) === crc(B4), "the rhythm is written last");
  const q4 = [...every(T, SUM), ...Array.from({ length: Math.ceil(size / 240) }, (_, i) => [T + 200 + 40 * i, 0x25, [slot, 0, 0, 0, ...u32(i * 240)]])]; a4 = ask(q4, T + 2500);
  ck(sum(a4.slice(0, 4)) === crc(B4) && hex(a4.slice(4).flatMap(x => x.length ? [...x[0].d.subarray(8)] : [])).slice(0, 2 * size) === hex(bank), "and after the next start both the sounds and the rhythm are the restored ones");
}
console.log(bad ? "FAILED" : "KLART"); process.exit(bad ? 1 : 0);
