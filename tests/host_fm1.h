/* SPDX-License-Identifier: GPL-3.0-only */
/* URANUS 16 tests: the FM-1 that host.c runs the module on: screen, flash, MIDI out, audio to a WAV. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#define JP_BATT_FAKE
#ifndef JP_MODULE                               /* tests/same.c is built with 1.0.3's as well */
#define JP_MODULE "../modules/uranus88/uranus88.c"
#endif
#include JP_MODULE
#include "old80.h"

typedef struct { uint8_t h, pad, first, last; const uint8_t *adv, *bw; const uint16_t *off; const uint8_t *data; } felucca_font_t;
#include "felucca_font.h"
static const char *has(const char *name, const char *w)   /* strstr in a 12-letter name (no 0 after it) */
{ static char b[13]; memcpy(b, name, 12); b[12] = 0; return strstr(b, w); }

static uint16_t fb[240 * 240], cv[240 * 96];
static int cvw, cvh;
static uint32_t now_ms, c1_mode;

static uint32_t f_ms(void) { return now_ms; }
static uint32_t f_ticks(void) { return 0; }
static void f_log(const char *s) { fprintf(stderr, "log: %s\n", s); }
static void f_log_u32(const char *s, uint32_t v) { fprintf(stderr, "log: %s %x\n", s, v); }
static void f_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    for (int32_t j = y; j < y + h; j++) for (int32_t i = x; i < x + w; i++)
        if (i >= 0 && i < 240 && j >= 0 && j < 240) fb[j * 240 + i] = c;
}
static void cv_pset(int32_t x, int32_t y, uint16_t c) { if (x >= 0 && y >= 0 && x < cvw && y < cvh) cv[y * cvw + x] = c; }
static uint32_t glyph(const felucca_font_t *f, uint32_t ch)
{
    if (ch >= 'a' && ch <= 'z' && f->last < 'a') ch -= 32u;
    if (ch < f->first || ch > f->last) ch = '?';
    return ch - f->first;
}
static int32_t f_cv_text_f(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), w = f->bw[gi], bpr = (w + 7u) / 8u;
        const uint8_t *gd = f->data + f->off[gi];
        for (uint32_t gy = 0; gy < f->h; gy++) for (uint32_t gx = 0; gx < w; gx++)
            if (gd[gy * bpr + gx / 8u] >> (7u - (gx & 7u)) & 1u) cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, c);
        x += f->adv[gi];
    }
    return x;
}
static void f_cv_begin(int32_t w, int32_t h, uint16_t bg)
{
    if (w * h > 240 * 96) { fprintf(stderr, "canvas too big %dx%d\n", w, h); exit(1); }
    cvw = w; cvh = h;
    for (int i = 0; i < w * h; i++) cv[i] = bg;
}
static void f_cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{ for (int32_t j = y; j < y + h; j++) for (int32_t i = x; i < x + w; i++) cv_pset(i, j, c); }
static void f_cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) { cv_pset(x0, y0, c); if (x0 == x1 && y0 == y1) break; int32_t e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
static int bad_text;                            /* text with a character outside the font (it shows as ?) */
static void check_text(const char *s) { for (; *s; s++) if ((uint8_t)*s < 32u || (uint8_t)*s > 126u) bad_text++; }
static void f_cv_text(int32_t x, int32_t y, uint32_t big, const char *s, uint16_t fg) { check_text(s); f_cv_text_f(x, y, big ? &FONT_L : &FONT_S, s, fg); }
static void f_cv_blit(int32_t x, int32_t y)
{ for (int j = 0; j < cvh; j++) for (int i = 0; i < cvw; i++) if (x + i < 240 && y + j < 240) fb[(y + j) * 240 + x + i] = cv[j * cvw + i]; }
static int32_t f_text_w(uint32_t big, const char *s)
{ const felucca_font_t *f = big ? &FONT_L : &FONT_S; int32_t w = 0; for (; *s; s++) w += f->adv[glyph(f, (uint8_t)*s)]; return w; }
static void f_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t center)
{
    const felucca_font_t *f = big ? &FONT_L : &FONT_S;
    int32_t tw = f_text_w(big, s);
    f_cv_begin(w, f->h, 0);
    f_cv_text(center ? (w - tw) / 2 : 0, 0, big, s, fg);
    f_cv_blit(x, y);
}
static uint8_t ledstate[64];
static void f_led(uint32_t id, uint32_t on) { if (id < 64) ledstate[id] = (uint8_t)on; }
static uint32_t f_rand(void) { return (uint32_t)rand(); }
static uint8_t ld_buf[240]; static int32_t ld_len = -1;   /* a stored settings record, for the migration test */
static int f_load(void *p, uint32_t n) { if ((int32_t)n != ld_len || n > sizeof ld_buf) return -1; memcpy(p, ld_buf, n); return 0; }
static int saves;                               /* how many settings writes */
static int sv_keep;                             /* 1: what is saved is what is loaded at the next start */
static void f_save(const void *p, uint32_t n) { if (sv_keep && n <= sizeof ld_buf) { memcpy(ld_buf, p, n); ld_len = (int32_t)n; } saves++; fprintf(stderr, "settings saved (%u B)\n", n); }
static uint32_t out_st, out_d1, out_d2, out_n;  /* the last message the module sent */
static uint8_t out_log[4096][2]; static uint32_t out_ln;     /* the CCs, all of them */
static void f_midi_send(uint32_t a, uint32_t b, uint32_t c) { out_st = a; out_d1 = b; out_d2 = c; out_n++; if (out_ln < 4096u) { out_log[out_ln][0] = (uint8_t)b; out_log[out_ln++][1] = (uint8_t)c; } }
static uint32_t f_master(void) { return 4096; }
#include "old_list.h"                           /* the 171 sounds of the list before, for the migration test */
static uint32_t pn(const char *name)             /* a factory sound by name */
{
    for (uint32_t i = 0; i < JP_FACTORY; i++) if (!strncmp(FACTORY[i].name, name, sizeof FACTORY[i].name)) return i;
    fprintf(stderr, "no sound %s\n", name); exit(2);
}
/* the flash banks: the module's first (idx 0) and its more (idx 1..), as fm1-dock keeps them */
static uint8_t fbank[4][HB_BANK_MAX];
static int32_t fbank_len[4] = {-1, -1, -1, -1}, fbank_writes[4];
static int f_bank_load(void *p, uint32_t n)
{ if (fbank_len[0] != (int32_t)n) return -1; memcpy(p, fbank[0], n); return 0; }
static int32_t fbank_room = 99, fbank_cut = -1; /* places left for new banks; the power goes at this write (counted down), in its middle: +1000 */
static int bank_in(uint32_t i, const void *p, uint32_t n)
{
    if (i > 3 || n > HB_BANK_MAX) return -1;
    if (fbank_len[i] == (int32_t)n && !memcmp(fbank[i], p, n)) return 0;    /* as fm1-dock: the same bytes are not written */
    if (fbank_cut == 0 || fbank_cut == 1000) { if (fbank_cut) fbank_len[i] = -1; fbank_cut = -2; }   /* (its middle: the bank is erased and has no header yet) */
    if (fbank_cut == -2) return -1;             /* off: nothing more is written */
    if (fbank_cut > 0) fbank_cut--;
    if (fbank_len[i] < 0) { if (fbank_room <= 0) return -1; fbank_room--; }
    memcpy(fbank[i], p, n); fbank_len[i] = (int32_t)n; fbank_writes[i]++;
    return 0;
}
static uint32_t f_bank_free(void) { return (uint32_t)fbank_room; }
static int f_bank_save(const void *p, uint32_t n) { return bank_in(0, p, n); }
static int f_bank_load_n(uint32_t i, void *p, uint32_t n)
{
    if (i < 1 || i > 3 || fbank_len[i] < 0) return -1;
    if (!n) return fbank_len[i];
    if ((int32_t)n > fbank_len[i]) n = (uint32_t)fbank_len[i];
    memcpy(p, fbank[i], n);
    return (int)n;
}
static int f_bank_save_n(uint32_t i, const void *p, uint32_t n) { return i ? bank_in(i, p, n) : -1; }
static int f_c1_run(void (*fn)(uint32_t), uint32_t arg) { if (!c1_mode) return 0; fn(arg); return 1; }
static int f_c1_wait(void) { return 0; }

