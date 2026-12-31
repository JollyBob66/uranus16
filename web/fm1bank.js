/* SPDX-License-Identifier: GPL-3.0-only */
/* The sounds stored on an FM-1, read and written over USB, and the file they are kept in. fm1-dock, which URANUS 16 is built on,
 * hands out and takes a module's banks (firmware/src/dock.c, "the banks from the computer"); this is the other side of that, after
 * its docs/dock.js by Joakim Eriksson. web/make.py puts it into the editor.
 *   a frame  F0 7D 48 42 cmd seq pack7(payload, its CRC-32) F7;  a reply: cmd | 0x40, the same seq, a status first
 *   a file   .hbk: "HBKF", u16 format 1, u16 count, 8 bytes; per bank the module's name[24], u16 idx, u16, u32 version, u32 length, u32 CRC, the bytes
 * From 1.2 the drum patterns, the sequence and the drums' knobs (201 bytes, web/rhythm.js) go the same way: the MODULE message, one to the synth that
 * plays, which URANUS 16 answers itself (uranus88.c, "the rhythm, by USB"). In the file they are an entry of their own, RHYTHM, that older pages and fm1-dock's skip.
 * A bank here: { idx: 0 (slots 1..128), 1 (129..256) or 2, 3 (from 1.1: two copies of what is new in all 256 sounds), version, data }. There is a command that erases a bank: it is not used. */
