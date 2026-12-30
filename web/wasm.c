/* SPDX-License-Identifier: GPL-3.0-only */
/* URANUS 16 in a browser: the module's own code (uranus88.c, unchanged) on a stand-in for fm1-dock's host,
 * compiled to WebAssembly (web/build.sh). The page calls the exports below. */
#define JP_NO_SPLASH                             /* the page has its own start */
#include "../modules/uranus88/uranus88.c"

typedef struct { uint8_t h, pad, first, last; const uint8_t *adv, *bw; const uint16_t *off; const uint8_t *data; uint8_t x2; } felucca_font_t;
#include "felucca_font.h"
#ifndef FONT_PAD                                 /* the big font as gfx.c has it: FONT_S doubled */
static const felucca_font_t FONT_L = { 32, 4, 32, 95, FONT_S_ADV, FONT_S_BW, FONT_S_OFF, FONT_S_DATA, 1 };
#endif

#define EXPORT __attribute__((visibility("default")))

void *memcpy(void *d, const void *s, unsigned long n) { uint8_t *a = d; const uint8_t *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { uint8_t *a = d; while (n--) *a++ = (uint8_t)c; return d; }

static uint16_t fb[240 * 240], cv[240 * 96];
static int32_t cvw, cvh;
static uint32_t now_ms, frames, seed = 12345u;
static uint8_t ledv[64];
static float fout[2 * 1024];
static int32_t iout[2 * 1024];
static uint8_t store_set[256], store_bank[sizeof libbank + 16], store_bank1[sizeof libbank + 16];
static uint32_t store_set_n, store_bank_n, store_bank1_n, dirty = 1, saves;   /* dirty: the screen was drawn on */

static uint32_t f_ms(void) { return now_ms; }
static uint32_t f_ticks(void) { return 0; }
static void f_log(const char *s) { (void)s; }
static void f_log_u32(const char *s, uint32_t v) { (void)s; (void)v; }
static void f_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    dirty = 1;
    int32_t i, j;
    for (j = y; j < y + h; j++) for (i = x; i < x + w; i++)
        if (i >= 0 && i < 240 && j >= 0 && j < 240) fb[j * 240 + i] = c;
}
static void pset(int32_t x, int32_t y, uint16_t c) { if (x >= 0 && y >= 0 && x < cvw && y < cvh) cv[y * cvw + x] = c; }
static uint32_t glyph(const felucca_font_t *f, uint32_t ch)
{
    if (ch >= 'a' && ch <= 'z' && f->last < 'a') ch -= 32u;
    if (ch < f->first || ch > f->last) ch = '?';
    return ch - f->first;
}
static void f_cv_text(int32_t x, int32_t y, uint32_t big, const char *s, uint16_t c)
{
    const felucca_font_t *f = big ? &FONT_L : &FONT_S;
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), w = f->bw[gi], bpr = (w + 7u) / 8u, k = f->x2, gx, gy, u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++) for (gx = 0; gx < w << k; gx++)
            if (u = gx >> k, gd[(gy >> k) * bpr + u / 8u] >> (7u - (u & 7u)) & 1u) pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, c);
        x += f->adv[gi] << k;
    }
}
static void f_cv_begin(int32_t w, int32_t h, uint16_t bg)
{
    int32_t i;
    if (w > 240) w = 240;
    if (w * h > 240 * 96) h = 240 * 96 / w;
    cvw = w; cvh = h;
    for (i = 0; i < w * h; i++) cv[i] = bg;
}
static void f_cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{ int32_t i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) pset(i, j, c); }
static void f_cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int32_t e = dx + dy, guard = 2000;
    while (guard--) {
        int32_t e2 = 2 * e;
        pset(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void f_cv_blit(int32_t x, int32_t y)
{ int32_t i, j; dirty = 1; for (j = 0; j < cvh; j++) for (i = 0; i < cvw; i++) if (x + i < 240 && y + j < 240) fb[(y + j) * 240 + x + i] = cv[j * cvw + i]; }
static int32_t f_text_w(uint32_t big, const char *s)
{ const felucca_font_t *f = big ? &FONT_L : &FONT_S; int32_t w = 0; for (; *s; s++) w += f->adv[glyph(f, (uint8_t)*s)] << f->x2; return w; }
static void f_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t center)
{
    int32_t tw = f_text_w(big, s);
    f_cv_begin(w, big ? 32 : 16, 0);
    f_cv_text(center ? (w - tw) / 2 : 0, 0, big, s, fg);
    f_cv_blit(x, y);
}
static void f_led(uint32_t id, uint32_t on) { if (id < 64u) ledv[id] = (uint8_t)on; }
static uint32_t f_rand(void) { seed = seed * 1103515245u + 12345u; return seed >> 8; }
static int f_load(void *p, uint32_t n)
{
    if (!store_set_n || store_set_n != n) return -1;
    memcpy(p, store_set, n);
    return 0;
}
static void f_save(const void *p, uint32_t n) { if (n <= sizeof store_set) { memcpy(store_set, p, n); store_set_n = n; saves++; } }
static void f_midi_send(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }
static uint32_t f_master(void) { return 4096; }
static int f_bank_load(void *p, uint32_t n)
{
    if (!store_bank_n || store_bank_n != n) return -1;
    memcpy(p, store_bank, n);
    return 0;
}
static int f_bank_save(const void *p, uint32_t n)
{
    if (n > sizeof store_bank) return -1;
    memcpy(store_bank, p, n);
    store_bank_n = n; saves++;
    return 0;
}
static int f_bank_load_n(uint32_t i, void *p, uint32_t n)
{ if (i != 1u || !store_bank1_n || store_bank1_n != n) return -1; memcpy(p, store_bank1, n); return (int)n; }
static int f_bank_save_n(uint32_t i, const void *p, uint32_t n)
{ if (i != 1u || n > sizeof store_bank1) return -1; memcpy(store_bank1, p, n); store_bank1_n = n; saves++; return 0; }
static int f_c1_run(void (*fn)(uint32_t), uint32_t arg) { fn(arg); return 1; }
static int f_c1_wait(void) { return 0; }

static hb_host_t HOST;

EXPORT uint8_t *jp_store(uint32_t which) { return which == 2u ? store_bank1 : which ? store_bank : store_set; }
EXPORT uint32_t jp_store_n(uint32_t which) { return which == 2u ? store_bank1_n : which ? store_bank_n : store_set_n; }
EXPORT void jp_store_set_n(uint32_t which, uint32_t n) { if (which == 2u) store_bank1_n = n; else if (which) store_bank_n = n; else store_set_n = n; }

EXPORT void jp_init(void)
{
    HOST.abi = HB_ABI; HOST.size = sizeof(hb_host_t);
    HOST.ms = f_ms; HOST.ticks = f_ticks; HOST.log = f_log; HOST.log_u32 = f_log_u32;
    HOST.fill = f_fill; HOST.text = f_text; HOST.cv_begin = f_cv_begin; HOST.cv_rect = f_cv_rect;
    HOST.cv_line = f_cv_line; HOST.cv_pixel = pset; HOST.cv_text = f_cv_text; HOST.cv_blit = f_cv_blit;
    HOST.led = f_led; HOST.rand = f_rand; HOST.load = f_load; HOST.save = f_save; HOST.midi_send = f_midi_send;
    HOST.master = f_master; HOST.text_w = f_text_w; HOST.bank_load = f_bank_load; HOST.bank_save = f_bank_save;
    HOST.bank_load_n = f_bank_load_n; HOST.bank_save_n = f_bank_save_n;
    HOST.c1_run = f_c1_run; HOST.c1_wait = f_c1_wait;
    hb_module.init(&HOST);
    hb_module.draw(1);
}
/* the page's three demos, played from here so that they keep time: 1 an arpeggio, 2 a pad, 3 bass and drums. The
 * settings they change come back when they stop. */
static uint8_t demo, demo_g[NG], demo_n, demo_keys[6];
static uint32_t demo_at, demo_step;
static void demo_off(void) { uint32_t i; for (i = 0; i < demo_n; i++) key_push(KE_OFF, demo_keys[i], 0); demo_n = 0; }
static uint8_t demo_sound(const char *name)
{
    uint32_t i, k;
    for (i = 0; i < JP_FACTORY; i++) {
        for (k = 0; k < JP_NAME && lib[i].name[k] == name[k]; k++) if (!name[k]) return (uint8_t)i;
        if (k == JP_NAME) return (uint8_t)i;
    }
    return 0;
}
EXPORT void jp_demo(uint32_t d)
{
    uint32_t i;
    if (demo) {
        demo_off(); jp_seq_play = 0; jp_arp_on = 0;
        for (i = 0; i < NG; i++) jp_g[i] = demo_g[i];
        demo = 0;
    }
    if (!d) return;
    for (i = 0; i < NG; i++) demo_g[i] = jp_g[i];
    demo = (uint8_t)d; demo_step = 0; demo_at = frames; jp_seq_rec = 0; jp_g[G_KEYMODE] = KM_WHOLE;
    jp_g[G_DLYTIME] = 6; jp_g[G_DLYFB] = 70; jp_g[G_DLYMODE] = DL_PONG; jp_g[G_REVTYPE] = RV_HALL; jp_g[G_REVTIME] = 80;
    if (d == 1u) { patch_load(demo_sound("ARP PLUCK")); jp_g[G_TEMPO] = 72; jp_g[G_ARPMODE] = AR_UPDOWN; jp_g[G_ARPRANGE] = 1; jp_g[G_HOLD] = 0; jp_arp_on = 1; page = PG_DELAY; }
    if (d == 2u) { patch_load(demo_sound("SPACE STRING")); page = PG_VCF; }
    if (d == 3u) { patch_load(demo_sound("ITALO BASS")); jp_g[G_TEMPO] = 78; jp_g[G_PLAYMODE] = PM_BOTH; jp_g[G_PATTERN] = 0; jp_seq_play = 1; page = PG_SEQ; }
}
EXPORT uint32_t jp_demo_on(void) { return demo; }
static void demo_tick(void)
{
    static const uint8_t ARP[4][4] = {{57, 60, 64, 67}, {53, 57, 60, 64}, {48, 55, 60, 64}, {55, 59, 62, 69}};
    static const uint8_t PAD[4][5] = {{45, 57, 64, 67, 72}, {41, 57, 60, 64, 72}, {48, 55, 64, 67, 71}, {43, 55, 62, 66, 71}};
    uint32_t i;
    if (!demo || demo == 3u || (int32_t)(frames - demo_at) < 0) return;
    demo_off();
    demo_n = demo == 1u ? 4u : 5u;
    for (i = 0; i < demo_n; i++) { demo_keys[i] = demo == 1u ? ARP[demo_step & 3u][i] : PAD[demo_step & 3u][i]; key_push(KE_ON, demo_keys[i], 92); }
    demo_step++;
    demo_at += demo == 1u ? 94500u : 154350u;   /* one bar at 112 BPM; 3.5 s */
}

EXPORT float *jp_render(uint32_t n)             /* n frames (a multiple of 256, up to 1024), as floats L R */
{
    uint32_t i;
    if (n > 1024u) n = 1024u;
    demo_tick();
    for (i = 0; i < 2u * n; i++) iout[i] = 0;
    for (i = 0; i < n; i += 256u) hb_module.render(iout + 2u * i, 256u);
    for (i = 0; i < 2u * n; i++) fout[i] = (float)iout[i] * (1.0f / 32768.0f);
    frames += n;
    now_ms = (uint32_t)((float)frames * (1000.0f / 44100.0f));
    return fout;
}
EXPORT void jp_tick(uint32_t ms) { if (ms > now_ms) now_ms = ms; }
EXPORT void jp_ui(uint32_t ev, int32_t arg) { hb_module.ui(ev, arg); }
EXPORT void jp_midi(uint32_t st, uint32_t d1, uint32_t d2) { hb_module.midi(st, d1, d2); }
EXPORT void jp_draw(uint32_t full) { hb_module.draw(full); }
EXPORT uint16_t *jp_fb(void) { return fb; }
EXPORT uint8_t *jp_leds(void) { return ledv; }
EXPORT uint32_t jp_cpu_shown(void) { return jp_cpu; }
EXPORT uint32_t jp_dirty(void) { uint32_t d = dirty; dirty = 0; return d; }
EXPORT uint32_t jp_saves(void) { return saves; }
EXPORT uint32_t jp_cur(void) { return cur; }
/* the editor (web/editor.html): a value set, a slot's values, a plain sound's */
EXPORT void jp_set(uint32_t i, uint32_t v) { const jp_knob_t *k = i < NP ? knob_of(i) : 0; if (k) valset(k, (int32_t)v); }
EXPORT const uint8_t *jp_slot(uint32_t i) { return lib[i % JP_PATCHES].p; }
EXPORT const uint8_t *jp_blank(void) { return INIT_PATCH.p; }
EXPORT const char *jp_name(uint32_t i) { return lib[i % JP_PATCHES].name; }   /* up to 12 characters */
EXPORT void jp_sound(uint32_t i) { if (demo) jp_demo(0); save_mode = 0; if (DRUM_PAGE) page = PG_VCO1; patch_load(i); }   /* the keys play again */