static hb_host_t HOST = {
    .abi = HB_ABI, .size = sizeof(hb_host_t), .ms = f_ms, .ticks = f_ticks, .log = f_log, .log_u32 = f_log_u32,
    .fill = f_fill, .text = f_text, .cv_begin = f_cv_begin, .cv_rect = f_cv_rect, .cv_line = f_cv_line,
    .cv_pixel = cv_pset, .cv_text = f_cv_text, .cv_blit = f_cv_blit, .led = f_led, .rand = f_rand, .load = f_load,
    .save = f_save, .midi_send = f_midi_send, .master = f_master, .text_w = f_text_w, .bank_load = f_bank_load,
    .bank_save = f_bank_save, .c1_run = f_c1_run, .c1_wait = f_c1_wait,
    .bank_load_n = f_bank_load_n, .bank_save_n = f_bank_save_n, .bank_free = f_bank_free,
};

/* A start. Most tests are about the sounds that 1.1 had, in the slots it had them: where nothing was ever saved they get that list (the new one: host.c list) */
static int start(void)
{
    int r = hb_module.init(&HOST);
#ifdef JP_LIST_1_2
    if (list_new && !lib_have) {
        library_defaults(0); defaults(); cur = 0; settings_load(); patch_load(cur); settings_due = 0; settings_build(&set_last);
    }
#endif
    return r;
}