const FM1Bank = (() => {
  "use strict";
  const NAME = "URANUS 16", RHYTHM = "URANUS 16 RHYTHM", MAX = 8176, C = { HELLO: 1, LIST: 2, MODULE: 0x23, BANKS: 0x24, READ: 0x25, WRITE: 0x26 };
  /* the banks this version's firmware can load, by their first word: their length (uranus88.c, LIB_MAGIC and the older ones) */
  const KINDS = { 0x4A50424F: 7940, 0x4A50424E: 7812, 0x4A50424D: 7812, 0x4A50424C: 7684 };
  const STORE = 0x4A505831; KINDS[STORE] = 7944;  /* (ST_MAGIC) */
  const TAB = Uint32Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xEDB88320 ^ (n >>> 1) : n >>> 1; return n; });
  const crc32 = b => { let c = 0xFFFFFFFF; for (const x of b) c = TAB[(c ^ x) & 255] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; };
  const u16 = v => [v & 255, v >> 8 & 255], u32 = v => [v & 255, v >>> 8 & 255, v >>> 16 & 255, v >>> 24 & 255];
  const r16 = (d, o) => d[o] | d[o + 1] << 8, r32 = (d, o) => (d[o] | d[o + 1] << 8 | d[o + 2] << 16 | d[o + 3] << 24) >>> 0;
  const n24 = s => [...s].map(c => c.charCodeAt(0)).concat(new Array(24 - s.length).fill(0)), name24 = n24(NAME);
  const ours = (d, o, s = NAME) => n24(s).slice(0, s.length + 1).every((c, i) => d[o + i] === c);   /* up to its 0: after that the unit sends whatever was there */

  /* ---- the file */
  function pack(banks, rhythm, version = 0) {
    const all = rhythm ? [...banks, { name: RHYTHM, idx: 0, version, data: rhythm }] : banks, out = [0x48, 0x42, 0x4B, 0x46, ...u16(1), ...u16(all.length), ...new Array(8).fill(0)];
    for (const b of all) { out.push(...n24(b.name || NAME), ...u16(b.idx), 0, 0, ...u32(b.version || 0), ...u32(b.data.length), ...u32(crc32(b.data))); for (const x of b.data) out.push(x); }
    return Uint8Array.from(out);
  }
  function open(f) {                                /* { banks: URANUS 16's in it, rhythm: its bytes or null }; the errors are for the user to read */
    if (f.length < 16 || r32(f, 0) !== 0x464B4248) throw new Error("That file is not a backup of an FM-1.");
    if (r16(f, 4) !== 1) throw new Error("That backup is of a newer kind than this page can read.");
    const out = []; let at = 16, rhythm = null;
    for (let n = r16(f, 6); n; n--) {
      const size = at + 40 <= f.length ? r32(f, at + 32) : 0, data = f.slice(at + 40, at + 40 + size);
      if (!size || size > MAX || data.length !== size || crc32(data) !== r32(f, at + 36)) throw new Error("That backup is damaged, so nothing in it is used.");
      if (ours(f, at)) out.push({ idx: r16(f, at + 24), version: r32(f, at + 28), data }); else if (ours(f, at, RHYTHM)) rhythm = data;
      at += 40 + size;
    }
    if (!out.length && !rhythm) throw new Error("That backup has no URANUS 16 sounds in it.");
    return { banks: out, rhythm };
  }
  const unpack = f => open(f).banks;
  const known = d => d.length > 4 && KINDS[r32(d, 0)] === d.length;
  const inPlace = b => b.idx < 4 && known(b.data) && (b.idx > 1) === (r32(b.data, 0) === STORE);     /* one this version can load, where it looks for it */
  const same = (a, b) => a.length === b.length && a.every(p => b.some(q => q.idx === p.idx && q.data.length === p.data.length && q.data.every((x, i) => x === p.data[i])));

  /* ---- the unit */
  function pack7(b) { const out = []; let a = 0, n = 0; for (const x of b) { a |= x << n; n += 8; while (n >= 7) { out.push(a & 127); a >>>= 7; n -= 7; } } if (n) out.push(a & 127); return out; }
  function unpack7(b) { const out = []; let a = 0, n = 0; for (const x of b) { a |= x << n; n += 7; if (n >= 8) { out.push(a & 255); a >>>= 8; n -= 8; } } return Uint8Array.from(out); }
  const frame = (cmd, seq, p) => [0xF0, 0x7D, 0x48, 0x42, cmd, seq, ...pack7([...p, ...u32(crc32(p))]), 0xF7];
  function parse(m) {                               /* null: not fm1-dock's, or damaged */
    if (m.length < 12 || m[0] !== 0xF0 || m[1] !== 0x7D || m[2] !== 0x48 || m[3] !== 0x42) return null;
    const d = unpack7(m.slice(6, m.length - 1)), n = d.length - 4;
    return n > 0 && crc32(d.subarray(0, n)) === r32(d, n) ? { cmd: m[4] & 0x3F, seq: m[5], d: d.subarray(0, n) } : null;
  }
  const OTHER = "Another synth is chosen on the FM-1. Choose URANUS 16 there, then try again.";
  const SILENT = "The FM-1 did not answer. Check the cable, and that URANUS 16 is running on it.";
  class Unit {
    constructor(input, output) { this.input = input; this.output = output; this.seq = 0; this.wait = null; input.onmidimessage = m => { const r = m.data[0] === 0xF0 && parse(m.data); if (r && this.wait) this.wait(r); }; }
    close() { this.input.onmidimessage = null; }
    /* one command; each reply goes to take(d), which returns true at the last. false: silence for ms */
    send(cmd, p, ms, take) {
      return new Promise((done, fail) => {
        const seq = this.seq = this.seq + 1 & 127; let t = 0;
        const end = ok => { clearTimeout(t); this.wait = null; done(ok); }, arm = () => { clearTimeout(t); t = setTimeout(() => end(false), ms); };
        this.wait = r => { if (r.seq !== seq || (r.cmd !== cmd && r.cmd !== 0x3F)) return; arm(); if (r.cmd === 0x3F || take(r.d)) end(true); };
        arm(); try { this.output.send(frame(cmd, seq, p)); } catch (e) { clearTimeout(t); this.wait = null; fail(new Error(SILENT)); }
      });
    }
    async ask(cmd, p, ms = 1000, tries = 3) { for (let d = null; tries; tries--) if (await this.send(cmd, p, ms, r => { d = r; return true; }) && d) return d; throw new Error(SILENT); }
    /* a list: its rows and its end, asked for again when something of it was lost. fm1-dock loses about one message in a hundred that comes to
     * it (platform_poll: one between its own look and the updater's), and a backup must never be half of what is there without a word */
    async table(cmd, whole) { for (let t = 0; t < 4; t++) { const rows = new Map(); let end = null; await this.send(cmd, [], 700, d => { if (d[1] === 0xFF) { end = d; return true; } rows.set(d[1], d); return false; }); const out = [...rows.values()]; if (end && whole(out, end)) return out; } throw new Error(SILENT); }
    /* URANUS 16's version on the unit, null: there is none on it (said twice) */
    async version() { let no = 0; const l = (await this.table(C.LIST, l => l.some(d => ours(d, 16)) || ++no === 2)).filter(d => ours(d, 16)); return this.ver = l.length ? r32(l[0], 4) : null; }
    /* its banks, and in .free how many more there is room for. The end says how many the unit has [2] and how many of those no module here owns [3] */
    async list() { return (await this.table(C.BANKS, (l, end) => { this.free = end[3]; return l.filter(d => d[2] !== 0xFF).length === end[2] - end[3]; })).filter(d => d[2] !== 0xFF && ours(d, 20)).map(d => ({ slot: d[1], idx: r32(d, 16), size: r32(d, 8), crc: r32(d, 12) })); }
    async readAll(progress = () => {}) {
      const l = (await this.list()).sort((a, b) => a.idx - b.idx), version = await this.version(), out = [], all = l.reduce((n, b) => n + b.size, 0); let got = 0;
      for (const b of l) {
        const data = new Uint8Array(b.size);
        for (let at = 0; at < b.size;) {
          const d = await this.ask(C.READ, [b.slot, 0, 0, 0, ...u32(at)]), n = Math.min(d.length - 8, b.size - at);
          if (d[0] || n <= 0 || r32(d, 4) !== at) throw new Error("The FM-1 could not read its sounds. Try again.");
          data.set(d.subarray(8, 8 + n), at); at += n; got += n; progress(got / all);
        }
        if (crc32(data) !== b.crc) throw new Error("The sounds on the FM-1 changed while they were read. Try again.");
        out.push({ idx: b.idx, version, data });
      }
      return out;
    }
    /* one message to the synth that plays, and its answer in [1]: a byte, or with `strict` its error */
    async module(p, strict) {
      const d = await this.ask(C.MODULE, p, 300, 8); if (d[0] === 9 || d[0] === 11 && d[2] !== this.cur) throw new Error(OTHER);
      if (strict && d[0]) throw new Error(d[1] === 2 ? "The FM-1 is recording. Stop that on it, then try again." : "The FM-1 did not take it (" + d[0] + ", " + d[1] + "). Try again."); return d[1];
    }
    async sum() { let c = 0; for (let i = 0; i < 4; i++) c |= await this.module([0x6B, i]) << 8 * i; return c >>> 0; }
    /* the drum patterns and the sequence on it. They come one byte at a time, so first it is asked for their sum: often they are what somebody here has
     * already (guesses). null: they can't be had, and .no says why, for the user to read; .old: because it is older than 1.2 */
    async rhythm(progress = () => {}, guesses = []) {
      this.cur = (await this.ask(C.HELLO, []))[4]; this.no = ""; this.old = false;
      if (!(await this.table(C.LIST, l => l.some(d => d[1] === this.cur))).some(d => d[1] === this.cur && ours(d, 16))) { this.no = OTHER; return null; }
      if ([9, 10].includes((await this.ask(C.MODULE, [0x6B, 0]))[0])) { this.no = "This needs version 1.2 on the FM-1."; this.old = true; return null; }
      for (let t = 0; t < 4; t++) {
        const s = await this.sum(), g = guesses.find(b => b && crc32(b) === s); if (g) return Uint8Array.from(g);
        const b = new Uint8Array(201); for (let i = 0; i < 201; i++) { b[i] = await this.module([0x72, i]); progress(i / 201); } if (crc32(b) === s) return b;
      }
      throw new Error("Something is being changed on the FM-1. Leave it alone for a moment, then try again.");
    }
    /* `now` becomes `want`: from..to of it written in one message, all or none, and what the FM-1 has then has the sum it should */
    async putRhythm(now, want, from = 0, to = 201) {
      const all = Uint8Array.from(now); all.set(want.subarray(from, to), from); await this.module([0x77, from, ...want.subarray(from, to)], true);
      if (await this.sum() !== crc32(all)) throw new Error("It has not come out right on the FM-1. Was something changed there meanwhile? Try again."); return all;
    }
    choosePattern(n) { return this.module([0x70, n], true); }
    /* one bank in place of `was`, what the unit had there (null: nothing). It is written when all of it has come whole; URANUS 16 starts again
     * after it. The unit's list is asked before every order to write: something else than `was` there has been saved since (error.changed), and
     * after an order without an answer it tells which of the two was lost */
    async write(b, was, progress = () => {}) {
      const check = d => { if (d[0]) throw new Error(d[0] === 4 ? "The FM-1 has no room for these sounds." : "The FM-1 did not take the sounds (" + d[0] + "). Try again."); }, step = async p => check(await this.ask(C.WRITE, p));
      const is = (n, w) => w ? !!n && n.size === w.data.length && n.crc === crc32(w.data) : !n;
      await step([0x42, 0, ...u16(b.idx), ...u32(b.data.length), ...u32(crc32(b.data)), ...name24]);
      for (let at = 0; at < b.data.length; at += 256) { await step([0x44, 0, 0, 0, ...u32(at), ...b.data.subarray(at, at + 256)]); progress(at / b.data.length); }
      for (let t = 0, d = null; t < 4; t++) {
        const n = (await this.list()).find(n => n.idx === b.idx);
        if (t && is(n, b)) return;
        if (!is(n, was)) throw Object.assign(new Error("A sound was saved on the FM-1 meanwhile."), { changed: true });
        if (t < 3 && await this.send(C.WRITE, [0x45], 4000, r => { d = r; return true; }) && d) return check(d);
      }
      throw new Error(SILENT);
    }
  }
  return { pack, open, unpack, known, inPlace, same, Unit, frame, parse, crc32, KINDS };
})();
