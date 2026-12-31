/* SPDX-License-Identifier: GPL-3.0-only */
/* URANUS 16's screen and its buttons:   build/screen_asan OUTDIR   (every page as a .ppm there, for a look) */
#include "host_fm1.h"

/* where each button leads from each page, as version 1.1 had it: EDIT SEL ENV LFO FX GLO ARP SEQ */
static const int BTN[8] = {HB_BTN_EDIT, HB_BTN_SEL, HB_BTN_ENV, HB_BTN_LFO, HB_BTN_FX, HB_BTN_GLO, HB_BTN_ARP, HB_BTN_SEQ};
static const uint8_t NAV[25][8] = {
    {1, 4, 6, 8, 9, 11, 12, 13}, {22, 4, 6, 8, 9, 11, 12, 13}, {3, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 9, 11, 12, 13},
    {0, 5, 6, 8, 9, 11, 12, 13}, {0, 10, 6, 8, 9, 11, 12, 13}, {0, 4, 7, 8, 9, 11, 12, 13}, {0, 4, 23, 8, 9, 11, 12, 13},
    {0, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 24, 11, 12, 13}, {0, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 9, 14, 12, 13},
    {0, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 9, 11, 12, 15}, {0, 4, 6, 8, 9, 17, 12, 13}, {0, 4, 6, 8, 9, 11, 12, 16},
    {0, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 9, 18, 12, 13}, {0, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 20, 11, 12, 13},
    {0, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 19, 11, 12, 13}, {2, 4, 6, 8, 9, 11, 12, 13}, {0, 4, 6, 8, 9, 11, 12, 13},
    {0, 4, 6, 8, 21, 11, 12, 13}};

static uint16_t was[240 * 240];
static char cut_text[80];                       /* the last text that did not fit in its canvas */
static int cuts;
static char texts[60][40]; static int ntexts;   /* what was written since texts_clear() */
static int left_end, chip_x;
static void t_cv_text(int32_t x, int32_t y, uint32_t big, const char *s, uint16_t fg)
{
    if (x < 0 || y < -3 || x + f_text_w(big, s) > cvw || y + (big ? 32 : 16) > cvh + 3) { cuts++; snprintf(cut_text, sizeof cut_text, "page %d (%s): \"%s\" at %d,%d in %dx%d", page, PAGES[page].title, s, x, y, cvw, cvh); }
    if (cvh == 38 && y == 20) { if (x == 68) left_end = x + f_text_w(big, s); else if (x < chip_x) chip_x = x; }     /* the sound's band, its second row */
    if (ntexts < 60) snprintf(texts[ntexts++], 40, "%s", s);
    f_cv_text(x, y, big, s, fg);
}
static int wrote(const char *s) { for (int i = 0; i < ntexts; i++) if (strstr(texts[i], s)) return 1; return 0; }
static void redraw(void) { ntexts = 0; hb_module.draw(1); }
static int rows_differ(int a, int b) { return memcmp(was + 240 * a, fb + 240 * a, (size_t)(240 * (b - a) * 2)) != 0; }
static void keep(void) { memcpy(was, fb, sizeof was); }
static void press(uint32_t b) { hb_module.ui(HB_EV_BTN_DOWN | b, 0); }

