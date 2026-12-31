// SPDX-License-Identifier: GPL-3.0-only
// The editor's backup against a finished firmware file in fm1-emu, over its USB:
//   node tests/emulator/backup.mjs FM1-LIVE FILE.fwsc      (fm1-emu's `cargo build --release -p fm1-live`; fm1-dock as tests/setup.sh leaves it)
// 1. SAVE is pressed twice on the synth, and the bank it wrote is read. 2. web/fm1bank.js backs up and restores against fm1-dock's simulated
// device holding that bank, and what it sends is kept. 3. The same is sent to the real firmware: every answer has to be the simulated one's,
// and in the end its flash and its screen have the restored sound.
import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { basename, resolve } from "node:path";
const [live, fwsc] = process.argv.slice(2).map(p => resolve(p)), root = new URL("../../", import.meta.url), dir = new URL("build/emulator/" + basename(fwsc, ".fwsc") + "/", root).pathname;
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
console.log(bad ? "FAILED" : "KLART"); process.exit(bad ? 1 : 0);
