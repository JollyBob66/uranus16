/* SPDX-License-Identifier: GPL-3.0-only */
/* Drum patterns and sequences for the editor's Rhythm tab: what makes them up, and the bytes they are on the FM-1. No page in it: tests/editor/rhythm.py.
 * A rhythm is { pat: eight patterns of nine rows (bit s: step s), len: LENGTH - 1, a: track 1, b: track 2 (LOWER), kit: TUNE, DECAY and LEVEL of the
 * eight drums (128 more in the first: KIT is HARD) }, and never changed in place. A step of a track is a note, REST or TIE. The order of the bytes is uranus88.c's ("the rhythm, by USB"). */
const Rhythm = (() => {
  "use strict";
  const REST = 255, TIE = 254, factory = __DRUMS__, FIRST = __RHYTHM0__;     /* (web/make.py: out of the firmware's source) */
  const ROWS = [["BD", "Bass drum"], ["SD", "Snare"], ["LT", "Low tom"], ["CP", "Clap"], ["RS", "Rim shot"], ["CB", "Cowbell"], ["CH", "Closed hi-hat"], ["OH", "Open hi-hat"], ["AC", "Accent: louder"]];
  const BD = 0, SD = 1, LT = 2, CP = 3, RS = 4, CB = 5, CH = 6, OH = 7, AC = 8;
  /* the same number, the same beat: moving a slider changes the one that is there */
  const rng = seed => { let a = seed >>> 0; return () => { a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; };
  const from = (r, l) => l[Math.floor(r() * l.length)];

  /* ---- drums. How likely a hit is on each step, in tenths: X always */
  const sow = (r, s) => { let m = 0; for (let i = 0; i < 16; i++) { const c = s[i], n = r(); if (c === "X" || (c !== "." && n * 10 < +c)) m |= 1 << i; } return m; };
  const HATS = { off: "..X...X...X...X.", eight: "X.X.X.X.X.X.X.X.", most: "X8X8X8X8X8X8X8X8", late: "XX.XXX.XXX.XXX.X", few: "X.3.X.3.X.3.X.5." };
  const STYLES = [
    { bd: ["X...X...X...X...", "X...X...X...X..3", "X...X.3.X...X.3."], back: [CP, SD, CP], hats: ["late", "off", "most"], open: "..X...X...X...X.", openAt: .75, more: { [RS]: "...3..5...3..5..", [CB]: "..1...1...2...1.", [LT]: ".............23." }, ac: ["X...X...X...X...", "....X.......X..."] },     /* four on the floor */
    { bd: ["X..5..6...X.....", "X......5X.5.....", "X.X....5..X..3.."], back: [SD, SD, CP], hats: ["eight", "eight", "most"], open: "......2.......6.", openAt: .6, more: { [RS]: ".......2.2.....2", [LT]: "..............2.", [CB]: "" }, ac: ["....X.......X...", "X...X...X...X..."] },     /* the backbeat */
    { bd: ["X.....X...X.....", "X..X..X...X..3..", "X.....5..X.5...."], back: [SD, CP, SD], hats: ["most", "eight", "most"], open: "..............4.", openAt: .4, more: { [CB]: "..3..5..3..5..3.", [RS]: "...3......3...3.", [LT]: "............444." }, ac: ["X.....X.....X...", "X...X...X...X..."] },     /* electro */
    { bd: ["X...X...X...X...", "X.......X..5....", "X..X....X..X...."], back: [CP, RS, CP], hats: ["off", "few", "eight"], open: "..2.......2.....", openAt: .4, more: { [LT]: "..6..6....6..5..", [RS]: "X..6..5...6.5...", [CB]: "5.3.....5.3....." }, ac: ["X.......X.......", "X..X..X...X.X..."] },     /* toms and wood */
    { bd: ["X.........5.....", "X..3......X..2..", "X.X.......5....."], back: null, hats: ["most", "few", "eight"], open: "......3.......3.", openAt: .5, more: { [SD]: "........X.....1.", [CP]: "........5.......", [RS]: "...2..3....2..3." }, ac: ["X.......X.......", "........X......."] }];     /* half the pace */
  function beat(r) {
    const s = STYLES[Math.floor(Math.min(r(), .999) * 5.6) % 5], p = new Array(9).fill(0), both = r() < .25;
    p[BD] = sow(r, from(r, s.bd)); if (s.back) { const w = from(r, s.back); p[w] |= 0x1010; if (both) p[w === CP ? SD : CP] |= 0x1010; }
    p[CH] = sow(r, HATS[from(r, s.hats)]); if (r() < s.openAt) p[OH] = sow(r, s.open);
    for (const k in s.more) if (s.more[k] && (s.back === null || r() < .55)) p[k] |= sow(r, s.more[k]);
    p[CH] &= ~p[OH]; p[AC] = sow(r, from(r, s.ac)); return p;
  }
  /* a few steps of it otherwise: the first bass drum and the backbeat stay */
  function varyBeat(p, r) {
    const q = p.slice(), used = [CH, OH, RS, CB, LT, BD, SD].filter(k => p[k] || k === CH || k === OH), done = new Set();
    for (let n = 2 + Math.floor(r() * 2), t = 0; n && t < 60; t++) {
      const k = from(r, used), i = r() < .5 ? 12 + Math.floor(r() * 4) : Math.floor(r() * 16), bit = 1 << i;
      if (done.has(k * 16 + i) || (k === BD && i === 0) || (k === SD && (i & 7) === 4) || ((k === BD || k === SD) && !(i & 1) && r() < .5)) continue;
      done.add(k * 16 + i); q[k] ^= bit; if (k === OH && q[OH] & bit && q[CH] & bit && !done.has(CH * 16 + i)) { q[CH] ^= bit; done.add(CH * 16 + i); }
      n = Math.max(0, n - 1 - (done.size > 5));
    }
    return q;
  }

  /* ---- the sequence */
  const SCALES = { "Minor": [0, 2, 3, 5, 7, 8, 10], "Major": [0, 2, 4, 5, 7, 9, 11], "Minor blues": [0, 3, 5, 6, 7, 10], "Minor, 5 notes": [0, 3, 5, 7, 10], "Major, 5 notes": [0, 2, 4, 7, 9], "Dorian": [0, 2, 3, 5, 7, 9, 10], "Phrygian": [0, 1, 3, 5, 7, 8, 10], "Mixolydian": [0, 2, 4, 5, 7, 9, 10], "Harmonic minor": [0, 2, 3, 5, 7, 8, 11] };
  const KEYS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
  /* at: where the key note is (it goes down an octave from G on); min, max: how many notes; on: how likely a step has one; hold: how likely a note goes on over the
     next step; low, high: how far from the key note, in octaves; same: how often the note stays where it is */
  const KIND = {
    "Bass": { at: 36, min: 3, max: 14, on: [9, 2, 6, 4, 7, 2, 7, 4, 8, 2, 6, 4, 7, 2, 7, 5], mix: 5, hold: .35, low: 0, high: 1, same: .45 },
    "Arpeggio": { at: 48, min: 6, max: 16, on: [9, 3, 7, 3, 7, 3, 7, 3, 8, 3, 7, 3, 7, 3, 7, 3], mix: 3, hold: .12, low: 0, high: 2, same: 0 },
    "Melody": { at: 60, min: 3, max: 12, on: [9, 1, 5, 3, 7, 2, 6, 3, 8, 1, 5, 4, 6, 2, 6, 3], mix: 5, hold: .65, low: -.5, high: 1.2, same: .1 },
    "Acid": { at: 36, min: 6, max: 16, on: [9, 5, 5, 6, 6, 5, 6, 6, 7, 5, 5, 6, 6, 5, 6, 6], mix: 8, hold: .3, low: 0, high: 2, same: .3 },
    "Slow pads": { at: 48, min: 1, max: 5, on: [9, 0, 2, 0, 5, 0, 3, 0, 8, 0, 3, 0, 5, 0, 3, 0], mix: 3, hold: 1, low: -.3, high: 1.2, same: 0 } };
  const KINDS = Object.keys(KIND);
  function tones(o) {                               /* the scale's notes by number: 0 the key note, up and down; and which of them are the chord's */
    const S = SCALES[o.scale] || SCALES.Minor, n = S.length, at = (KIND[o.kind] || KIND.Bass).at + o.key - (o.key > 6 ? 12 : 0), near = t => S.reduce((b, x, i) => Math.abs(x - t) < Math.abs(S[b] - t) ? i : b, 0);
    const chord = [0, near(S.includes(3) ? 3 : 4), near(7)], note = d => at + 12 * Math.floor(d / n) + S[(d % n + n) % n], inChord = d => chord.includes((d % n + n) % n);
    return { n, note, chord, inChord, toChord: d => { for (let k = 0; ; k++) { if (inChord(d - k)) return d - k; if (inChord(d + k)) return d + k; } } };
  }
  function seq(o, r) {
    const K = KIND[o.kind] || KIND.Bass, T = tones(o), few = o.notes / 100, far = o.leaps / 100, odd = o.odd / 100, out = new Array(16).fill(REST);
    const R = Array.from({ length: 16 }, () => Array.from({ length: 8 }, r)), way = r(), again = r();     /* the dice for every step first: a slider then changes only what is its own */
    const rank = R.map((d, i) => [K.on[i] + d[0] * (K.mix * (.4 + 1.2 * odd)) + (i ? 0 : 99), i]).sort((a, b) => b[0] - a[0]), hits = new Set(rank.slice(0, Math.round(K.min + (K.max - K.min) * few)).map(a => a[1]));
    const lo = Math.round(K.low * T.n * (.4 + .6 * far)), hi = Math.max(lo + 2, Math.round(K.high * T.n * (.35 + .65 * far))), had = []; let d = 0, k = 0;
    const ladder = []; for (let i = lo; i <= hi; i++) if (T.inChord(i)) ladder.push(i); if (ladder.length < 3) ladder.push(T.toChord(hi + 1));
    for (let i = 0; i < 16; i++) {
      if (!hits.has(i)) { if (i && out[i - 1] !== REST && R[i][1] < K.hold) out[i] = TIE; continue; }
      const q = R[i];
      if (o.kind === "Arpeggio") {                  /* up, down, or there and back; Leaps: over the next one */
        const L = ladder.length, per = 2 * L - 2, s = k * (far > .66 && L > 3 ? 2 : 1), u = way < .4 ? s % L : way < .6 ? L - 1 - s % L : (s % per < L ? s % per : per - s % per); d = ladder[u]; if (q[2] < odd * .45) d += q[3] < .5 ? 1 : -1; k++;
      } else if (!i) d = 0;
      else if (had[i - 8] !== undefined && again > odd * .8 && q[4] > .15 + odd * .5) d = had[i - 8];     /* the second half says what the first did */
      else if (q[2] >= K.same * (1 - far * .4)) {
        const step = 1 + Math.floor(q[3] * q[3] * (1 + far * 1.4 * T.n)), up = q[5] < .5 + (d <= lo ? .5 : d >= hi ? -.5 : d > (lo + hi) / 2 ? -.12 : .12); d += up ? step : -step;
        if (far > .5 && q[6] < (far - .5) * .7) d = d > T.n / 2 ? d - T.n : d + T.n;                       /* an octave */
        if (q[7] > .15 + odd * .8) { const c = T.toChord(d); d = c; }
      }
      d = Math.max(lo, Math.min(hi, d)); had[i] = d; out[i] = T.note(d);
    }
    return out;
  }
  const inScale = o => { const S = SCALES[o.scale] || SCALES.Minor; return n => S.includes(((n - o.key) % 12 + 12) % 12); };
  /* two or three steps of it otherwise: another note near, one more, one less */
  function varySeq(a, o, r) {
    const q = a.slice(), ok = inScale(o), notes = () => q.map((n, i) => n < 128 ? i : -1).filter(i => i >= 0), done = new Set(), T = tones(o);
    for (let n = 2 + Math.floor(r() * 2), t = 0; n && t < 80; t++) {
      const w = r(), on = notes(), i = r() < .6 ? from(r, on.length ? on : [0]) : Math.floor(r() * 16); if (done.has(i)) continue;
      if (q[i] < 128 && w < .7) { const l = []; for (let k = -7; k <= 7; k++) if (k && ok(q[i] + k)) l.push(q[i] + k); if (r() < .2) l.push(q[i] + 12, q[i] - 12); const m = from(r, l.filter(m => m >= 28 && m <= 92 && ok(m))); if (m === undefined || m === q[i]) continue; q[i] = m; }
      else if (q[i] >= TIE && i !== 1 && w < .5) { const b = on.filter(k => k < i).pop(); q[i] = b === undefined || !ok(q[b]) ? T.note(0) : q[b]; }
      else if (q[i] < 128 && w >= .85 && i && on.length > 3) { q[i] = REST; for (let k = i + 1; k < 16 && q[k] === TIE; k++) q[k] = REST; }
      else continue;
      done.add(i); n--;
    }
    return q;
  }
  /* one step set by hand: a note there, or none. What was tied to a note that goes, goes too */
  function put(a, i, n) { const q = a.slice(); q[i] = n; if (n === REST) for (let k = i + 1; k < 16 && q[k] === TIE; k++) q[k] = REST; return q; }

  /* ---- as bytes */
  const N = 201, pack = r => Uint8Array.from([...r.pat.flat().flatMap(x => [x & 255, x >> 8]), r.len, ...r.a, ...r.b, ...r.kit]);
  function unpack(b) {                              /* null: not a rhythm */
    if (!b || b.length !== N) return null; const v = Array.from(b), bad = (l, f) => l.some(x => !f(x)), step = x => x < 128 || x >= TIE;
    const r = { pat: Array.from({ length: 8 }, (_, p) => Array.from({ length: 9 }, (_, k) => v[p * 18 + k * 2] | v[p * 18 + k * 2 + 1] << 8)), len: v[144], a: v.slice(145, 161), b: v.slice(161, 177), kit: v.slice(177) };
    return r.len > 15 || bad(r.a, step) || bad(r.b, step) || bad(r.kit.slice(1), x => x < 128) ? null : r;
  }
  return { REST, TIE, N, ROWS, KINDS, KEYS, SCALES, factory, first: unpack(FIRST), rng, beat, varyBeat, seq, varySeq, put, inScale, pack, unpack };
})();