/* a sound and settings where every knob has something to say */
static void base(void)
{
    static const uint8_t P[][2] = {{P_V1WAVE, W1_PULSE}, {P_V1RANGE, 3}, {P_XMOD, 20}, {P_PW, 60}, {P_V2WAVE, W2_PULSE}, {P_V2RANGE, 3}, {P_V2FINE, 64}, {P_SYNC, 0},
        {P_LFOVCO, 60}, {P_ENVVCO, 60}, {P_MODDEST, 1}, {P_PWMSRC, 0}, {P_MIX1, 80}, {P_MIX2, 60}, {P_HPF, 30}, {P_LEVEL, 90}, {P_CUTOFF, 60}, {P_RES, 50}, {P_SLOPE, 0}, {P_ENVMOD, 50},
        {P_VCFENV, 0}, {P_VCFLFO, 40}, {P_KEYFLW, 60}, {P_VCFVEL, 60}, {P_A1, 40}, {P_D1, 60}, {P_S1, 60}, {P_R1, 60}, {P_A2, 40}, {P_D2, 60}, {P_S2, 60}, {P_R2, 60},
        {P_LFORATE, 60}, {P_LFODELAY, 40}, {P_LFOWAVE, 0}, {P_TREM, 60}, {P_CHMODE, 1}, {P_CHDEPTH, 80}, {P_CHRATE, 64}, {P_CHMIX, 80}, {P_VCAVEL, 60}, {P_ENVKF, 60}, {P_PORTA, 60}, {P_ANALOG, 60},
        {P_ASSIGN, AS_CHORD}, {P_VDEPTH, 64}, {P_BEND, 3}, {P_WHEEL, 60}, {P_REVSEND, 80}, {P_DLYSEND, 80}, {P_PW2, 90}, {P_PWM2, 1}, {P_A3, 40}, {P_D3, 60}, {P_S3, 60}, {P_R3, 60},
        {P_FLMODE, 1}, {P_FLRATE, 50}, {P_FLDEPTH, 80}, {P_FLFB, 90}};
    static const uint8_t G[][2] = {{G_ARPMODE, 0}, {G_ARPRANGE, 1}, {G_TEMPO, 80}, {G_HOLD, 0}, {G_SEQLEN, 11}, {G_GATE, 60}, {G_SWING, 40}, {G_SEQKEY, 0}, {G_VOICES, 1}, {G_TUNE, 64}, {G_SPREAD, 60},
        {G_PATTERN, 0}, {G_PLAYMODE, 1}, {G_DRLEVEL, 80}, {G_ACCENT, 60}, {G_DRINST, 0}, {G_KEYMODE, 1}, {G_LOWER, 60}, {G_SPLIT, 60}, {G_LOWOCT, 2}, {G_SCREEN, 7}, {G_BTNLT, 1}, {G_KEYLT, 2}, {G_DIM, 2},
        {G_REVTYPE, 2}, {G_REVTIME, 60}, {G_REVTONE, 60}, {G_LOWC, 60}, {G_LOWCDR, 1}, {G_DLYTIME, 4}, {G_DLYFB, 70}, {G_DLYMODE, 1}};
    patch_load(48);
    for (size_t i = 0; i < sizeof P / 2; i++) jp_p[P[i][0]] = P[i][1];
    for (size_t i = 0; i < sizeof G / 2; i++) jp_g[G[i][0]] = G[i][1];
    jp_nv_now = 12; drums_defaults(); jp_arp_on = 0; jp_seq_play = jp_seq_rec = 0; save_mode = 0; msg = 0;
}