/* ---- audio out */
static int16_t *wav; static size_t wav_n, wav_cap;
static float peak;
static void block(void)
{
    int32_t out[512];
    memset(out, 0, sizeof out);
    hb_module.render(out, 256);
    if (wav_n + 512 > wav_cap) { wav_cap = (wav_cap + 512) * 2; wav = realloc(wav, wav_cap * 2); }
    for (int i = 0; i < 512; i++) {
        int32_t v = out[i]; if (v > 32767) v = 32767; if (v < -32767) v = -32767;
        if (abs(v) > peak) peak = (float)abs(v);
        wav[wav_n++] = (int16_t)v;
    }
    now_ms += 6;
}
static void run_ms(uint32_t ms) { for (uint32_t t = 0; t < ms; t += 6) block(); }
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: "); } else printf("ok:   "); printf(__VA_ARGS__); printf("\n"); } while (0)
static void clock_ticks(int n, double bpm)     /* MIDI clock in, on the audio's own time (ms advance with it) */
{
    double per = 44100.0 * 60.0 / bpm / 24.0, next = 0.0, frames = 0.0;
    while (n > 0) {
        while (frames >= next && n > 0) { hb_module.midi(0xF8, 0, 0); next += per; n--; }
        block(); frames += 256.0;
    }
}
static void wav_write(const char *path)
{
    FILE *f = fopen(path, "wb");
    uint32_t d = (uint32_t)wav_n * 2, x;
    fwrite("RIFF", 1, 4, f); x = 36 + d; fwrite(&x, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    x = 16; fwrite(&x, 4, 1, f); uint16_t s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    x = 44100; fwrite(&x, 4, 1, f); x = 44100 * 4; fwrite(&x, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&d, 4, 1, f); fwrite(wav, 2, wav_n, f); fclose(f);
    wav_n = 0;
}
static void on(int n, int v) { hb_module.midi(0x90, (uint32_t)n, (uint32_t)v); }
static void off(int n) { hb_module.midi(0x80, (uint32_t)n, 0); }

static void ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6 240 240 255\n");
    for (int i = 0; i < 240 * 240; i++) {
        uint16_t c = fb[i];
        uint8_t rgb[3] = {(uint8_t)((c >> 11) << 3), (uint8_t)(((c >> 5) & 63) << 2), (uint8_t)((c & 31) << 3)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void phrase(int idx)
{
    const char *nm = FACTORY[idx].name;
    int bass = has(nm, "BASS") || has(nm, "ACID");
    int lead = has(nm, "LEAD") || has(nm, "FLUTE") || has(nm, "ZAP") || has(nm, "TOM");
    if (bass) {
        static const int N[8] = {48, 48, 60, 48, 51, 53, 55, 58};
        for (int i = 0; i < 8; i++) { on(N[i], 70 + 7 * (i & 3)); run_ms(i == 7 ? 600 : 170); off(N[i]); run_ms(70); }
        run_ms(900);
    } else if (lead) {
        static const int N[6] = {67, 70, 72, 74, 72, 79};
        for (int i = 0; i < 6; i++) { on(N[i], 100); run_ms(i == 5 ? 1400 : 300); if (i < 5) on(N[i + 1], 100), off(N[i]), i++, run_ms(300); off(N[i]); }
        run_ms(1200);
    } else {
        int c[4] = {57, 60, 64, 67}, c2[4] = {53, 57, 60, 64};
        for (int i = 0; i < 4; i++) on(c[i], 96);
        run_ms(1800);
        for (int i = 0; i < 4; i++) off(c[i]);
        for (int i = 0; i < 4; i++) on(c2[i], 96);
        run_ms(1800);
        for (int i = 0; i < 4; i++) off(c2[i]);
        run_ms(2200);
    }
}


typedef struct { uint32_t magic; uint8_t g[25], seq[16], seq2[16], cur, octave, page, pad; uint16_t pat[8][9]; uint8_t dk[3][8]; } jp_settings_prev_t;
typedef struct { uint32_t magic; uint8_t g[28], seq[16], seq2[16], cur, octave, page, pad; uint16_t pat[8][9]; uint8_t dk[3][8]; } jp_settings_80_t;
typedef struct { uint32_t magic; uint8_t g[30], seq[16], seq2[16], cur, octave, page, pad; uint16_t pat[8][9]; uint8_t dk[3][8]; } jp_settings_lc_t;