/* what the three red digits say, read off the screen segment by segment: 0..256, -1 for ---, -9 for anything else */
static int red_no(void)
{
    static const char *const SHAPE[12] = {"abcdef", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgedc", "abc", "abcdefg", "abcdfg", "", "g"};
    static const int8_t MID[7][2] = {{7, 1}, {13, 7}, {13, 20}, {7, 26}, {1, 20}, {1, 7}, {7, 14}};      /* a..g */
    int n = 0, seen = 0, dash = 0;
    for (int d = 0; d < 3; d++) {
        char on[8]; int k = 0, w = -1;
        for (int i = 0; i < 7; i++) { uint16_t c = fb[(5 + MID[i][1]) * 240 + 5 + 18 * d + MID[i][0]]; if (c == C_LED) on[k++] = (char)('a' + i); else if (c != C_LEDOFF) return -9; }
        on[k] = 0;
        for (int j = 0; j < 12; j++) { int same = strlen(SHAPE[j]) == (size_t)k; for (int i = 0; i < k; i++) if (!strchr(SHAPE[j], on[i])) same = 0; if (same) w = j; }
        if (w < 0) return -9;
        if (w == 11) { dash++; continue; }
        if (w == 10) { if (seen) return -9; continue; }
        n = n * 10 + w; seen = 1;
    }
    return dash == 3 ? -1 : dash || !seen ? -9 : n;
}

static void fft(float *re, float *im, int n)
{
    for (int i = 1, j = 0; i < n; i++) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
    for (int l = 2; l <= n; l <<= 1) for (int i = 0; i < n; i += l) for (int k = 0; k < l / 2; k++) {
        float a = -2.0f * 3.14159265f * (float)k / (float)l, c = cosf(a), s = sinf(a), *r = re + i + k, *m = im + i + k, x = r[l / 2] * c - m[l / 2] * s, y = r[l / 2] * s + m[l / 2] * c;
        r[l / 2] = *r - x; m[l / 2] = *m - y; *r += x; *m += y;
    }
}
static void bands(double *b)                    /* noise through the sound's filter: dB in a fifth of an octave round each whole octave from 16 Hz */
{
    enum { N = 8192 };
    static float re[N], im[N]; double p[11] = {0}; int cnt[11] = {0};
    run_ms(1500); wav_n = 0; on(60, 100); run_ms(300); size_t a = wav_n; run_ms(7000);
    for (size_t at = a; at + 2 * N < wav_n; at += N) {
        for (int i = 0; i < N; i++) { re[i] = (float)wav[at + 2 * (size_t)i] * (0.5f - 0.5f * cosf(6.2831853f * (float)i / N)); im[i] = 0; }
        fft(re, im, N);
        for (int o = 2; o <= 10; o++) for (int k = (int)(16.0 * pow(2, o - 0.1) * N / 44100); k <= (int)(16.0 * pow(2, o + 0.1) * N / 44100) + 1; k++) if (k < N / 2) { p[o] += re[k] * re[k] + im[k] * im[k]; cnt[o]++; }
    }
    off(60); wav_n = 0;
    for (int o = 2; o <= 10; o++) b[o] = 10 * log10(p[o] / cnt[o] + 1e-9);
}

int main(int argc, char **argv)
{
    char path[512]; int fails = 0;
    if (argc < 2) return 1;
    HOST.cv_text = t_cv_text;
    hb_module.init(&HOST);
#ifdef JP_SPLASH
    splash_on = 0;
#endif

    /* the buttons */
    { int bad = 0, lit = 0, seen = 0; uint32_t at;
      for (int p = 0; p < 25; p++) for (int b = 0; b < 8; b++) { page = (uint8_t)p; press((uint32_t)BTN[b]); if (page != NAV[p][b]) { bad++; printf("page %d button %d: %d, was %d\n", p, b, page, NAV[p][b]); } }
      CHECK(!bad, "every button leads where it did in 1.1");
      jp_arp_on = 0; jp_g[G_BTNLT] = 1;
      for (int p = 0; p < (int)NPAGES; p++) {
          const jp_row_t *r = row_of((uint32_t)p, &at); int n = 0;
          for (size_t i = 0; i < sizeof ROWS / sizeof *ROWS; i++) for (int j = 0; j < ROWS[i].n; j++) n += ROWS[i].pg[j] == p;
          seen += n == 1 && r->pg[at] == p;
          page = (uint8_t)p; hb_module.draw(1); n = 0;
          for (int b = 0; b < 8; b++) n += ledstate[BTN[b]] == (BTN[b] == HB_BTN_ARP ? 2 : 1) && (BTN[b] == r->btn) ? 1 : 0;
          lit += n == 1;
      }
      CHECK(seen == (int)NPAGES, "every page is in one button's row, once (%d)", seen);
      CHECK(lit == (int)NPAGES, "and that button is lit (%d)", lit); }

    /* what is written fits: every label and value */
    { int wide = 0; char b[24];
      for (uint32_t p = 0; p < NPAGES; p++) for (int i = 0; i < 4; i++) {
          const jp_knob_t *k = &PAGES[p].k[i];
          if (f_text_w(0, k->label) > 56) { wide++; printf("label %s: %d\n", k->label, f_text_w(0, k->label)); }
          for (int as = 0; as < (k->kind == K_VDEPTH ? 7 : 1); as++) for (int v = 0; v <= k->max; v++) {
              jp_p[P_ASSIGN] = (uint8_t)as; val_text(k, (uint8_t)v, b);
              if (f_text_w(0, b) > 56) { wide++; printf("%s %s: %d\n", k->label, b, f_text_w(0, b)); }
          }
      }
      CHECK(!wide, "every label and value fits its cell"); }

    /* the bands */
    base(); page = PG_VCF; redraw();
    CHECK(red_no() == 49 && wrote("ARENA BRASS") && wrote("CHORD") == 0 && wrote("SPLIT 61") && wrote("SEL"), "the sound's band and the page's: number, name, SPLIT, the button");
    { int bad = 0; for (uint32_t i = 0; i < JP_PATCHES; i++) { cur = (uint8_t)i; ed_new = 0; hb_module.draw(1); if (red_no() != (int)i + 1) bad++; } CHECK(!bad, "the sound's number on red digits, 1 to %d", (int)JP_PATCHES);
      ed_new = 1; hb_module.draw(1); CHECK(red_no() == -1, "--- for a sound in no slot"); ed_new = 0; base(); page = PG_VCF; }
    jp_g[G_KEYMODE] = 0; keep(); redraw(); CHECK(wrote("CHORD") && !wrote("ARP") && !wrote("SEQ") && !wrote("REC"), "KEY ASSIGN, and no chip when nothing is on");
    keep(); jp_arp_on = 1; ntexts = 0; hb_module.draw(0); CHECK(wrote("ARP") && rows_differ(0, 38) && !rows_differ(39, 61), "ARP on: its chip, and nothing else is drawn");
    jp_arp_on = 0; jp_seq_play = 1; ntexts = 0; hb_module.draw(0); CHECK(wrote("SEQ") && !wrote("ARP"), "SEQ"); jp_seq_play = 0; hb_module.draw(0);
    CHECK(!wrote("CPU"), "no CPU here"); page = PG_GLOBAL; redraw(); CHECK(wrote("CPU"), "CPU on GLOBAL");

    /* REC on any page: the steps are seen as they are keyed in */
    base(); page = PG_VCF; press(HB_BTN_REC); CHECK(page == PG_SEQ, "REC goes to the SEQUENCER"); press(HB_BTN_ENV); now_ms += 60; hb_module.draw(0); CHECK(page == PG_ENV1 && wrote("REC"), "ENV-1 while recording");
    keep(); hb_module.ui(HB_EV_KEY_DOWN | 5, 90); hb_module.ui(HB_EV_KEY_UP | 5, 0); now_ms += 60; hb_module.draw(0); CHECK(rows_differ(63, 143), "a step that is keyed in shows there too");
    keep(); page = PG_SEQ; now_ms += 60; hb_module.draw(0); CHECK(!rows_differ(63, 143), "as on the SEQUENCER page");
    ntexts = 0; hb_module.draw(1); CHECK(wrote("REC 1") && !wrote("REC 2"), "which track is recorded"); press(HB_BTN_REC); keep(); ntexts = 0; hb_module.draw(1); CHECK(jp_seq_rec == 2 && wrote("REC 2") && !wrote("REC 1") && rows_differ(63, 143), "and the other, in the picture too"); press(HB_BTN_REC); CHECK(!jp_seq_rec, "done");
    base(); jp_g[G_KEYMODE] = KM_SPLIT; jp_g[G_LOWER] = 199; jp_seq_rec = 2; jp_arp_on = 1; chip_x = 240; left_end = 0; hb_module.draw(1); printf("     the widest: the text ends at %d, the chips begin at %d\n", left_end, chip_x - 3); CHECK(left_end > 68 && left_end <= chip_x - 3, "SPLIT 200, REC and ARP have room side by side"); jp_seq_rec = 0; jp_arp_on = 0;
    base();

    /* the turned knob is lit, and dark again */
    page = PG_VCF; jp_p[P_SLOPE] = 0; now_ms += 5000; redraw(); keep(); hb_module.ui(HB_EV_ENC | (HB_ENC_KNOB1 + 2), -1); hb_module.draw(0);
    CHECK(rows_differ(146, 212), "a knob that is turned is lit"); now_ms += 1700; hb_module.draw(0); CHECK(!rows_differ(146, 212), "and dark again after 1.6 s");

    /* SAVE says what it would write over */
    press(HB_BTN_SAVE); ntexts = 0; hb_module.draw(0); CHECK(red_no() == 49 && wrote("SAVE OVER") && wrote("ARENA BRASS"), "SAVE: over what");
    hb_module.ui(HB_EV_ENC | HB_ENC_PRESETS, 1); ntexts = 0; hb_module.draw(0); CHECK(red_no() == 50 && wrote("SLOW BRASS"), "PRESETS: another sound's name");
    save_to = 199; ntexts = 0; hb_module.draw(0); CHECK(red_no() == 200 && wrote("SAVE TO") && wrote("EMPTY"), "an empty one");
    press(HB_BTN_HOME); run_ms(1200); hb_module.draw(0); CHECK(!save_mode, "any other button: out of it");

    /* every page: a picture for a look; each knob shows in the picture */
    { static const struct { uint8_t pg, knob, ends; const char *why; } NOT[] = {{PG_SEQ, 0, 0, "TEMPO: how fast the red mark goes"},
          {PG_DRUMS, 1, 1, "PLAY: BOTH and DRUMS play the same drums"}};
      int still = 0;
      for (uint32_t p = 0; p < NPAGES; p++) {
          base(); page = (uint8_t)p; now_ms += 5000; redraw();
          snprintf(path, sizeof path, "%s/p%02u.ppm", argv[1], (unsigned)p); ppm(path);
          for (int i = 0; i < 4; i++) {
              const jp_knob_t *k = &PAGES[p].k[i]; int ends = 0, asked = 0, but = 2;
              for (size_t j = 0; j < sizeof NOT / sizeof *NOT; j++) if (NOT[j].pg == p && NOT[j].knob == i) but = NOT[j].ends;
              if (k->kind == K_NONE) continue;
              for (int e = 0; e < 2; e++) {
                  base(); page = (uint8_t)p; redraw(); keep();
                  if (valget(k) == (e ? k->max : 0)) continue;
                  asked++; valset(k, e ? k->max : 0); now_ms += 100; hb_module.draw(0); ends += rows_differ(63, 143);
              }
              if (ends < (asked < but ? asked : but)) { still++; printf("%s, %s: the picture stays as it was\n", PAGES[p].title, k->label); }
          }
      }
      CHECK(!still, "every knob changes its page's picture"); }

    /* whatever changes, what is drawn piece by piece is what a whole new drawing gives; and random values draw no nonsense */
    { int stale = 0, n = 0; srand(16); base(); redraw(); cuts = 0; bad_text = 0;
      for (int i = 0; i < 6000 && stale < 5; i++) {
          int what = rand() % 20; uint32_t r = (uint32_t)rand();
          if (what < 9) jp_p[r % NP] = (uint8_t)(rand() % (knob_of(r % NP)->max + 1));
          else if (what < 14) { const jp_knob_t *k; do k = &PAGES[(uint32_t)rand() % NPAGES].k[rand() % 4]; while (!k->glob || k->kind == K_NONE || (k->glob == 1 && k->idx == G_DIM)); valset(k, rand() % 4 ? rand() % (k->max + 1) : rand() % 2 ? k->max : 0); }
          else if (what == 14) { patch_load(r); }
          else if (what == 15) jp_pat[r % 8][r / 8 % 9] ^= (uint16_t)(1u << (r / 128 % 16));
          else if (what == 16) { volatile uint8_t *q = r & 1 ? jp_seq : jp_seq2; q[r / 2 % 16] = r / 32 % 4 == 0 ? SEQ_REST : r / 32 % 4 == 1 ? SEQ_TIE : (uint8_t)(r / 128 % 128); }
          else if (what == 17) { if (r % 3 == 0) jp_arp_on ^= 1; else if (r % 3 == 1) jp_seq_play ^= 1; else if (save_mode) save_mode = 0; else { save_mode = 1; save_to = (uint8_t)(r / 3); } }
          else if (what == 18) { if (r & 1) on(40 + (int)(r / 2 % 40), 100); else hb_module.midi(0xB0, 123, 0); run_ms(60); }
          else page = (uint8_t)(r % NPAGES);
          now_ms += 60; hb_module.draw(0); keep(); hb_module.draw(1); n++;
          if (memcmp(was, fb, sizeof was)) { int y = 0; while (!rows_differ(y, y + 1)) y++; stale++; printf("change %d, %d on %s: row %d on is old\n", i, what, PAGES[page].title, y); }
      }
      CHECK(!stale, "after %d changes: drawn in pieces as drawn whole", n);
      CHECK(!cuts, "no text outside its place (%d; %s)", cuts, cut_text);
      CHECK(!bad_text, "no letter the synth lacks (%d)", bad_text); }

    /* a knob spun: the picture may wait, but not for long */
    { base(); jp_seq_play = jp_arp_on = 0; page = PG_VCF; redraw(); keep(); int drawn = 0;
      for (int i = 0; i < 30; i++) { static uint16_t p0[240 * 80]; memcpy(p0, fb + 240 * 63, sizeof p0); now_ms += 5; valset(&PAGES[PG_VCF].k[0], 30 + i); hb_module.draw(0); drawn += memcmp(p0, fb + 240 * 63, sizeof p0) != 0; }
      now_ms += 45; hb_module.draw(0); keep(); hb_module.draw(1);
      CHECK(drawn >= 2 && drawn <= 5 && !rows_differ(0, 240), "a knob spun for 150 ms: %d pictures, the last one right", drawn); }

    { double w = 0; for (double v = 1e-6; v < 1e4; v *= 1.0007) { double e = fabs(pic_log2((float)v) - log2(v)); if (e > w) w = e; } CHECK(w < 0.002, "the pictures' logarithm, within %.4f", w); }
    /* the filter's curve is the filter's */
    { static const int C[4] = {50, 70, 90, 70}, R[4] = {0, 70, 100, 100}, S[4] = {0, 0, 1, 1}; double ref[11], b[11], worst = 0; int seen = 0;
      jp_g[G_REVTYPE] = 0; jp_g[G_LOWC] = 0; jp_g[G_KEYMODE] = 0; jp_g[G_SPREAD] = 0; patch_load(48);
      for (uint32_t i = 0; i < NP; i++) jp_p[i] = i < NS ? 0 : NEW0[i - NS];
      jp_p[P_V2WAVE] = W2_NOISE; jp_p[P_MIX2] = 16; jp_p[P_LEVEL] = 127; jp_p[P_S2] = 127; jp_p[P_ASSIGN] = AS_SOLO; jp_p[P_CUTOFF] = 127;
      bands(ref);
      for (int i = 0; i < 4; i++) {
          jp_p[P_CUTOFF] = (uint8_t)C[i]; jp_p[P_RES] = (uint8_t)R[i]; jp_p[P_SLOPE] = (uint8_t)S[i]; bands(b);
          for (int o = 2; o <= 9; o++) {
              double want = vcf_db((float)o, (float)C[i], (float)R[i], (uint32_t)S[i]) - vcf_db((float)o, 127.0f, 0.0f, 0), got = b[o] - ref[o];
              if (want < -36) continue;
              seen++; if (fabs(want - got) > worst) worst = fabs(want - got);
              if (fabs(want - got) > 3) printf("cutoff %d reso %d, octave %d: drawn %.1f dB, heard %.1f\n", C[i], R[i], o, want, got);
          }
      }
      CHECK(worst < 3 && seen > 15, "the filter's curve is what is heard, within %.1f dB (%d places)", worst, seen); }
    printf("%s\n", fails ? "SCREEN TESTS FAILED" : "screen ok");
    return fails ? 1 : 0;
}
