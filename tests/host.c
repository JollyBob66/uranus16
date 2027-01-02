/* SPDX-License-Identifier: GPL-3.0-only */
/* URANUS 16 on a computer: a stand-in for fm1-dock's host, to render the patches to .wav and the screen to
 * .ppm. cc -O2 -Itests -Imodules/uranus88 tests/host.c -o build/host
 *   build/host wav OUTDIR          every factory patch, a chord or a phrase each
 *   build/host demo FILE.wav       the arpeggiator and the sequencer
 *   build/host screens OUTDIR      the screen on a few pages
 *   build/host bench               render time per block */
#include "host_fm1.h"

int main(int argc, char **argv)
{
    char path[512];
    if (argc < 2) return 1;
    start();
#ifdef JP_SPLASH
    #define NOSPLASH() (splash_on = 0)          /* the tests start at the pages */
#else
    #define NOSPLASH() (void)0
#endif
    NOSPLASH();
    c1_mode = 1;
    if (!strcmp(argv[1], "wav")) {
        for (int i = 0; i < (int)JP_FACTORY; i++) {
            patch_load((uint32_t)i);
            peak = 0;
            phrase(i);
            snprintf(path, sizeof path, "%s/%d%d %.12s.wav", argv[2], i / 8 + 1, i % 8 + 1, FACTORY[i].name);
            for (char *q = path + strlen(argv[2]); *q; q++) if (*q == '/' && q != path + strlen(argv[2])) *q = '-';
            printf("%-14s peak %5.0f (%.1f dBFS)\n", FACTORY[i].name, peak, 20.0 * __builtin_log10(peak / 32767.0 + 1e-9));
            wav_write(path);
        }
    } else if (!strcmp(argv[1], "demo")) {
        patch_load(pn("ARP PLUCK"));                          /* ARP PLUCK */
        jp_arp_on = 1; jp_g[G_ARPMODE] = AR_UPDOWN; jp_g[G_ARPRANGE] = 1; jp_g[G_TEMPO] = 82;
        on(57, 100); on(60, 100); on(64, 100); run_ms(2900); off(57); off(60); off(64);
        on(53, 100); on(57, 100); on(60, 100); run_ms(2900); off(53); off(57); off(60);
        jp_arp_on = 0; run_ms(500);
        patch_load(pn("BASS EIGHT"));                          /* BASS EIGHT, the sequencer, with STRINGS over it later */
        jp_seq_play = 1; run_ms(5700);
        jp_seq_play = 0; run_ms(800);
        wav_write(argv[2]);
    } else if (!strcmp(argv[1], "screens")) {
        static const int PG[6] = {PG_VCO1, PG_DRUMS, PG_KIT, PG_CHORUS, PG_ARP, PG_SEQ};
        patch_load(0);
        for (int i = 0; i < 6; i++) {
            page = (uint8_t)PG[i];
            if (PG[i] == PG_ARP) jp_arp_on = 1;
            if (PG[i] == PG_SEQ) { jp_arp_on = 0; jp_seq_play = 1; run_ms(800); }
            on(60, 100); run_ms(30);
            hb_module.draw(1);
            snprintf(path, sizeof path, "%s/screen_%d.ppm", argv[2], i);
            ppm(path);
            off(60); run_ms(30);
        }
        {   /* the preset number: 1, 47 (edited), 256; and LOWER on KEY MODE */
            static const int PN[3] = {0, 46, 255};
            for (int i = 0; i < 3; i++) {
                patch_load((uint32_t)PN[i]); page = PG_VCO1;
                if (i == 1) edited = 1;
                hb_module.draw(1);
                snprintf(path, sizeof path, "%s/preset_%d.ppm", argv[2], PN[i] + 1);
                ppm(path);
                edited = 0;
            }
        }
        jp_seq_play = 0;
        save_mode = 1; save_to = 40; page = PG_VCO2; hb_module.draw(1);
        snprintf(path, sizeof path, "%s/screen_6.ppm", argv[2]); ppm(path);
    } else if (!strcmp(argv[1], "drums")) {     /* the drum machine: its patterns, two bars each, then with the bass */
        patch_load(pn("BASS EIGHT"));
        jp_g[G_TEMPO] = 80;
        jp_g[G_PLAYMODE] = PM_DRUMS;
        jp_seq_play = 1;
        for (int p = 0; p < 7; p++) {
            if (p == 4) jp_g[G_PLAYMODE] = PM_BOTH;
            jp_g[G_PATTERN] = (uint8_t)p;
            run_ms(4000);
        }
        jp_seq_play = 0; run_ms(1500);
        wav_write(argv[2]);
    } else if (!strcmp(argv[1], "split")) {     /* SPLIT: BASS EIGHT under C4, STRINGS 88 above; then DUAL; then 2 tracks */
        patch_load(pn("SPACE STRING"));
        jp_g[G_KEYMODE] = KM_SPLIT; jp_g[G_LOWER] = (uint8_t)pn("BASS EIGHT"); jp_g[G_SPLIT] = 60; jp_g[G_LOWOCT] = 1;
        hb_module.draw(1);
        for (int r = 0; r < 2; r++) {
            int ch[2][3] = {{64, 67, 72}, {65, 69, 72}}, bs[2] = {57, 53};
            for (int i = 0; i < 3; i++) on(ch[r][i], 90);
            for (int k = 0; k < 4; k++) { on(bs[r], 110); run_ms(220); off(bs[r]); run_ms(230); }
            for (int i = 0; i < 3; i++) off(ch[r][i]);
        }
        run_ms(800);
        jp_g[G_KEYMODE] = KM_DUAL; jp_g[G_LOWER] = (uint8_t)pn("GLASS BELLS"); hb_module.draw(0);   /* strings and bells on each key */
        on(60, 100); on(64, 100); on(67, 100); run_ms(1500); off(60); off(64); off(67); run_ms(1500);
        jp_g[G_KEYMODE] = KM_SPLIT; jp_g[G_LOWER] = (uint8_t)pn("BASS EIGHT"); hb_module.draw(0);
        { uint8_t t2[16] = {45, 45, 57, 45, 45, 57, 45, 55, 41, 41, 53, 41, 43, 43, 55, 43};
          uint8_t t1[16] = {76, SEQ_TIE, SEQ_TIE, SEQ_TIE, 79, SEQ_TIE, 76, SEQ_TIE, 77, SEQ_TIE, SEQ_TIE, SEQ_TIE, 74, SEQ_TIE, 71, SEQ_TIE};
          for (int i = 0; i < 16; i++) { jp_seq[i] = t1[i]; jp_seq2[i] = t2[i]; } }
        jp_g[G_SEQLEN] = 15; jp_g[G_PLAYMODE] = PM_BOTH; jp_g[G_TEMPO] = 80; jp_seq_play = 1;
        page = PG_SEQ; run_ms(4000); hb_module.draw(1); ppm("out/screens/split_seq.ppm");
        page = PG_KEYMODE; hb_module.draw(1); ppm("out/screens/split_key.ppm");
        run_ms(4000); jp_seq_play = 0; run_ms(1500);
        wav_write(argv[2]);
    } else if (!strcmp(argv[1], "chords")) {    /* every factory patch as chords: Am7, Fmaj7, C, G (a mono patch: POLY1) */
        static const int CH[4][4] = {{57, 60, 64, 67}, {53, 57, 60, 64}, {55, 60, 64, 67}, {55, 59, 62, 67}};
        for (int i = 0; i < (int)JP_FACTORY; i++) {
            int sh = 0;
            patch_load((uint32_t)i);
            if (jp_p[P_ASSIGN] >= AS_UNISON) jp_p[P_ASSIGN] = AS_POLY1;
            if (jp_p[P_V1RANGE] <= 2u) sh = 12;        /* 16' and lower: the chords an octave up */
            for (int c = 0; c < 4; c++) {
                for (int k = 0; k < 4; k++) on(CH[c][k] + sh, 92);
                run_ms(c == 3 ? 1300 : 850);
                for (int k = 0; k < 4; k++) off(CH[c][k] + sh);
                if (c < 3) run_ms(20);
            }
            run_ms(1400);
        }
        wav_write(argv[2]);
    } else if (!strcmp(argv[1], "vdepth")) {    /* VOICE DEPTH: POLY off / DUO, SOLO subs, UNISON detune, CHORD types */
        int ch[3] = {57, 60, 64};
        patch_load(pn("ARENA BRASS"));                          /* WARM POLY: off, then DUO half, then full */
        for (int d = 0; d < 3; d++) {
            jp_p[P_VDEPTH] = (uint8_t)(d * 63);
            for (int k = 0; k < 3; k++) on(ch[k], 92);
            run_ms(1400); for (int k = 0; k < 3; k++) off(ch[k]); run_ms(300);
        }
        patch_load(pn("SQUARE LEAD"));                          /* SQUARE LEAD (SOLO): no sub, -1 octave, -2 octaves */
        for (int d = 0; d < 3; d++) {
            jp_p[P_VDEPTH] = (uint8_t)(d * 63 + (d ? 1 : 0));
            on(69, 100); run_ms(500); on(72, 100); off(69); run_ms(500); on(76, 100); off(72); run_ms(600); off(76); run_ms(300);
        }
        patch_load(pn("UNISON LEAD"));                           /* UNISON LEAD: 0, 25, 50 cents */
        for (int d = 0; d < 3; d++) { jp_p[P_VDEPTH] = (uint8_t)(d * 63 + (d == 2)); on(64, 100); run_ms(1000); off(64); run_ms(250); }
        patch_load(pn("ARP PLUCK"));                           /* ARP PLUCK in CHORD: min7 then maj7, one key each */
        jp_p[P_ASSIGN] = AS_CHORD;
        { int nts[4] = {57, 53, 60, 55}, dd[4] = {46, 82, 82, 55};
          for (int i = 0; i < 4; i++) { jp_p[P_VDEPTH] = (uint8_t)dd[i]; on(nts[i], 100); run_ms(600); off(nts[i]); run_ms(200); } }
        page = PG_ASSIGN; hb_module.draw(1); ppm("out/screens/vdepth.ppm");
        run_ms(1500);
        wav_write(argv[2]);
    } else if (!strcmp(argv[1], "newsounds")) { /* newsounds OUT FROM TO: factory sounds FROM..TO (1-based), each in its role */
        int from = argc > 3 ? atoi(argv[3]) - 1 : 0, to = argc > 4 ? atoi(argv[4]) : (int)JP_FACTORY;
        for (int i = from; i < to && i < (int)JP_FACTORY; i++) {
            const jp_patch_t *f = &FACTORY[i];
            patch_load((uint32_t)i); run_ms(30);
            fprintf(stderr, "sound %d %.12s %zu\n", i + 1, f->name, wav_n);
            if (has(f->name, "BASS")) {
                static const int bl[16] = {33, 45, 33, 45, 36, 48, 36, 43, 29, 41, 29, 41, 31, 43, 31, 38};
                for (int k = 0; k < 16; k++) { on(bl[k], 105); run_ms(130); off(bl[k]); run_ms(80); }
            } else if (f->p[P_ASSIGN] == AS_SOLO || f->p[P_ASSIGN] == AS_UNISON) {
                static const int ml[8] = {69, 72, 76, 74, 72, 71, 69, 64}, dl[8] = {300, 300, 600, 300, 300, 300, 700, 600};
                for (int k = 0; k < 8; k++) { on(ml[k], 100); run_ms((uint32_t)dl[k] - 40); off(ml[k]); run_ms(40); }
            } else {
                static const int ch[2][4] = {{57, 60, 64, 67}, {53, 57, 60, 64}};
                int slow = f->p[P_A2] > 60;
                for (int c = 0; c < 2; c++) {
                    for (int k = 0; k < 4; k++) on(ch[c][k], 100);
                    run_ms(slow ? 1700 : 700);
                    for (int k = 0; k < 4; k++) off(ch[c][k]);
                    run_ms(slow ? 300 : 400);
                }
            }
            run_ms(900);
        }
        wav_write(argv[2]);
    } else if (!strcmp(argv[1], "card")) {      /* the Firmware Hub's card: POLY SWEEP on the VCF page, a chord held */
        patch_load(pn("POLY SWEEP")); jp_g[G_VOICES] = VO_16;
        page = PG_VCF;
        for (int k = 0; k < 12; k++) on(48 + k * 2, 100);
        run_ms(400); hb_module.draw(1); run_ms(30); hb_module.draw(0);
        ppm(argv[2]);
    } else if (!strcmp(argv[1], "saves")) {     /* the settings: written only in a pause, only when changed */
        int fails = 0;
        #define IDLE(ms) for (int t_ = 0; t_ < (ms); t_ += 6) { block(); hb_module.draw(0); }
        IDLE(4000); saves = 0;
        hb_module.ui(HB_EV_KEY_DOWN | 7u, 100);  /* a key held ... */
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_OCT_UP, 0);
        IDLE(8000);
        CHECK(saves == 0, "a key held 8 s after OCT+: no write (%d)", saves);
        hb_module.ui(HB_EV_KEY_UP | 7u, 0);
        IDLE(1500);
        CHECK(saves == 0, "1.5 s after the key: still none (%d)", saves);
        IDLE(6000);
        CHECK(saves == 1, "a pause: one write (%d)", saves);
        saves = 0;
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_PLAY, 0);   /* the sequencer runs ... */
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_OCT_DOWN, 0);
        IDLE(10000);
        CHECK(saves == 0, "sequencer running 10 s after OCT-: no write (%d)", saves);
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_PLAY, 0); hb_module.ui(HB_EV_BTN_UP | HB_BTN_PLAY, 0);
        IDLE(8000);
        CHECK(saves == 1, "stopped: one write (%d)", saves);
        saves = 0;
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_OCT_UP, 0); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_OCT_DOWN, 0);
        IDLE(8000);
        CHECK(saves == 0, "OCT+ then OCT-: as stored, no write (%d)", saves);
        printf("%s\n", fails ? "SAVE TESTS FAILED" : "all save tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "rhythm")) {    /* the patterns, the sequence and the kit, to and from the computer (data()) */
        enum { N = 201 };
        static uint8_t was[N], now[N], m[HB_DATA_MAX];
        uint32_t i, k, crc = 0xFFFFFFFFu;
        int bad = 0;
#define DATA(n) hb_module.data(m, n)
#define ASK(c, i) (m[0] = (uint8_t)(c), m[1] = (uint8_t)(i), DATA(2u))
#define ALL(b) for (i = 0; i < N; i++) { int v = ASK('r', i); CHECK_Q((v & ~255) == 256); (b)[i] = (uint8_t)v; }
#define CHECK_Q(c) do { if (!(c)) { bad++; fprintf(stderr, "FAIL: %s (line %d)\n", #c, __LINE__); } } while (0)
        CHECK_Q((hb_module.flags & HB_F_DATA) && hb_module.data);
        ALL(was);
        for (k = 0; k < 8u; k++) for (i = 0; i < 9u; i++) CHECK_Q((was[k * 18u + i * 2u] | was[k * 18u + i * 2u + 1u] << 8) == jp_pat[k][i]);
        CHECK_Q(was[144] == jp_g[G_SEQLEN]);
        for (i = 0; i < 16u; i++) CHECK_Q(was[145u + i] == jp_seq[i] && was[161u + i] == jp_seq2[i]);
        for (i = 0; i < 24u; i++) CHECK_Q(was[177u + i] == jp_dk[i / 8u][i % 8u]);
        CHECK_Q(ASK('r', N) == 1);
        /* the check of them all, as it was when it was first asked for */
        for (i = 0; i < N; i++) { crc ^= was[i]; for (k = 0; k < 8u; k++) crc = crc & 1u ? crc >> 1 ^ 0xEDB88320u : crc >> 1; }
        crc = ~crc;
        for (i = 0; i < 4u; i++) { CHECK_Q(ASK('k', i) == (int)(256u | (crc >> 8u * i & 255u))); jp_seq[3] = 50; }
        jp_seq[3] = was[148];
        /* one pattern in, the others as they were */
        for (i = 0; i < 1000u; i++) { block(); hb_module.draw(0); }
        saves = 0;
        m[0] = 'w'; m[1] = 3 * 18; for (i = 0; i < 18u; i++) m[2u + i] = (uint8_t)(i * 37u + 1u);
        CHECK_Q(DATA(20u) == 0 && DATA(20u) == 0);      /* (a message sent again is taken again) */
        ALL(now);
        for (i = 0; i < N; i++) CHECK_Q(now[i] == (i >= 54u && i < 72u ? (uint8_t)((i - 54u) * 37u + 1u) : was[i]));
        CHECK_Q(ASK('p', 3) == 0 && jp_g[G_PATTERN] == 3 && ASK('p', 8) == 1 && jp_g[G_PATTERN] == 3);
        for (i = 0; i < 1000u; i++) { block(); hb_module.draw(0); }
        CHECK_Q(saves == 1);        /* kept, in the next pause */
        /* what cannot be is refused, and all of it */
        m[0] = 'w'; m[1] = 144; m[2] = 16; m[3] = 60; CHECK_Q(DATA(4u) == 1);
        m[2] = 11; m[3] = 128; CHECK_Q(DATA(4u) == 1);
        m[1] = 145; m[2] = 60; m[3] = 200; CHECK_Q(DATA(4u) == 1);
        m[1] = 177; m[2] = 10; m[3] = 128; CHECK_Q(DATA(4u) == 1);
        m[1] = 199; m[2] = m[3] = m[4] = 1; CHECK_Q(DATA(5u) == 1);     /* past the end */
        ALL(m + 256); CHECK_Q(!memcmp(m + 256, now, N));
        m[0] = 'x'; CHECK_Q(DATA(1u) == 3 && DATA(0u) == 3); m[0] = 'r'; CHECK_Q(DATA(1u) == 1); m[0] = 'w'; CHECK_Q(DATA(2u) == 1 && DATA(1u) == 1);
        jp_seq_rec = 1; m[1] = 145; m[2] = 61; CHECK_Q(DATA(3u) == 2); jp_seq_rec = 0;
        /* rests, ties, the length; then all of it back in one message */
        m[1] = 144; m[2] = 7; m[3] = SEQ_REST; m[4] = 61; m[5] = SEQ_TIE; CHECK_Q(DATA(6u) == 0 && jp_g[G_SEQLEN] == 7 && jp_seq[0] == SEQ_REST && jp_seq[1] == 61 && jp_seq[2] == SEQ_TIE);
        m[0] = 'w'; m[1] = 0; memcpy(m + 2, was, N); CHECK_Q(DATA(N + 2u) == 0);
        ALL(now); CHECK_Q(!memcmp(now, was, N));
        if (bad) return 1;
        fprintf(stderr, "rhythm ok\n");
    } else if (!strcmp(argv[1], "kit")) {       /* DRUM KIT > KIT: SOFT, as it always was, and HARD */
        static const int NOTE[8] = {36, 38, 41, 39, 37, 56, 42, 46};
        static int32_t o[512]; static uint8_t m[8];
        int fails = 0; uint32_t h[2][8];
        float pk[2][8];                          /* how much there is of it in the first 60 ms */
        #define KK (&PAGES[PG_KIT].k[0])
        #define PAUSE() do { for (int q = 0; q < 1000; q++) { block(); hb_module.draw(0); } } while (0)
        for (int old = 0; old < 2; old++) { jp_g[G_KIT] = (uint8_t)old; CHECK(valget(KK) == 0, "what an older version stored (%d) is SOFT", old); }
        for (int k = 0; k < 2; k++) for (int d = 0; d < 8; d++) {
            valset(KK, k); dr_nz = 1; h[k][d] = 5381; pk[k][d] = 0;
            hb_module.midi(0x99, NOTE[d], 127);
            for (int b = 0; b < 700; b++) { memset(o, 0, sizeof o); hb_module.render(o, 256);
                for (int i = 0; i < 512; i++) { float v = jp_absf((float)o[i]); h[k][d] = h[k][d] * 33u ^ (uint32_t)o[i]; if (b < 10) pk[k][d] += v * v; } }
            CHECK(!dr[d].on, "drum %d of kit %d comes to its end", d, k);
        }
        for (int d = 0; d < 8; d++) { CHECK(h[0][d] != h[1][d], "drum %d is another in HARD", d); { float l = sqrtf(pk[1][d] / pk[0][d]); CHECK(l > 0.6f && l < 2.5f, "and about as loud (%.2f times)", l); } }
        /* HARD's rim shot is overdriven at first only, and ends as a tone: a square to the end buzzes (the owner heard it) */
        { float step = 0, top = 0, was_ = 0; valset(KK, 1); dr_trigger(DR_RS, 1.0f, 0); drums_render(512); drums_render(352); was_ = dbufL[351];
          for (int b = 0; b < 4; b++) { drums_render(128); for (int i = 0; i < 128; i++) { float v = dbufL[i], st = jp_absf(v - was_); if (jp_absf(v) > top) top = jp_absf(v); if (st > step) step = st; was_ = v; } }
          CHECK(step < 0.08f * top, "RS, 20 to 30 ms in: smooth (%.3f)", step / top); }
        /* every knob at its ends, all at once: nothing runs away */
        for (int e = 0; e < 8; e++) { float top = 0; for (int i = 0; i < 24; i++) jp_dk[i / 8][i % 8] = e >> i / 8 & 1 ? 127 : 0;
            for (int d = 0; d < 8; d++) hb_module.midi(0x99, NOTE[d], 127);
            for (int b = 0; b < 300; b++) { block(); for (uint32_t i = 0; i < JP_MAXN; i++) { float v = jp_absf(dbufL[i]); if (!(v < 1e9f)) v = 1e9f; if (v > top) top = v; } }
            CHECK(top < 8.0f, "TUNE, DECAY, LEVEL at their ends (%d): %.2f", e, top); }
        drums_defaults();
        /* turned on the page, stored in the pause, there after a start; sent to the computer and back */
        valset(KK, 0); PAUSE(); saves = 0; page = PG_KIT; hb_module.ui(HB_EV_ENC | HB_ENC_KNOB1, 1); CHECK(valget(KK) == 1, "KNOB 1: HARD"); PAUSE(); CHECK(saves == 1, "stored once (%d)", saves);
        memcpy(ld_buf, &set_last, sizeof set_last); ld_len = (int32_t)sizeof set_last; start(); NOSPLASH(); ld_len = -1; CHECK(valget(KK) == 1, "HARD after a start");
        m[0] = 'r'; m[1] = 177; CHECK(hb_module.data(m, 2) == 256 + 128 + jp_dk[0][0], "the computer is told");
        m[0] = 'w'; m[2] = 20; CHECK(!hb_module.data(m, 3) && valget(KK) == 0 && jp_dk[0][0] == 20, "SOFT and its TUNE from the computer");
        m[2] = 128 + 30; CHECK(!hb_module.data(m, 3) && valget(KK) == 1 && jp_dk[0][0] == 30, "HARD and its TUNE");
        printf("%s\n", fails ? "KIT TESTS FAILED" : "all kit tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "store")) {     /* 1.1's storage: what is new beside the banks that every version since 1.0 reads */
        int fails = 0;
        static uint8_t snap[4][HB_BANK_MAX]; static int32_t snap_len[4];
        static jp_patch_t was[JP_PATCHES], X, Z, W;
        #define BOOT() do { fbank_cut = -1; start(); NOSPLASH(); } while (0)
        #define EMPTY() do { for (int b_ = 0; b_ < 4; b_++) { fbank_len[b_] = -1; fbank_writes[b_] = 0; } fbank_room = 9; BOOT(); } while (0)
        #define KEEP() do { memcpy(snap, fbank, sizeof snap); memcpy(snap_len, fbank_len, sizeof snap_len); } while (0)
        #define BACK() do { memcpy(fbank, snap, sizeof snap); memcpy(fbank_len, snap_len, sizeof snap_len); } while (0)
        #define SAVE(slot) do { hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); save_to = (uint8_t)(slot); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); } while (0)
        #define NEWV(slot, a, b) (slot_val(slot, P_PW2) == (a) && slot_val(slot, P_PWM2) == (b))
        #define BANKP(b, i) ((jp_patch_t *)(void *)(fbank[b] + 4) + (i))
        X = FACTORY[4]; X.p[P_CUTOFF] = 11; memcpy(X.name, "X SOUND\0\0\0\0", 12);
        Z = FACTORY[9]; Z.p[P_CUTOFF] = 22; memcpy(Z.name, "Z SOUND\0\0\0\0", 12);
        CHECK(sizeof libbank.n == 7940 && sizeof libbank.x == 7944 && sizeof libbank.x.s[0] == 31, "the banks' sizes");

        /* there and back, in both halves; and the banks 1.0.3 reads are to the byte what it would write */
        EMPTY(); memcpy(was, lib, sizeof was);
        { static const uint8_t S[4] = {0, 127, 128, 255}; int ok = 1;
          for (int i = 0; i < 4; i++) {
              patch_load(4); jp_p[P_CUTOFF] = (uint8_t)(40 + i); jp_p[P_PW2] = (uint8_t)(90 + i); jp_p[P_PWM2] = (uint8_t)(i % 3 + 1); SAVE(S[i]);
              was[S[i]] = FACTORY[4]; was[S[i]].p[P_CUTOFF] = (uint8_t)(40 + i);
          }
          for (int again = 0; again < 2; again++) {
              for (int i = 0; i < 4; i++) if (!NEWV(S[i], 90 + i, i % 3 + 1) || lib[S[i]].p[P_CUTOFF] != 40 + i) ok = 0;
              if (memcmp(lib, was, sizeof lib)) ok = 0;
              BOOT();
          }
          CHECK(ok, "new values in slots 1, 128, 129 and 256: kept, and nothing else changed");
          CHECK(*(uint32_t *)(void *)fbank[0] == 0x4A50424Fu && fbank_len[0] == 7940 && fbank_len[1] == 7940 && !memcmp(BANKP(0, 0), was, 7936) && !memcmp(BANKP(1, 0), &was[128], 7936),
                "the banks 1 and 2 as 1.0.3 writes them");
          CHECK(fbank_len[2] == 7944 && fbank_len[3] == 7944 && fbank_writes[2] == 2 && fbank_writes[3] == 2, "the store's two copies take turns (%d, %d)", fbank_writes[2], fbank_writes[3]);
          patch_load(127); CHECK(jp_p[P_PW2] == 91 && jp_p[P_PWM2] == 2, "a chosen sound has them on the panel");
          patch_load(5); CHECK(jp_p[P_PW2] == NEW0[0] && jp_p[P_PWM2] == 0, "and the next one does not");
          jp_g[G_LOWER] = 128; hb_module.draw(0); CHECK(jp_p2[P_PW2] == 92 && jp_p2[P_PWM2] == 3, "LOWER has its own"); }

        /* nothing new: nothing but the bank, as always */
        EMPTY(); patch_load(4); jp_p[P_CUTOFF] = 3; SAVE(200);
        CHECK(fbank_writes[1] == 1 && fbank_writes[0] + fbank_writes[2] + fbank_writes[3] == 0, "a sound without anything new: only its bank is written");

        /* turned off again: off after a restart too, whichever copy is read */
        EMPTY(); patch_load(4); jp_p[P_PW2] = 77; jp_p[P_PWM2] = 2; SAVE(100); BOOT(); patch_load(100); jp_p[P_PW2] = 0; jp_p[P_PWM2] = 0; SAVE(100);
        CHECK(NEWV(100, 0, 0), "turned off"); BOOT(); CHECK(NEWV(100, 0, 0), "and off after a restart");
        patch_load(4); jp_p[P_CUTOFF] = 9; SAVE(100); BOOT(); CHECK(NEWV(100, 0, 0) && lib[100].p[P_CUTOFF] == 9, "another sound there: off");
        for (int c = 2; c < 4; c++) { KEEP(); fbank_len[c] = -1; BOOT(); CHECK(NEWV(100, 0, 0) && lib[100].p[P_CUTOFF] == 9, "with copy %d gone too", c); BACK(); }

        /* 1.0.3 in between: it reads and writes the banks and knows nothing of the store */
        EMPTY(); patch_load(4); jp_p[P_PW2] = 50; jp_p[P_PWM2] = 1; SAVE(10); jp_p[P_PW2] = 60; SAVE(11);
        *BANKP(0, 10) = Z; BOOT();
        CHECK(NEWV(10, 0, 0) && !memcmp(&lib[10], &Z, sizeof Z) && NEWV(11, 60, 1), "saved over by 1.0.3: that sound as 1.0.3 plays it, the one beside as it was");
        patch_load(4); jp_p[P_PW2] = 70; jp_p[P_PWM2] = 3; SAVE(12); BOOT();
        CHECK(NEWV(10, 0, 0) && !memcmp(&lib[10], &Z, sizeof Z) && NEWV(11, 60, 1) && NEWV(12, 70, 3), "and still, after the next SAVE");
        EMPTY(); memcpy(&lib[10], &X, sizeof X); patch_load(10); jp_p[P_PW2] = 50; jp_p[P_PWM2] = 1; SAVE(10); *BANKP(0, 10) = Z; BOOT();
        patch_load(10); for (int j = 0; j < NS; j++) jp_p[j] = X.p[j]; memcpy(ed_name, X.name, 12); ed_named = 1; SAVE(10); BOOT();
        CHECK(!memcmp(&lib[10], &X, sizeof X) && NEWV(10, 0, 0), "X with, Z by 1.0.3, X without by 1.1: without");

        /* the power goes: at each write, before it and in the middle. The slot is the old sound whole or the new one whole, and no other is touched */
        EMPTY(); patch_load(4); jp_p[P_PW2] = 21; jp_p[P_PWM2] = 1; SAVE(30); jp_p[P_PW2] = 22; SAVE(31); jp_p[P_PW2] = 23; SAVE(200); KEEP();
        { int ok = 1, kept = 0, old = 0;
          for (int cut = 0; cut < 3; cut++) for (int mid = 0; mid < 2; mid++) for (int slot = 30; slot < 201; slot += 170) {
              BACK(); BOOT(); memcpy(was, lib, sizeof was);
              patch_load(4); jp_p[P_CUTOFF] = 99; jp_p[P_PW2] = 88; jp_p[P_PWM2] = 3; fbank_cut = cut + 1000 * mid; SAVE(slot);
              if (mid && cut == 1) continue;                    /* in the middle of a bank's own write: that bank is lost, in every version */
              BOOT();
              int n = lib[slot].p[P_CUTOFF] == 99 && NEWV(slot, 88, 3), o = !memcmp(&lib[slot], &was[slot], sizeof X) && NEWV(slot, slot == 200 ? 23 : 21, 1);
              if (slot == 200) o = o && lib[200].p[P_CUTOFF] != 99;
              kept += n; old += o; if (n == o) { ok = 0; printf("  cut %d mid %d slot %d: neither\n", cut, mid, slot); }
              if (!NEWV(31, 22, 1) || !NEWV(slot == 30 ? 200 : 30, slot == 30 ? 23 : 21, 1)) { ok = 0; printf("  cut %d mid %d slot %d: another sound changed\n", cut, mid, slot); }
              /* and the next SAVE after such a start loses nothing either, with the power gone in the middle of its store */
              patch_load(5); jp_p[P_PW2] = 44; jp_p[P_PWM2] = 2; fbank_cut = 1000; SAVE(60); BOOT();
              if (!NEWV(31, 22, 1) || !(n ? NEWV(slot, 88, 3) : NEWV(slot, slot == 200 ? 23 : 21, 1))) { ok = 0; printf("  cut %d mid %d slot %d: lost at the next one\n", cut, mid, slot); }
          }
          CHECK(ok && kept == 4 && old == 6, "the power gone at a SAVE: the old sound or the new one, whole (%d new, %d old)", kept, old); }

        /* a damaged copy: the other one; both: the defaults, and the sounds themselves are there */
        BACK(); BOOT(); for (int c = 2; c < 4; c++) { fbank_len[c] = -1; BOOT(); CHECK(NEWV(30, 21, 1) && (NEWV(200, 23, 1) || c == 2), "copy %d damaged", c); BACK(); }
        fbank_len[2] = fbank_len[3] = -1; BOOT(); CHECK(NEWV(30, 0, 0) && !memcmp(&lib[30], &was[31], sizeof X), "both: as 1.0.3 plays it");

        /* no room: other synths have the places */
        EMPTY(); patch_load(4); jp_p[P_CUTOFF] = 8; SAVE(50); fbank_room = 0; memcpy(was, lib, sizeof was); msg = 0;
        patch_load(4); jp_p[P_PW2] = 5; jp_p[P_PWM2] = 1; fbank_writes[0] = 0; SAVE(51);
        CHECK(!memcmp(was, lib, sizeof was) && NEWV(51, 0, 0) && msg && !strcmp(msg, "NOT SAVED: NO ROOM") && !fbank_writes[0], "no room: refused, nothing written, the slot as it was ('%s')", msg);
        CHECK(jp_p[P_PW2] == 5 && jp_p[P_PWM2] == 1, "the sound is still on the panel");
        patch_load(4); jp_p[P_CUTOFF] = 12; SAVE(52); BOOT();
        CHECK(lib[52].p[P_CUTOFF] == 12 && !memcmp(&lib[51], &was[51], sizeof X), "a sound without anything new: saved, and the refused one did not come along");
        fbank_room = 1; patch_load(4); jp_p[P_PW2] = 6; jp_p[P_PWM2] = 1; SAVE(53); jp_p[P_PW2] = 7; SAVE(54); BOOT();
        CHECK(NEWV(53, 6, 1) && NEWV(54, 7, 1) && fbank_len[3] < 0 && fbank_room == 0, "room for one copy: it does");
        fbank_room = 0; patch_load(4); jp_p[P_PW2] = 9; jp_p[P_PWM2] = 1; memcpy(was, lib, sizeof was); SAVE(210);
        CHECK(!memcmp(was, lib, sizeof was) && NEWV(210, 0, 0), "bank 2 has no place: refused"); BOOT(); CHECK(NEWV(53, 6, 1) && NEWV(54, 7, 1) && NEWV(210, 0, 0), "and what was there is there");
        EMPTY(); fbank_room = 1; patch_load(4); jp_p[P_PW2] = 9; jp_p[P_PWM2] = 1; SAVE(20); CHECK(fbank_room == 1 && NEWV(20, 0, 0), "one place, two needed: nothing is written");
        EMPTY(); fbank_room = 2; patch_load(4); jp_p[P_PW2] = 9; jp_p[P_PWM2] = 1; SAVE(4); SAVE(199); fbank_room = 1; jp_p[P_PW2] = 11; SAVE(5); CHECK(NEWV(5, 11, 1), "a refused SAVE, a place set free, a SAVE"); BOOT();
        CHECK(NEWV(4, 9, 1) && NEWV(5, 11, 1) && NEWV(199, 0, 0), "and it is there after a restart (%u)", slot_val(5, P_PW2));

        /* sounds that look like an older version's factory sound: what the user saves is what comes back */
        EMPTY(); { static const jp_patch_t HIT = {{1, 2, 0, 0, 1, 3, 69, 0, 0, 0, 1, 0, 85, 85, 26, 127, 62, 6, 0, 39, 0, 0, 80, 70, 22, 80, 33, 36, 36, 88, 37, 61, 19, 0, 0, 0, 0, 80, 64, 70, 60, 0, 0, 127, 0, 0, 2, 50, 0, 0}, "EYES HIT"};
          jp_patch_t q = HIT; CHECK(old_rules(81, &q) && !memcmp(&q, &FACTORY[81], sizeof q), "EYES HIT in slot 82 would give way");
          #define PANEL(q_) do { for (int j_ = 0; j_ < NP; j_++) jp_p[j_] = j_ < NS ? (q_).p[j_] : NEW0[j_ - NS]; memcpy(ed_name, (q_).name, 12); ed_named = 1; } while (0)
          PANEL(HIT); SAVE(81); BOOT();
          CHECK(!memcmp(&lib[81], &HIT, sizeof HIT), "saved there with 1.1: it stays");
          user_patch(&q, 80); PANEL(q); SAVE(80); BOOT();
          CHECK(!memcmp(&lib[80], &q, sizeof q), "slot 81 emptied by hand: it stays empty");
          W = FACTORY[3]; W.p[P_LEVEL] = 80; q = W; CHECK(old_rules(3, &q), "1.0's SYNC SWEEP would be corrected");
          PANEL(W); jp_p[P_PWM2] = 1; SAVE(3); BOOT();
          CHECK(!memcmp(&lib[3], &W, sizeof W) && NEWV(3, 0, 1), "with a width of its own: as saved"); }

        /* the factory sounds that have something new, from 82 on: it is theirs without a word in the store, and only while they are untouched */
        #define OWN(i) (!memcmp(&lib[i], &FACTORY[i], sizeof X) && !memcmp(libx[i], FACTORY_X[(i) - JP_LIST_1_1], NX))
        #define ALL4() (OWN(81) && OWN(82) && OWN(83) && OWN(84))
        EMPTY(); CHECK(ALL4() && !slot_free(81) && slot_free(JP_FACTORY), "82 to 85 as they come");
        { int fl = 1; for (int i_ = 81; i_ < 85; i_++) if (!slot_val((uint32_t)i_, P_FLMODE)) fl = 0; CHECK(fl && JP_LIST_1_2 == 85u && NX == sizeof FACTORY_X[0], "each with FLANGER or PHASER on"); }
        for (uint32_t i_ = 0; i_ < JP_LIST_1_1; i_++) if (memcmp(libx[i_], NEW0, NX)) CHECK(0, "sound %u has something new", i_ + 1u);
        patch_load(4); SAVE(100); BOOT(); CHECK(ALL4() && fbank_len[2] < 0, "another sound saved in their bank: they keep their flanger, and no store is needed");
        patch_load(81); SAVE(81); BOOT(); CHECK(ALL4() && fbank_len[2] < 0, "saved where it was, as it was: the same");
        patch_load(4); jp_p[P_PW2] = 9; jp_p[P_PWM2] = 1; SAVE(101); BOOT(); CHECK(ALL4() && NEWV(101, 9, 1), "a store that says nothing about them: the same");
        patch_load(82); jp_p[P_FLMODE] = 0; SAVE(82); BOOT(); CHECK(!slot_val(82, P_FLMODE) && !memcmp(&lib[82], &FACTORY[82], sizeof X) && OWN(81) && OWN(83) && OWN(84), "the flanger turned off and saved: it stays off, there only");
        patch_load(82); for (int j_ = 0; j_ < NP; j_++) { jp_p[j_] = j_ < NS ? FACTORY[82].p[j_] : FACTORY_X[1][j_ - NS]; } SAVE(82); BOOT(); CHECK(ALL4(), "and put back");
        patch_load(83); SAVE(120); BOOT(); CHECK(!memcmp(libx[120], FACTORY_X[2], NX) && ALL4(), "one of them saved in another slot: the flanger goes along");
        { jp_patch_t q; user_patch(&q, 84); PANEL(q); SAVE(84); BOOT(); CHECK(slot_free(84) && OWN(81) && OWN(82) && OWN(83), "one emptied by hand: it stays empty"); }
        EMPTY(); fbank_room = 1; patch_load(4); SAVE(100); patch_load(81); jp_p[P_FLMODE] = 0; SAVE(81); CHECK(msg && !strcmp(msg, "NOT SAVED: NO ROOM") && OWN(81), "no room to say that it is off: refused, and not silently back later");
        EMPTY(); { static struct { uint32_t magic; jp_patch_t p[128]; } b;       /* what 1.1 leaves: USER 82.., the user's own in 83 and 84, one with a flanger */
          b.magic = LIB_MAGIC; for (uint32_t i_ = 0; i_ < 128u; i_++) { if (i_ < 81u) b.p[i_] = FACTORY[i_]; else user_patch(&b.p[i_], i_); }
          b.p[82] = X; b.p[83] = Z; memcpy(fbank[0], &b, sizeof b); fbank_len[0] = (int32_t)sizeof b;
          static __typeof__(libbank.x) st; memset(&st, 0, sizeof st); st.magic = ST_MAGIC; st.n = 5; lib[83] = Z; st.s[83].ck[0] = (uint8_t)sound_check(83); st.s[83].ck[1] = (uint8_t)(sound_check(83) >> 8);
          memcpy(st.s[83].v, NEW0, NX); st.s[83].v[P_FLMODE - NS] = FL_PHASER; memcpy(fbank[2], &st, sizeof st); fbank_len[2] = (int32_t)sizeof st; BOOT();
          CHECK(OWN(81) && OWN(84) && !memcmp(&lib[82], &X, sizeof X) && !memcmp(libx[82], NEW0, NX) && !memcmp(&lib[83], &Z, sizeof Z) && slot_val(83, P_FLMODE) == FL_PHASER, "1.1's library: the new sounds in the free 82 and 85, the user's own 83 and 84 as they were");
          patch_load(82); jp_p[P_CUTOFF] = 13; SAVE(82); BOOT(); CHECK(OWN(81) && OWN(84) && lib[82].p[P_CUTOFF] == 13 && slot_val(83, P_FLMODE) == FL_PHASER, "and after a SAVE too"); }

        /* an older bank's first save writes both banks and the store */
        EMPTY(); { static struct { uint32_t magic; uint8_t p[128][61]; } b;
          for (int bk = 0; bk < 2; bk++) { b.magic = LIB_MAGIC_80; for (int i = 0; i < 128; i++) { jp_patch_t q = lib[bk * 128 + i]; if (i == 90) q.p[P_CUTOFF] = 9; memcpy(b.p[i], q.p, 49); memcpy(b.p[i] + 49, q.name, 12); }
              memcpy(fbank[bk], &b, sizeof b); fbank_len[bk] = (int32_t)sizeof b; }
          fbank_room = 7; BOOT(); patch_load(4); jp_p[P_PW2] = 13; jp_p[P_PWM2] = 1; SAVE(200); BOOT();
          CHECK(!lib_old && NEWV(200, 13, 1) && lib[90].p[P_CUTOFF] == 9 && lib[218].p[P_CUTOFF] == 9 && fbank_writes[0] == 1 && fbank_writes[1] == 1, "an older version's banks: all of it kept"); }

        for (int i = 0; i < 4; i++) fbank_len[i] = -1;
        printf("%s\n", fails ? "STORE TESTS FAILED" : "all store tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "list")) {      /* the two lists of factory sounds: who has which, and that nobody's own sound is lost */
        int fails = 0;
        static jp_patch_t was[JP_PATCHES]; static struct { uint32_t magic; jp_patch_t p[128]; } b;
        #define REAL() do { fbank_cut = -1; hb_module.init(&HOST); NOSPLASH(); } while (0)
        #define NONE() do { for (int b_ = 0; b_ < 4; b_++) { fbank_len[b_] = -1; fbank_writes[b_] = 0; } fbank_room = 9; ld_len = -1; REAL(); } while (0)
        #define PUT(slot) do { hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); save_to = (uint8_t)(slot); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); } while (0)
        /* every slot but one is the list's, with its flanger, or free */
        #define ISNEW(but) ({ int ok_ = list_new; for (uint32_t i_ = 0; i_ < JP_PATCHES; i_++) if ((int)i_ != (but)) { \
            if (i_ >= JP_LIST) ok_ &= slot_free(i_); \
            else ok_ &= !memcmp(&lib[i_], &FACTORY[LIST[i_]], sizeof lib[0]) && !memcmp(libx[i_], LIST[i_] >= JP_LIST_1_1 ? FACTORY_X[LIST[i_] - JP_LIST_1_1] : NEW0, NX); } ok_; })
        #define ISOLD(from, to) ({ int ok_ = !list_new; for (uint32_t i_ = (from); i_ < (to); i_++) ok_ &= !memcmp(&lib[i_], &FACTORY[i_], sizeof lib[0]) \
            && !memcmp(libx[i_], i_ >= JP_LIST_1_1 ? FACTORY_X[i_ - JP_LIST_1_1] : NEW0, NX); ok_; })
        #define BANK11(k) do { b.magic = LIB_MAGIC; for (uint32_t i_ = 0; i_ < 128u; i_++) { uint32_t n_ = (k) * 128u + i_; if (n_ < JP_LIST_1_1) b.p[i_] = FACTORY[n_]; else user_patch(&b.p[i_], n_); } } while (0)
        #define INTO(k) do { memcpy(fbank[k], &b, sizeof b); fbank_len[k] = (int32_t)sizeof b; } while (0)
        for (uint32_t i = 0; i < JP_FACTORY; i++) for (uint32_t j = 0; j < i; j++)
            if (!memcmp(FACTORY[i].name, FACTORY[j].name, 12) || !memcmp(FACTORY[i].p, FACTORY[j].p, NS)) CHECK(0, "%.12s and %.12s are the same", FACTORY[i].name, FACTORY[j].name);
        NONE(); CHECK(ISNEW(-1) && cur == 0 && !lib_have && jp_g[G_LOWER] == JP_LOWER1 && has(lib[JP_LOWER1].name, "BASS"), "nothing was ever saved: the new list, from its first sound");
        for (int i = 0; i < 2; i++) {           /* its first SAVE, in either half */
            int at = i ? 200 : 5;
            NONE(); patch_load(2); jp_p[P_CUTOFF] = 7; PUT(at); REAL();
            CHECK(ISNEW(at) && lib[at].p[P_CUTOFF] == 7 && fbank_writes[0] == 1 && fbank_writes[1] == i, "a first SAVE in %d: the same list at the next start", at + 1);
            patch_load(3); jp_p[P_CUTOFF] = 8; PUT(at ^ 1); REAL(); CHECK(list_new && lib[at].p[P_CUTOFF] == 7 && lib[at ^ 1].p[P_CUTOFF] == 8 && fbank_writes[0] == (i ? 1 : 2), "and one more");
        }
        { int ok = 1;                           /* the power goes, before or in the middle of any write of that first SAVE above 128 */
          for (int cut = 0; cut < 4; cut++) for (int mid = 0; mid < 2; mid++) {
              NONE(); patch_load(2); jp_p[P_CUTOFF] = 7; jp_p[P_PW2] = 33; jp_p[P_PWM2] = 1; fbank_cut = cut + 1000 * mid; PUT(200); REAL();
              if (!ISNEW(200) || !(slot_free(200) || (lib[200].p[P_CUTOFF] == 7 && slot_val(200, P_PW2) == 33))) { ok = 0; printf("cut %d %d: new %d\n", cut, mid, list_new); }
              patch_load(2); jp_p[P_CUTOFF] = 9; PUT(200); REAL(); if (!ISNEW(200) || lib[200].p[P_CUTOFF] != 9) ok = 0;
          }
          CHECK(ok, "a power cut anywhere in it: the new list still, and the sound whole or not there"); }
        NONE(); fbank_room = 1; patch_load(2); jp_p[P_CUTOFF] = 7; PUT(200); CHECK(msg && !strcmp(msg, "NOT SAVED: NO ROOM") && ISNEW(-1) && fbank_room == 1, "no room for both halves: refused");
        PUT(20); REAL(); CHECK(ISNEW(20) && lib[20].p[P_CUTOFF] == 7, "but in 1 to 128 there is");

        /* memories that 1.1 left */
        NONE(); BANK11(0); b.p[9].p[P_CUTOFF] = 3; b.p[100] = b.p[9]; INTO(0); REAL();
        CHECK(ISOLD(0, 9) && ISOLD(10, 100) && lib[9].p[P_CUTOFF] == 3 && lib[100].p[P_CUTOFF] == 3 && ISOLD(101, JP_FACTORY) && slot_free(JP_FACTORY), "1.1 with two sounds saved: its list, all in place, and what is new in free slots");
        memcpy(was, lib, sizeof was); patch_load(90); PUT(JP_FACTORY); REAL(); CHECK(!list_new && !memcmp(was, lib, JP_FACTORY * sizeof was[0]) && !memcmp(libx[JP_FACTORY], libx[90], NX), "and after a SAVE as well");
        NONE(); BANK11(1); b.p[72] = FACTORY[9]; b.p[72].p[P_CUTOFF] = 3; INTO(1); REAL();
        CHECK(ISOLD(0, JP_FACTORY) && lib[200].p[P_CUTOFF] == 3, "1.1 with one sound saved, in 201: its list");
        patch_load(200); jp_p[P_CUTOFF] = 4; PUT(200); REAL(); CHECK(ISOLD(0, JP_FACTORY) && lib[200].p[P_CUTOFF] == 4, "and after a SAVE");
        NONE(); for (uint32_t k = 0; k < 2u; k++) { BANK11(k); for (int i = 0; i < 128; i++) { b.p[i].p[P_CUTOFF] = (uint8_t)(i % 100 + 1); memcpy(b.p[i].name, "MINE\0\0\0\0\0\0\0", 12); } INTO(k); memcpy(&was[k * 128u], b.p, sizeof b.p); }
        REAL(); CHECK(!list_new && !memcmp(was, lib, sizeof was), "all 256 somebody's own: every one as it was");
        NONE(); patch_load(2); PUT(5); { static jp_patch_t q; q = lib[7]; for (int i = 0; i < (int)JP_LIST - 1; i++) { jp_patch_t *d = (jp_patch_t *)(void *)(fbank[0] + 4) + i; *d = q; memcpy(d->name, "MINE\0\0\0\0\0\0\0", 12); } }
        REAL(); CHECK(list_new && slot_free(JP_LIST) && slot_free(127), "the new list with one of its sounds left: nothing is put in free slots");

        /* from long before 1.0: every sound edited and most slots used; the ones under the list have to go somewhere */
        NONE(); { static struct { uint32_t magic; uint8_t p[128][61]; } o; uint32_t n = 0, full = JP_PATCHES - 55u > JP_FACTORY ? JP_PATCHES - 55u : JP_FACTORY;
          o.magic = LIB_MAGIC_171;
          for (uint32_t k = 0; k < 2u; k++) {
              for (uint32_t i = 0; i < 128u; i++) { uint32_t at = k * 128u + i; jp_patch_t q; user_patch(&q, at); if (at < JP_LIST_1_1 || (at >= JP_FACTORY && at < full)) { q.p[P_CUTOFF] = 77; q.p[P_RES] = (uint8_t)(at & 63u); q.p[P_LEVEL] = (uint8_t)(at >> 6); } memcpy(o.p[i], q.p, 49); memcpy(o.p[i] + 49, q.name, 12); }
              memcpy(fbank[k], &o, sizeof o); fbank_len[k] = (int32_t)sizeof o; }
          REAL();
          static uint8_t seen[JP_PATCHES]; memset(seen, 0, sizeof seen);
          for (uint32_t i = 0; i < JP_PATCHES; i++) if (lib[i].p[P_CUTOFF] == 77) seen[lib[i].p[P_LEVEL] * 64u + lib[i].p[P_RES]] = 1;
          for (uint32_t i = 0; i < JP_PATCHES; i++) n += seen[i];
          CHECK(!list_new && n == JP_LIST_1_1 + full - JP_FACTORY && !memcmp(&lib[0], &FACTORY[0], JP_LIST_1_1 * sizeof lib[0]), "a full memory from before 1.0: all %u there, none lost", n); }

        /* the settings: the sound chosen, by its number */
        { uint32_t k = 0, to; static jp_settings_t o; while (k < JP_LIST_1_2 && list_slot(k, 255) == 255u) k++; to = k < JP_LIST_1_2 ? list_slot(k, 0) : 0u;
          NONE(); settings_build(&o); CHECK(o.g[G_KIT] & KIT_12, "what 1.2 stores says so"); o.g[G_KIT] = 1; o.cur = (uint8_t)k; o.g[G_LOWER] = JP_LOWER0; memcpy(ld_buf, &o, sizeof o); ld_len = (int32_t)sizeof o; REAL();
          CHECK(ISNEW(-1) && cur == to && jp_g[G_LOWER] == list_slot(JP_LOWER0, JP_LOWER1) && jp_g[G_KIT] == 1, "1.1 with settings and no sound saved: the same sounds where they are now, or the first and a bass");
          patch_load(17); jp_g[G_LOWER] = 12; settings_build(&o); memcpy(ld_buf, &o, sizeof o); REAL(); CHECK(cur == 17 && jp_g[G_LOWER] == 12 && !(jp_g[G_KIT] & KIT_12), "1.2's own: as they are");
          jp_p[P_CUTOFF] ^= 1; PUT(17); o.g[G_KIT] = 0; memcpy(ld_buf, &o, sizeof o); REAL(); CHECK(list_new && cur == 17 && jp_g[G_LOWER] == 12, "and with the new list saved, also when a 1.1 has been there in between");
          NONE(); settings_build(&o); o.g[G_KIT] = 1; o.cur = (uint8_t)k; o.g[G_LOWER] = JP_LOWER0; memcpy(ld_buf, &o, sizeof o); ld_len = (int32_t)sizeof o; sv_keep = 1; REAL(); k = cur;
          for (int i = 0; i < 300; i++) { run_ms(18); hb_module.draw(0); }
          jp_p[P_CUTOFF] ^= 1; PUT(cur); REAL(); sv_keep = 0; CHECK(list_new && lib_have && cur == k && jp_g[G_LOWER] == list_slot(JP_LOWER0, JP_LOWER1), "the new numbers are stored: a SAVE and a start later they are the same"); ld_len = -1; }
        printf("%s\n", fails ? "LIST TESTS FAILED" : "all list tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "pw")) {        /* PULSE WIDTH: VCO-2's own */
        int fails = 0;
        #define TICK(n_, d_) hb_module.ui(HB_EV_ENC | (HB_ENC_KNOB1 + (n_)), d_)
        /* how much of its time a pulse alone is high, by a slow note's wave: the voice itself, before the effects */
        #define PULSE(vco) do { patch_load(4); for (int j_ = 0; j_ < NP; j_++) jp_p[j_] = j_ < NS ? INIT_PATCH.p[j_] : NEW0[j_ - NS]; \
            jp_p[P_V1WAVE] = W1_PULSE; jp_p[P_V2WAVE] = W2_PULSE; jp_p[P_V1RANGE] = jp_p[P_V2RANGE] = 2; jp_p[P_V2FINE] = 64; jp_p[P_MIX1] = (vco) == 1 ? 127 : 0; jp_p[P_MIX2] = (vco) == 2 ? 127 : 0; \
            jp_p[P_CUTOFF] = 127; jp_p[P_RES] = jp_p[P_ENVMOD] = jp_p[P_HPF] = jp_p[P_ANALOG] = jp_p[P_CHMODE] = jp_p[P_REVSEND] = jp_p[P_DLYSEND] = 0; jp_p[P_ASSIGN] = AS_SOLO; jp_p[P_VDEPTH] = 0; \
            jp_p[P_LFODELAY] = jp_p[P_LFOVCO] = jp_p[P_ENVVCO] = jp_p[P_XMOD] = jp_p[P_SYNC] = 0; jp_p[P_S2] = 127; } while (0)
        #define HIGH(var) do { float sum_ = 0, n_ = 0; on(48, 100); run_ms(400); wav_n = 0; run_ms(1000); for (size_t k_ = 0; k_ < wav_n; k_ += 2) { sum_ += wav[k_] > 0; n_++; } off(48); run_ms(600); (var) = sum_ / n_; } while (0)
        float h, h1, h2;
        PULSE(1); jp_p[P_PW] = 0; HIGH(h); PULSE(1); jp_p[P_PW] = 110; HIGH(h1);
        CHECK(fabsf(h - 0.5f) < 0.03f && fabsf(h1 - 0.5f) > 0.25f, "VCO-1's width, as it was: %.2f, narrow %.2f", h, h1);
        PULSE(2); jp_p[P_PW] = 110; HIGH(h2); CHECK(fabsf(h2 - h1) < 0.02f, "=VCO-1: VCO-2 follows (%.2f)", h2);
        PULSE(2); jp_p[P_PW] = 110; jp_p[P_PWM2] = PW2_MAN; jp_p[P_PW2] = 0; HIGH(h); CHECK(fabsf(h - 0.5f) < 0.03f, "MAN at 0: a square, whatever VCO-1 has (%.2f)", h);
        PULSE(1); jp_p[P_PW] = 0; jp_p[P_PWM2] = PW2_MAN; jp_p[P_PW2] = 110; HIGH(h); CHECK(fabsf(h - 0.5f) < 0.03f, "and VCO-1 is left alone (%.2f)", h);
        PULSE(2); jp_p[P_PW] = 0; jp_p[P_PWM2] = PW2_MAN; jp_p[P_PW2] = 110; HIGH(h); CHECK(fabsf(h - h1) < 0.02f, "MAN at 110: as narrow as VCO-1's at 110 (%.2f)", h);
        PULSE(2); jp_p[P_PW] = 0; jp_p[P_PWM2] = PW2_LFO; jp_p[P_PW2] = 110; jp_p[P_LFORATE] = 90; HIGH(h); CHECK(fabsf(h - 0.5f) > 0.1f && fabsf(h - 0.5f) < fabsf(h1 - 0.5f), "LFO moves it (%.2f on average)", h);
        PULSE(2); jp_p[P_PW] = 0; jp_p[P_PWM2] = PW2_ENV; jp_p[P_PW2] = 110; jp_p[P_S1] = 127; HIGH(h); CHECK(fabsf(h - h1) < 0.05f, "the envelope too (%.2f)", h);
        jp_p[P_S1] = 0; jp_p[P_D1] = 20; HIGH(h); CHECK(fabsf(h - 0.5f) < 0.03f, "and back (%.2f)", h);
        /* the knobs */
        page = PG_PW; PULSE(2); jp_p[P_PW] = 70; jp_p[P_PWMSRC] = PWM_LFO; run_ms(600);
        CHECK(valget(&PAGES[PG_PW].k[2]) == 70, "while it follows, WIDTH 2 shows VCO-1's (%u)", valget(&PAGES[PG_PW].k[2]));
        out_ln = 0; edited = 0; TICK(2, 1); CHECK(jp_p[P_PWM2] == PW2_LFO && jp_p[P_PW2] == 71 && jp_p[P_PW] == 70 && edited, "WIDTH 2 turned: from there, as VCO-1 is moved (%u, %u)", jp_p[P_PW2], jp_p[P_PWM2]);
        CHECK(out_ln == 2 && out_log[0][0] == 9 && out_log[0][1] == 84 && out_log[1][0] == 3 && out_log[1][1] == 71, "both are sent (%u)", out_ln);
        jp_p[P_PWM2] = 0; jp_p[P_PW2] = 0; run_ms(600); out_ln = 0; TICK(3, 1);
        CHECK(jp_p[P_PWM2] == PW2_MAN && jp_p[P_PW2] == 70 && out_ln == 2, "PWM 2 turned: MAN, with VCO-1's width (%u, %u)", jp_p[P_PWM2], jp_p[P_PW2]);
        TICK(3, -1); CHECK(jp_p[P_PWM2] == PW2_VCO1 && valget(&PAGES[PG_PW].k[2]) == 70, "and back to =VCO-1");
        run_ms(600); TICK(2, -1); jp_p[P_PWM2] = 0; jp_p[P_PW2] = 0; hb_module.midi(0xB0, 3, 40); CHECK(jp_p[P_PW2] == 40 && jp_p[P_PWM2] == 0, "a CC sets only what it names");
        jp_p[P_PW2] = 0; jp_p[P_PW] = 0; run_ms(600); TICK(2, -1); CHECK(jp_p[P_PWM2] == 0 && jp_p[P_PW2] == 0, "a turn that changes nothing changes nothing");
        /* what follows is a change, also when it is the follower alone that changes */
        jp_p[P_PWMSRC] = PWM_MAN; jp_p[P_PW] = 30; jp_p[P_PWM2] = jp_p[P_PW2] = 0; run_ms(600); edited = 0; TICK(3, 1); CHECK(jp_p[P_PWM2] == PW2_MAN && jp_p[P_PW2] == 30 && edited, "=VCO-1 to MAN: the edit dot (%u)", edited);
        page = PG_ENV3; jp_p[P_A1] = 0; jp_p[P_A3] = 0; run_ms(600); edited = 0; TICK(0, 1); CHECK(jp_p[P_A3] == 1 && edited, "=ENV-1 to the shortest attack: the edit dot (%u)", edited); page = PG_PW; jp_p[P_A3] = 0;
        /* no step in the width when it takes over: the glide starts where VCO-1 is */
        PULSE(2); jp_p[P_PW] = 100; on(48, 100); run_ms(600); { float a = jcl[0].pw2_man; jp_p[P_PWM2] = PW2_MAN; jp_p[P_PW2] = 100; block(); CHECK(fabsf(jcl[0].pw2_man - a) < 0.001f, "taking over is not heard (%.3f, %.3f)", a, jcl[0].pw2_man); } off(48); run_ms(600);
        /* the page and the way to it */
        jp_p[P_PWM2] = 0; bad_text = 0; page = PG_PW; hb_module.draw(1); CHECK(!bad_text, "the page draws within the font");
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) { char b[24]; val_text(&PAGES[PG_PW].k[i], (uint8_t)j, b); if (f_text_w(0, b) > 58 || f_text_w(0, PAGES[PG_PW].k[i].label) > 58) CHECK(0, "'%s' is wider than its place", b); }
        page = PG_VCO1; { static const uint8_t WAY[6] = {PG_VCO2, PG_PW, PG_VCOMOD, PG_MIX, PG_VCO1, PG_VCO2}; int ok = 1; for (int i = 0; i < 6; i++) { hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_EDIT, 0); if (page != WAY[i]) ok = 0; } CHECK(ok, "EDIT: VCO-1, VCO-2, PULSE WIDTH, VCO MODULATOR, SOURCE MIX"); }
        page = PG_PW; hb_module.draw(1); CHECK(ledstate[HB_BTN_EDIT] == 1, "EDIT is lit on it");
        printf("%s\n", fails ? "PULSE WIDTH TESTS FAILED" : "all pulse width tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "env3")) {      /* ENV-3: pitch and pulse width have an envelope of their own */
        int fails = 0, same = 1, i;
        enum { NV_ = JP_NV };
        #define SINE3() do { PULSE(2); jp_p[P_V2WAVE] = W2_SIN; jp_p[P_ENVVCO] = 80; } while (0)
        #define FREQ(var) do { int up_ = 0; wav_n = 0; run_ms(500); for (size_t k_ = 2; k_ < wav_n; k_ += 2) up_ += wav[k_ - 2] <= 0 && wav[k_] > 0; (var) = 2.0f * (float)up_; } while (0)
        #define E(k_) valget(&PAGES[PG_ENV3].k[k_])
        float f0, f1, f;
        /* it follows: ENV-1's at every step, through a whole note, whatever its other three have */
        SINE3(); jp_p[P_A1] = 60; jp_p[P_D1] = 70; jp_p[P_S1] = 60; jp_p[P_R1] = 75; jp_p[P_D3] = 1; jp_p[P_S3] = 127; jp_p[P_R3] = 1;
        on(48, 100); for (i = 0; i < 600; i++) { if (i == 400) off(48); block(); for (int v = 0; v < NV_; v++) if (jv[v].e3 != jv[v].e1 || jv[v].st3 != jv[v].st1) same = 0; }
        CHECK(same, "=ENV-1: the same envelope, step by step"); run_ms(1500);
        /* its own: the pitch falls back while ENV-1 stays up */
        SINE3(); jp_p[P_A1] = 0; jp_p[P_S1] = 127; jp_p[P_ENVVCO] = 0; on(48, 100); run_ms(500); FREQ(f0); off(48); run_ms(600);
        jp_p[P_ENVVCO] = 80; on(48, 100); run_ms(500); FREQ(f1); off(48); run_ms(600); CHECK(f1 > 1.5f * f0, "(ENV-1 held up: %.0f Hz, without %.0f)", f1, f0);
        jp_p[P_A3] = 1; jp_p[P_D3] = 30; jp_p[P_S3] = 0; jp_p[P_R3] = 100; on(48, 100); run_ms(500); FREQ(f);
        { jp_voice_t *v = 0; for (i = 0; i < NV_; i++) if (jv[i].gate) v = &jv[i]; CHECK(fabsf(f - f0) < 3.0f && v && v->e1 > 0.99f && v->e3 < 0.01f, "ENV-3's own decay: %.0f Hz, while ENV-1 is up", f); }
        off(48); run_ms(600);
        jp_p[P_S3] = 127; on(48, 100); run_ms(500); FREQ(f); CHECK(fabsf(f - f1) < 3.0f, "its sustain (%.0f)", f);
        jp_p[P_R1] = 0; jp_p[P_R2] = 90; off(48); run_ms(200); { float e1 = 1, e3 = 0; for (i = 0; i < NV_; i++) if (jv[i].st2) { e1 = jv[i].e1; e3 = jv[i].e3; } CHECK(e1 == 0.0f && e3 > 0.3f, "its release (%.2f, ENV-1 %.2f)", e3, e1); } run_ms(3000);
        SINE3(); jp_p[P_S1] = 127; jp_p[P_A1] = 0; jp_p[P_A3] = 95; jp_p[P_S3] = 127; on(48, 100); run_ms(100); { float e = 1; for (i = 0; i < NV_; i++) if (jv[i].gate) e = jv[i].e3; CHECK(e < 0.5f, "its attack (%.2f after 0.1 s)", e); } off(48); run_ms(600);
        CHECK(par_time(1) < 0.0012f && jcl[0].a3t > 0, "1 is as good as at once");
        /* the pulse widths */
        { float h, h1; PULSE(1); jp_p[P_PWMSRC] = PWM_ENV3; jp_p[P_PW] = 110; jp_p[P_S1] = 127; HIGH(h1); jp_p[P_A3] = 1; jp_p[P_D3] = 20; jp_p[P_S3] = 0; HIGH(h);
          CHECK(fabsf(h1 - 0.5f) > 0.25f && fabsf(h - 0.5f) < 0.03f, "it moves VCO-1's width (%.2f, following %.2f)", h, h1);
          PULSE(2); jp_p[P_PWM2] = PW2_ENV; jp_p[P_PW2] = 110; jp_p[P_S1] = 0; jp_p[P_D1] = 10; jp_p[P_A3] = 1; jp_p[P_S3] = 127; HIGH(h); CHECK(fabsf(h - h1) < 0.05f, "and VCO-2's (%.2f)", h); }
        /* the filter stays ENV-1's: with nothing for ENV-3 to move, its settings are not heard */
        { double r[2]; for (i = 0; i < 2; i++) { PULSE(1); jp_p[P_CUTOFF] = 40; jp_p[P_ENVMOD] = 100; jp_p[P_D1] = 60; jp_p[P_S1] = 20; if (i) { jp_p[P_A3] = 90; jp_p[P_S3] = 127; } on(48, 100); wav_n = 0; run_ms(400); r[i] = 0; for (size_t k = 0; k < wav_n; k += 2) r[i] += (double)wav[k] * wav[k]; off(48); run_ms(800); }
          CHECK(r[0] > 0 && fabs(r[0] / r[1] - 1) < 0.08, "the filter has ENV-1 to itself (%.4f)", r[0] / r[1]); }
        /* the filter's ENV has ENV-3 for a fourth choice, in a value of its own (1.2): CC 85 and the bank are as before */
        { float o[3]; static const uint8_t W[3][2] = {{0, 0}, {0, 1}, {2, 1}};
          #define OCT(var) do { on(48, 100); run_ms(300); for (int v_ = 0; v_ < NV_; v_++) if (jv[v_].gate) (var) = jcl[0].envmod * (jcl[0].vcfenv == 2u ? jv[v_].e3 : jcl[0].vcfenv ? jv[v_].e2 : jv[v_].e1); off(48); run_ms(1500); } while (0)
          for (i = 0; i < 3; i++) { PULSE(1); jp_p[P_CUTOFF] = 40; jp_p[P_ENVMOD] = 100; jp_p[P_S1] = 0; jp_p[P_D1] = 5; jp_p[P_A3] = 1; jp_p[P_S3] = 127; jp_p[P_VCFENV] = W[i][0]; jp_p[P_VCFE3] = W[i][1]; run_ms(300); OCT(o[i]); }
          CHECK(fabsf(o[0]) < 0.1f && o[1] > 6.9f && o[2] > 6.9f, "ENV-3 opens the filter while ENV-1 is down (%.2f, %.2f), and never upside down (%.2f octaves)", o[0], o[1], o[2]);
          { double r[2]; for (i = 0; i < 2; i++) { PULSE(1); jp_p[P_CUTOFF] = 40; jp_p[P_ENVMOD] = 100; jp_p[P_S1] = 0; jp_p[P_D1] = 5; jp_p[P_A3] = 1; jp_p[P_S3] = 127; jp_p[P_VCFE3] = (uint8_t)i; on(48, 100); run_ms(200); wav_n = 0; run_ms(300); r[i] = 0; for (size_t k = 2; k < wav_n; k += 2) r[i] += fabs((double)wav[k] - wav[k - 2]); off(48); run_ms(1500); } CHECK(r[1] > 1.5 * r[0], "and it is heard (%.1f times as bright)", r[1] / r[0]); }
          for (i = 0; i < 2; i++) { PULSE(1); jp_p[P_CUTOFF] = 40; jp_p[P_ENVMOD] = 100; jp_p[P_S1] = 60; jp_p[P_D1] = 40; jp_p[P_VCFE3] = (uint8_t)i; run_ms(300); OCT(o[i]); } CHECK(o[0] > 1 && fabsf(o[0] - o[1]) < 0.01f, "while ENV-3 is =ENV-1 it sounds as ENV-1 (%.3f, %.3f)", o[0], o[1]); }
        #define EK (&PAGES[PG_VCFMOD].k[0])
        { char b[24]; const char *const SAYS[4] = {"ENV-1", "ENV-2", "-ENV-1", "ENV-3"}; int ok = 1; PULSE(1); page = PG_VCFMOD; run_ms(600); out_ln = 0;
          for (i = 0; i < 4; i++) { val_text(EK, valget(EK), b); if (strcmp(b, SAYS[i]) || jp_p[P_VCFENV] != (i < 3 ? i : 0) || jp_p[P_VCFE3] != (i == 3)) { printf("  %d: %s %u %u\n", i, b, jp_p[P_VCFENV], jp_p[P_VCFE3]); ok = 0; } hb_module.draw(1); TICK(0, 1); run_ms(400); }
          CHECK(ok && jp_p[P_VCFE3] == 1, "ENV: ENV-1, ENV-2, -ENV-1, ENV-3, and there it stops");
          CHECK(out_ln == 4 && out_log[2][0] == 85 && out_log[2][1] == 0 && out_log[3][0] == 92 && out_log[3][1] == 127, "the last is CC 92, and an older version reads ENV-1 there (%u)", out_ln);
          out_ln = 0; TICK(0, -1); CHECK(jp_p[P_VCFENV] == 2 && !jp_p[P_VCFE3] && out_ln == 2, "and back"); TICK(0, 1); run_ms(400); hb_module.midi(0xB0, 85, 64); CHECK(jp_p[P_VCFENV] == 1 && !jp_p[P_VCFE3], "CC 85 has the last word when it comes last");
          hb_module.midi(0xB0, 92, 127); CHECK(jp_p[P_VCFE3] == 1 && valget(EK) == 3, "CC 92"); hb_module.midi(0xB0, 92, 0); CHECK(!jp_p[P_VCFE3], "and off");
          bad_text = 0; TICK(0, 3); run_ms(400); hb_module.draw(1); CHECK(!bad_text && f_text_w(1, "-ENV-1") >= f_text_w(1, "ENV-3"), "the page draws within the font"); }
        /* ENV KEY and a new attack in SOLO TR, as ENV-1 */
        { float e[2]; for (i = 0; i < 2; i++) { SINE3(); jp_p[P_ENVKF] = 127; jp_p[P_A3] = 1; jp_p[P_D3] = 80; jp_p[P_S3] = 0; on(i ? 84 : 36, 100); run_ms(150); for (int v = 0; v < NV_; v++) if (jv[v].gate) e[i] = jv[v].e3; off(i ? 84 : 36); run_ms(1500); } CHECK(e[1] < 0.7f * e[0], "ENV KEY shortens it up the keys (%.2f, %.2f)", e[0], e[1]); }
        for (i = 0; i < 2; i++) { float a = 0, b = 0; SINE3(); jp_p[P_ASSIGN] = i ? AS_SOLO_TR : AS_SOLO; jp_p[P_A3] = 1; jp_p[P_D3] = 70; jp_p[P_S3] = 0; on(48, 100); run_ms(400); for (int v = 0; v < NV_; v++) if (jv[v].gate) a = jv[v].e3; on(50, 100); run_ms(8); for (int v = 0; v < NV_; v++) if (jv[v].gate) b = jv[v].e3; off(50); off(48); run_ms(800);
          CHECK(a < 0.05f && (i ? b > 0.5f : b < 0.05f), i ? "SOLO TR: a new attack" : "SOLO: it goes on"); }
        /* the knobs */
        SINE3(); page = PG_ENV3; jp_p[P_A1] = 30; jp_p[P_D1] = 40; jp_p[P_S1] = 50; jp_p[P_R1] = 60; run_ms(600);
        { char b[24]; val_text(&PAGES[PG_ENV3].k[0], E(0), b); CHECK(!strcmp(b, "=ENV-1") && E(1) == 40 && E(2) == 50 && E(3) == 60, "while it follows: '%s' and ENV-1's values", b); val_text(&PAGES[PG_ENV1].k[0], 30, b); CHECK(b[0] != '=', "(ENV-1's own page: '%s')", b); }
        out_ln = 0; edited = 0; TICK(1, 1); CHECK(jp_p[P_A3] == 30 && jp_p[P_D3] == 41 && jp_p[P_S3] == 50 && jp_p[P_R3] == 60 && edited, "DECAY turned: all four from where ENV-1 is (%u %u %u %u)", jp_p[P_A3], jp_p[P_D3], jp_p[P_S3], jp_p[P_R3]);
        { int sent = 0; for (i = 0; i < (int)out_ln; i++) sent |= (out_log[i][0] == 80 && out_log[i][1] == 30) | (out_log[i][0] == 82 && out_log[i][1] == 50) << 1 | (out_log[i][0] == 83 && out_log[i][1] == 60) << 2 | (i == 3 && out_log[i][0] == 81 && out_log[i][1] == 41) << 3; CHECK(out_ln == 4 && sent == 15, "all four are sent (%u)", out_ln); }
        CHECK(jp_p[P_A1] == 30 && jp_p[P_D1] == 40, "ENV-1 is left alone");
        for (i = 0; i < 40; i++) { TICK(0, -1); run_ms(400); } { char b[24]; val_text(&PAGES[PG_ENV3].k[0], E(0), b); CHECK(jp_p[P_A3] == 0 && !strcmp(b, "=ENV-1") && E(1) == 40, "ATTACK all the way down: it follows again"); }
        SINE3(); jp_p[P_A1] = 30; run_ms(600); TICK(0, 1); CHECK(jp_p[P_A3] == 31 && jp_p[P_D3] == jp_p[P_D1], "ATTACK turned: from ENV-1's (%u)", jp_p[P_A3]);
        SINE3(); jp_p[P_A1] = 0; run_ms(600); TICK(2, 1); CHECK(jp_p[P_A3] == 1 && jp_p[P_S3] == jp_p[P_S1] + 1, "ENV-1 at once: 1 is the shortest of its own (%u)", jp_p[P_A3]);
        SINE3(); jp_p[P_A1] = 30; jp_p[P_D1] = 9; run_ms(600); out_ln = 0; TICK(0, -1); CHECK(!jp_p[P_A3] && jp_p[P_D3] == 64 && !out_ln, "ATTACK further down than =ENV-1: nothing");
        hb_module.midi(0xB0, 81, 99); CHECK(jp_p[P_D3] == 99 && !jp_p[P_A3], "a CC sets only what it names");
        /* taking over in the middle of a note */
        SINE3(); jp_p[P_S1] = 80; page = PG_ENV3; on(48, 100); run_ms(900); { float a = 0, b = 0; for (i = 0; i < NV_; i++) if (jv[i].gate) a = jv[i].e3; TICK(3, 1); block(); for (i = 0; i < NV_; i++) if (jv[i].gate) b = jv[i].e3; CHECK(a > 0.5f && fabsf(a - b) < 0.002f, "taking over is not heard (%.4f, %.4f)", a, b); } off(48); run_ms(600);
        /* the page */
        bad_text = 0; hb_module.draw(1); CHECK(!bad_text, "the page draws within the font");
        page = PG_LFO; { static const uint8_t WAY[4] = {PG_ENV1, PG_ENV2, PG_ENV3, PG_ENV1}; int ok = 1; for (i = 0; i < 4; i++) { hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_ENV, 0); if (page != WAY[i]) ok = 0; } CHECK(ok, "ENV: ENV-1, ENV-2, ENV-3"); }
        page = PG_ENV3; hb_module.draw(1); CHECK(ledstate[HB_BTN_ENV] == 1, "ENV is lit on it");
        printf("%s\n", fails ? "ENV-3 TESTS FAILED" : "all ENV-3 tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "flanger")) {   /* FLANGER and PHASER: first by themselves, fed with known signals, then in the synth */
        int fails = 0, i, m;
        enum { BN = 256 };
        static float a[2][BN], in[BN]; uint32_t rs = 1; float ph = 0;
        #define FLSET(m_, r_, d_, f_) do { jp_p[P_FLMODE] = (m_); jp_p[P_FLRATE] = (r_); jp_p[P_FLDEPTH] = (d_); jp_p[P_FLFB] = (f_); } while (0)
        #define FLOFF() do { FLSET(0, 44, 90, 96); for (int b_ = 0; b_ < 20; b_++) { memset(a, 0, sizeof a); flanger(0, a[0], a[1], BN); } } while (0)
        #define NOISE() do { for (int k_ = 0; k_ < BN; k_++) { rs = rs * 1664525u + 1013904223u; in[k_] = (float)(int32_t)rs / 2147483648.0f * 0.5f; } } while (0)
        #define SINE(f_) do { for (int k_ = 0; k_ < BN; k_++) { in[k_] = 0.5f * sinf(6.2831853f * ph); ph += (float)(f_) / 44100.0f; if (ph >= 1) ph -= 1; } } while (0)
        #define RUN() do { memcpy(a[0], in, sizeof in); memcpy(a[1], in, sizeof in); flanger(0, a[0], a[1], BN); } while (0)
        /* OFF, before and after: what goes in comes out */
        NOISE(); RUN(); CHECK(!memcmp(a[0], in, sizeof in) && !memcmp(a[1], in, sizeof in), "OFF: bit for bit");
        for (m = 1; m < 3; m++) {
            const char *N = N_FL[m]; float g[2];
            FLSET(m, 60, 100, 110); for (i = 0; i < 100; i++) { NOISE(); RUN(); } CHECK(memcmp(a[0], in, sizeof in) && memcmp(a[0], a[1], sizeof in), "%s: heard, and in stereo from one side's sound", N);
            FLSET(0, 60, 100, 110); for (i = 0; i < 6; i++) { NOISE(); RUN(); } CHECK(!fl[0].on && !memcmp(a[0], in, sizeof in) && !memcmp(a[1], in, sizeof in), "%s: turned off, bit for bit again", N);
            /* standing still, without feedback: a notch where it should be, and none beside it */
            for (i = 0; i < 2; i++) { double e = 0, e0 = 0; float f = m == 1 ? 0.5f * 44100.0f / (0.00035f * 44100.0f * powf(2, 2.16f)) : 700.0f; FLOFF(); FLSET(m, 0, 0, 64); f *= i ? 2.0f : 1.0f; if (m == 2 && i) f = 700.0f * 1.73f;
                for (int b = 0; b < 200; b++) { SINE(f); RUN(); if (b > 60) for (int k = 0; k < BN; k++) { e += a[0][k] * a[0][k]; e0 += in[k] * in[k]; } } g[i] = (float)(10 * log10(e / e0)); }
            CHECK(g[0] < -25.0f && g[1] > 1.0f && g[1] < 3.5f, "%s: %.0f dB in the notch, %+.1f dB beside it", N, g[0], g[1]);
            /* the sweep keeps the time RATE says */
            for (i = 0; i < 2; i++) { float lo = 1e9f, hi = -1e9f, was = 0; int up = 0, n = 0; FLOFF(); FLSET(m, i ? 127 : 64, 127, 64); for (int b = 0; b < 172 * 12; b++) { NOISE(); RUN(); if (fl[0].c[0] < lo) lo = fl[0].c[0]; if (fl[0].c[0] > hi) hi = fl[0].c[0]; if (b && (fl[0].c[0] > was) != up) { up = !up; n++; } was = fl[0].c[0]; }
                float hz = (float)n / 2 / 12, want = 0.03f * powf(2, (i ? 127 : 64) * 8.06f / 127); CHECK(fabsf(hz - want) < 0.13f + want * 0.03f && (m == 1 ? lo > 14 && lo < 18 && hi > 270 && hi < 312 : lo > -0.98f && lo < -0.95f && hi > -0.70f && hi < -0.60f), "%s: RATE %d is %.2f Hz (%.2f), from %.2f to %.2f", N, i ? 127 : 64, hz, want, lo, hi); }
            /* every corner: no howl, no DC, about as loud as without, and quiet soon after */
            { float worst = 0, dc = 0, lo = 9, hi = 0, tail = 0; int tiny = 0;
              for (int c = 0; c < 12; c++) { double e = 0, e0 = 0, s = 0; int n = 0; FLOFF(); FLSET(m, c & 1 ? 127 : 0, c & 2 ? 127 : 0, c / 4 == 0 ? 0 : c / 4 == 1 ? 64 : 127);
                  for (int b = 0; b < 350; b++) { NOISE(); RUN(); for (int k = 0; k < BN; k++) for (int q = 0; q < 2; q++) { float v = a[q][k]; if (fabsf(v) > worst) worst = fabsf(v); e += v * v; e0 += in[k] * in[k]; s += v; n++; } }
                  dc = fmaxf(dc, (float)fabs(s / n)); lo = fminf(lo, (float)sqrt(e / e0)); hi = fmaxf(hi, (float)sqrt(e / e0));
                  memset(in, 0, sizeof in); for (int b = 0; b < 1000; b++) { RUN(); if (b == 170) for (int k = 0; k < BN; k++) if (fabsf(a[0][k]) > tail) tail = fabsf(a[0][k]); }
                  for (int q = 0; q < 2; q++) { for (int k = 0; k < (int)FL_N; k++) if (m == 1 && fpclassify(fl[0].line[q][k]) == FP_SUBNORMAL) tiny++; for (int k = 0; k < 6; k++) if (fpclassify(fl[0].ap[q][k]) == FP_SUBNORMAL) tiny++; } }
              CHECK(worst < 3.0f && dc < 0.01f, "%s, every corner: no howl (at most %.2f for 0.50 in), no DC (%.4f)", N, worst, dc); CHECK(lo > 0.75f && hi < 1.35f, "%s: %.2f to %.2f times as loud as without", N, lo, hi);
              CHECK(tail < 1e-5f && !tiny, "%s: quiet a second after (%.1e), no numbers too small to be numbers", N, tail); }
        }
        /* F.BACK is heard wherever it stands, and as much to the left as to the right (in 1.1 the effect all but went away at -50). Standing still: how far it is from top to bottom */
        for (m = 1; m < 3; m++) { float dp[2][64], least = 99, off = 0; int at = 0;
            for (i = 0; i < 64; i += 7) for (int q = 0; q < 2; q++) { static float h[256 * 24]; float hi = -99, lo = 99; FLOFF(); FLSET(m, 0, 0, q ? 64 + i : 64 - i); memset(in, 0, sizeof in); for (int b = 0; b < 120; b++) RUN();
                for (int b = 0; b < 24; b++) { in[0] = b ? 0.0f : 1.0f; RUN(); memcpy(h + b * BN, a[0], sizeof in); }
                for (int f = 0; f < 200; f++) { double w_ = 6.2831853 * 60 * pow(2, f * 6.0 / 200) / 44100, re = 0, im = 0; for (int k = 0; k < 256 * 24; k++) { re += h[k] * cos(w_ * k); im -= h[k] * sin(w_ * k); } float g_ = (float)(10 * log10(re * re + im * im + 1e-9)); if (g_ > hi) hi = g_; if (g_ < lo) lo = g_; }
                dp[q][i] = hi - lo; if (hi - lo < least) { least = hi - lo; at = q ? i : -i; } }
            for (i = 7; i < 64; i += 7) off = fmaxf(off, fabsf(fminf(dp[0][i], 30) - fminf(dp[1][i], 30)));
            CHECK(least > 12.0f, "%s: F.BACK is heard in every place, at least %.1f dB from top to bottom (at %+d)", N_FL[m], least, at); CHECK(off < 4.0f, "%s: and as much to the left as to the right (%.1f dB apart)", N_FL[m], off); }
        { float steady = 0, turn_ = 0, was = 0; FLOFF(); FLSET(1, 30, 40, 100); for (i = 0; i < 1200; i++) { jp_p[P_FLFB] = (uint8_t)(i < 300 ? 100 : i < 600 ? 28 : i < 800 ? 63 : 65); SINE(200); RUN(); for (int k = 0; k < BN; k++) { float d = fabsf(a[0][k] - was); was = a[0][k]; int q = i < 300 ? i : i < 600 ? i - 300 : i < 800 ? i - 600 : i - 800; if (i < 20) continue; if (q < 20) { if (d > turn_) turn_ = d; } else if (d > steady) steady = d; } }
          CHECK(turn_ < 1.3f * steady, "F.BACK turned past its middle does not click (steps of %.3f, by itself %.3f)", turn_, steady); }
        /* a knob turned to its middle or its end gets there: not nearer and nearer for ever, in numbers too small to be numbers */
        for (m = 1; m < 3; m++) { FLOFF(); FLSET(m, 44, 90, 127); for (i = 0; i < 20; i++) { NOISE(); RUN(); } FLSET(m, 44, 0, 64); for (i = 0; i < 1500; i++) { NOISE(); RUN(); } CHECK(fl[0].fb == 0.0f && fl[0].dep == 0.0f, "%s: F.BACK 0 and DEPTH 0 are 0 (%g, %g)", N_FL[m], fl[0].fb, fl[0].dep); }
        /* turned on, changed and turned off in the middle of a note: no step in the wave larger than it has by itself */
        { static const uint8_t SEQ_[6] = {1, 0, 2, 1, 2, 0}; float steady = 0, change = 0, was = 0; int b = 0; FLOFF(); jp_p[P_FLRATE] = 30; jp_p[P_FLFB] = 120;
          for (i = 0; i < 6; i++) { jp_p[P_FLMODE] = SEQ_[i]; for (int q = 0; q < 170; q++, b++) { SINE(200); RUN(); for (int k = 0; k < BN; k++) { float d = fabsf(a[0][k] - was); was = a[0][k]; if (b < 2) continue; if (q < 12) { if (d > change) change = d; } else if (d > steady) steady = d; } } }
          CHECK(change < 1.3f * steady, "a change of MODE does not click (steps of %.3f, by itself %.3f)", change, steady); }
        /* in the synth */
        FLOFF(); patch_load(4); jp_p[P_REVSEND] = jp_p[P_DLYSEND] = 0; jp_p[P_CHMODE] = 0; on(48, 100); on(55, 100); run_ms(600);
        for (m = 0; m < 3; m++) { double e = 0; jp_p[P_FLMODE] = (uint8_t)m; run_ms(300); wav_n = 0; run_ms(2000); for (size_t k = 0; k < wav_n; k++) e += (double)wav[k] * wav[k]; ph = m ? ph : (float)sqrt(e); CHECK(!m || (sqrt(e) > 0.6 * ph && sqrt(e) < 1.6 * ph), "%s in a sound: %.2f times as loud", N_FL[m], sqrt(e) / ph); }
        off(48); off(55); jp_p[P_FLMODE] = 0; run_ms(1500);
        { static const uint8_t V[4] = {0, 44, 90, 96}; int ok = 1; patch_load(4); for (i = 0; i < 4; i++) if (jp_p[P_FLMODE + i] != V[i]) ok = 0; CHECK(ok, "a sound from before 1.1: OFF, and something to hear once it is on"); }
        page = PG_FLANGER; { char b[24]; val_text(&PAGES[page].k[3], 64, b); CHECK(!strcmp(b, "0"), "FEEDBACK is 0 in its middle ('%s')", b); }
        bad_text = 0; for (m = 0; m < 3; m++) { jp_p[P_FLMODE] = (uint8_t)m; hb_module.draw(1); } CHECK(!bad_text, "the page draws within the font");
        for (i = 0; i < 4; i++) for (int j = 0; j < 3; j++) { char b[24]; val_text(&PAGES[PG_FLANGER].k[i], (uint8_t)j, b); if (f_text_w(0, b) > 58 || f_text_w(0, PAGES[PG_FLANGER].k[i].label) > 58) CHECK(0, "'%s' or '%s' is wider than its place", b, PAGES[PG_FLANGER].k[i].label); }
        page = PG_VCO1; { static const uint8_t WAY[6] = {PG_CHORUS, PG_FLANGER, PG_DELAY, PG_REVERB, PG_LOWCOMP, PG_CHORUS}; int ok = 1; for (i = 0; i < 6; i++) { hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0); if (page != WAY[i]) ok = 0; } CHECK(ok, "FX: CHORUS, FLANGER, DELAY, REVERB, LOW COMP"); }
        page = PG_FLANGER; hb_module.draw(1); CHECK(ledstate[HB_BTN_FX] == 1, "FX is lit on it");
        printf("%s\n", fails ? "FLANGER TESTS FAILED" : "all flanger tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "revdemo")) {   /* revdemo OUT: a phrase and a chord dry, then ROOM, HALL, PLATE */
        static const uint8_t T[4] = {RV_OFF, RV_ROOM, RV_HALL, RV_PLATE};
        static const int PH[8] = {60, 63, 67, 70, 72, 70, 67, 63};
        for (int t = 0; t < 4; t++) {
            jp_g[G_REVTYPE] = T[t];
            patch_load(pn("ARP PLUCK")); jp_p[P_REVSEND] = 70; run_ms(200);
            for (int i = 0; i < 8; i++) { on(PH[i], 100); run_ms(150); off(PH[i]); run_ms(100); }
            run_ms(900);
            patch_load(pn("POLY SWEEP")); run_ms(100);
            on(48, 90); on(55, 90); on(58, 90); on(63, 90); run_ms(1600);
            off(48); off(55); off(58); off(63); run_ms(2600);
        }
        wav_write(argv[2]);
        return 0;
    } else if (!strcmp(argv[1], "reverb")) {    /* the reverb: its tail, OFF, stable at the longest TIME, the FX
                                                 * button, CC 91, and the sounds and settings from before it */
        int fails = 0;
        float tail[4];
        static const uint8_t TYPES[4] = {RV_OFF, RV_ROOM, RV_HALL, RV_PLATE};
        for (int t = 0; t < 4; t++) {           /* a short pluck, then how loud 1 s after it */
            patch_load(pn("ARP PLUCK")); jp_p[P_DLYSEND] = 0; jp_p[P_REVSEND] = 90; jp_g[G_REVTYPE] = TYPES[t]; jp_g[G_REVTIME] = 70;
            run_ms(3000);
            on(60, 110); run_ms(60); off(60); run_ms(300);
            size_t a = wav_n; run_ms(300);
            double e = 0; for (size_t i = a; i < wav_n; i++) e += (double)wav[i] * wav[i];
            tail[t] = (float)sqrt(e / (double)(wav_n - a));
        }
        CHECK(tail[0] < 2.0f, "OFF: silence 0.3 s after a pluck (%.1f)", tail[0]);
        CHECK(tail[1] > 20.0f && tail[2] > tail[1] && tail[3] > 20.0f, "ROOM / HALL / PLATE: a tail (%.0f %.0f %.0f)",
              tail[1], tail[2], tail[3]);
        patch_load(pn("ARP PLUCK")); jp_p[P_DLYSEND] = 0; jp_p[P_REVSEND] = 0; jp_g[G_REVTYPE] = RV_HALL; run_ms(9000);
        on(60, 110); run_ms(60); off(60); run_ms(300);
        { size_t a = wav_n; run_ms(300); double e = 0; for (size_t i = a; i < wav_n; i++) e += (double)wav[i] * wav[i];
          CHECK(sqrt(e / (double)(wav_n - a)) < 2.0, "AMOUNT 0: no tail"); }
        patch_load(pn("SPACE STRING")); jp_p[P_REVSEND] = 127; jp_g[G_REVTIME] = 127; jp_g[G_REVTONE] = 127;
        on(48, 127); on(55, 127); on(60, 127); on(64, 127); run_ms(20000);
        peak = 0; run_ms(3000);
        CHECK(peak < 32767.0f, "8 s HALL, full amount, 20 s of a chord: no runaway (peak %.0f)", peak);
        off(48); off(55); off(60); off(64); run_ms(40000);
        peak = 0; run_ms(1000);
        CHECK(peak < 50.0f, "and it dies away (peak %.0f after 40 s)", peak);
        page = PG_VCO1;
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0);
        CHECK(page == PG_CHORUS, "FX: CHORUS");
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0);
        CHECK(page == PG_FLANGER, "FX again: FLANGER"); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0);
        CHECK(page == PG_DELAY, "FX again: DELAY");
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0);
        CHECK(page == PG_REVERB, "FX again: REVERB");
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0);
        CHECK(page == PG_LOWCOMP, "FX again: LOW COMP");
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0);
        CHECK(page == PG_CHORUS, "and back");
        hb_module.midi(0xB0, 91, 127);
        CHECK(jp_p[P_REVSEND] == 127, "CC 91: the amount (%u)", jp_p[P_REVSEND]);
        /* an older version's banks: its untouched factory sounds give way to the new list; the user's own stay in
         * their slots, or move to the first free one where the list now is. Both kinds of old bank. */
        for (int kind = 0; kind < 2; kind++) {
            static struct { uint32_t magic; uint8_t p[128][60]; } ob;
            static struct { uint32_t magic; uint8_t p[128][61]; } nb;
            int pl = kind ? 48 : 49;
            ob.magic = LIB_MAGIC_PREV; nb.magic = LIB_MAGIC_171;
            for (int bk = 0; bk < 2; bk++) {
                for (int i = 0; i < 128; i++) {
                    uint8_t *d = kind ? ob.p[i] : nb.p[i];
                    int n = bk * 128 + i;
                    jp_patch_t q;
                    if (n < (int)OLD_FACTORY) { memcpy(q.p, OLD_LIST[n].p, 49); q.p[P_DLYSEND] = 0; memcpy(q.name, OLD_LIST[n].name, 12); } else user_patch(&q, (uint32_t)n);
                    if (n == 9) q.p[P_CUTOFF] = 7;          /* an edited factory sound, under the new list */
                    if (n == 99) q.p[P_CUTOFF] = 8;         /* one after it */
                    if (n == 199) { q.p[P_CUTOFF] = 9; memcpy(q.name, "MY OWN 200\0", 12); }
                    memcpy(d, q.p, (size_t)pl); memcpy(d + pl, q.name, 12);
                }
                if (kind) memcpy(fbank[bk], &ob, sizeof ob); else memcpy(fbank[bk], &nb, sizeof nb);
                fbank_len[bk] = (int32_t)(kind ? sizeof ob : sizeof nb);
            }
            start();
            int same = 1;
            for (uint32_t i = 0; i < JP_FACTORY; i++) if (i != 99 && memcmp(&lib[i], &FACTORY[i], sizeof(jp_patch_t))) same = 0;
            CHECK(same, "old banks (%s): the new list on 1..%u", kind ? "60 B" : "61 B", JP_FACTORY);
            CHECK(lib[JP_FACTORY].p[P_CUTOFF] == 7 && !memcmp(lib[JP_FACTORY].name, OLD_LIST[9].name, 12), "the edited sound 10 moved to %u (%.12s)", JP_FACTORY + 1u, lib[JP_FACTORY].name);
            CHECK(lib[99].p[P_CUTOFF] == 8 && lib[199].p[P_CUTOFF] == 9, "the user's 100 and 200 where they were");
            CHECK(slot_free(JP_FACTORY + 1u) && slot_free(240) && slot_free(255), "the rest free (%.12s)", lib[240].name);
            fbank_writes[0] = fbank_writes[1] = 0;
            patch_load(199); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
            CHECK(fbank_writes[0] == 1 && fbank_writes[1] == 1, "the first save writes both banks anew");
            start();
            CHECK(!lib_old && lib[JP_FACTORY].p[P_CUTOFF] == 7 && lib[199].p[P_CUTOFF] == 9, "and they come back");
            fbank_len[0] = fbank_len[1] = -1;
        }
        start();
        /* the settings from before REVERB: kept, the reverb at its defaults */
        {
            static jp_settings_prev_t o;
            memset(&o, 0, sizeof o);
            o.magic = SET_MAGIC_PREV;
            for (int i = 0; i < (int)NG_PREV; i++) o.g[i] = jp_g[i];
            o.g[G_TEMPO] = 133; o.cur = 7; o.octave = 3;
            memcpy(ld_buf, &o, sizeof o); ld_len = (int32_t)sizeof o;
            jp_g[G_REVTYPE] = RV_OFF;
            start();
            CHECK(jp_g[G_TEMPO] == 133 && cur == 0 && octave == 3, "old settings: kept, but sound 1 (tempo %u, sound %u)", jp_g[G_TEMPO], cur + 1u);
            CHECK(jp_g[G_REVTYPE] == RV_HALL && jp_g[G_REVTIME] == 80, "and the reverb at HALL (%u)", jp_g[G_REVTYPE]);
            ld_len = -1;
        }
        /* the settings of the list of 80, before LOW COMP: everything kept, the sound too */
        {
            static jp_settings_80_t o;
            memset(&o, 0, sizeof o);
            o.magic = SET_MAGIC_80;
            for (int i = 0; i < (int)NG_80; i++) o.g[i] = jp_g[i];
            o.g[G_TEMPO] = 91; o.g[G_REVTYPE] = RV_PLATE; o.cur = 52; o.octave = 1; o.seq[3] = 44; o.dk[2][7] = 33;
            memcpy(ld_buf, &o, sizeof o); ld_len = (int32_t)sizeof o;
            jp_g[G_LOWC] = 99; jp_g[G_LOWCDR] = 0;
            start();
            CHECK(jp_g[G_TEMPO] == 91 && jp_g[G_REVTYPE] == RV_PLATE && cur == 52 && octave == 1 && jp_seq[3] == 44
                  && jp_dk[2][7] == 33, "the settings before LOW COMP: all kept (sound %u)", cur + 1u);
            CHECK(jp_g[G_LOWC] == 0 && jp_g[G_LOWCDR] == 1, "and LOW COMP off");
            ld_len = -1; start();
        }
        /* LOW COMP */
        {
            float lo[3]; static const uint8_t AMT[3] = {0, 64, 127};
            patch_load(pn("BASS EIGHT")); jp_g[G_REVTYPE] = RV_OFF; run_ms(300);
            for (int t = 0; t < 3; t++) {
                jp_g[G_LOWC] = AMT[t]; run_ms(500);
                on(33, 100); run_ms(500); size_t a = wav_n; run_ms(1000);
                double e = 0; for (size_t i = a; i < wav_n; i++) e += (double)wav[i] * wav[i];
                lo[t] = (float)(10 * log10(e / (double)(wav_n - a))); if (t == 2) CHECK(meter_pos() < 12 && meter_pos() > 0, "the meter moves (%u of 12)", meter_pos());
                off(33); run_ms(400);
            }
            CHECK(lo[1] > lo[0] + 3 && lo[2] > lo[1] + 1, "a held bass note: %+.1f dB at half, %+.1f dB at full", lo[1] - lo[0], lo[2] - lo[0]);
            jp_g[G_LOWC] = 0; run_ms(600); CHECK(meter_pos() == 12 && lc_amt == 0.0f, "off: at rest");
            jp_g[G_VOICES] = VO_16; patch_load(pn("LO STRINGS")); jp_g[G_LOWC] = 127; jp_g[G_LOWCDR] = 1; jp_g[G_PLAYMODE] = PM_DRUMS; jp_seq_play = 1;
            for (int i = 0; i < 16; i++) on(24 + i * 2, 127);
            run_ms(1000); peak = 0; run_ms(4000);
            CHECK(peak < 32767.0f, "16 low voices and the drums through it at full: no overflow (%.0f)", peak);
            jp_seq_play = 0; for (int i = 0; i < 16; i++) off(24 + i * 2);
            page = PG_REVERB; hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0); CHECK(page == PG_LOWCOMP, "FX after REVERB: LOW COMP");
            jp_g[G_LOWC] = 50; hb_module.ui(HB_EV_ENC | HB_ENC_KNOB4, 1); hb_module.ui(HB_EV_ENC | HB_ENC_KNOB3, -1);
            CHECK(jp_g[G_LOWC] == 50, "no knob under the meter");
        }
        printf("%s\n", fails ? "REVERB TESTS FAILED" : "all reverb tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "bassdemo")) {  /* bassdemo OUT: the default sequence on three basses, dry, then ITALO BASS in the hall */
        static const char *const N[4] = {"ITALO BASS", "PLUCK BASS", "SUB BASS", "ITALO BASS"};
        jp_g[G_TEMPO] = 78; jp_g[G_PLAYMODE] = PM_SEQ; jp_g[G_REVTYPE] = RV_HALL; jp_g[G_REVTIME] = 80;
        for (int i = 0; i < 4; i++) { patch_load(pn(N[i])); jp_p[P_REVSEND] = i == 3 ? 80 : 0; jp_seq_play = 1; run_ms(4068); jp_seq_play = 0; run_ms(i == 3 ? 2500 : 500); }
        wav_write(argv[2]);
        return 0;
    } else if (!strcmp(argv[1], "meter")) {     /* meter DIR: the LOW COMP page, off and working */
        patch_load(pn("BASS EIGHT")); page = PG_LOWCOMP; hb_module.draw(1); snprintf(path, sizeof path, "%s/m0.ppm", argv[2]); ppm(path);
        jp_g[G_LOWC] = 80; on(33, 110); run_ms(900); hb_module.draw(1); snprintf(path, sizeof path, "%s/m1.ppm", argv[2]); ppm(path);
        return 0;
    } else if (!strcmp(argv[1], "cutoff")) {    /* cutoff DIR: ALGORITHM on the first page: the sound's cutoff, and it shows */
        int fails = 0; static uint16_t was[240 * 28]; int moved = 0, shown = 0;
        patch_load(pn("ITALO BASS")); page = PG_VCO1; hb_module.draw(1);
        for (int i = 0; i < 12; i++) {
            int v = jp_p[P_CUTOFF]; memcpy(was, fb + 240 * 212, sizeof was);
            hb_module.ui(HB_EV_ENC | HB_ENC_ALGORITHM, 1); run_ms(320); hb_module.draw(0);
            moved += jp_p[P_CUTOFF] == v + 1; shown += memcmp(was, fb + 240 * 212, sizeof was) != 0;
        }
        CHECK(moved == 12 && shown >= 9, "ALGORITHM: every click moves the cutoff (%d of 12), and it shows (%d; 0..127 is shown as 0.0..10.0)", moved, shown);
        snprintf(path, sizeof path, "%s/c0.ppm", argv[2]); ppm(path);
        run_ms(1500); hb_module.draw(0); CHECK(!(msg && H->ms() < msg_until), "and the line comes back");
        page = PG_VCF; msg = 0; hb_module.ui(HB_EV_ENC | HB_ENC_ALGORITHM, 1); CHECK(!msg, "not on the VCF page");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "splash")) {    /* splash DIR: the picture at start, gone after its time or at a touch */
        int fails = 0; static uint16_t pic[240 * 240];
#ifdef JP_SPLASH
        start(); run_ms(100); hb_module.draw(1); memcpy(pic, fb, sizeof pic);
        snprintf(path, sizeof path, "%s/splash.ppm", argv[2]); ppm(path);
        CHECK(splash_on == 2, "the picture at start");
        { int bad = 0; for (int i = 0; i < 240 * 240; i++) if (pic[i] != SPLASH_PAL[SPLASH[i]]) bad++; CHECK(!bad, "every pixel of it (%d wrong)", bad); }
        run_ms(1500); hb_module.draw(0); CHECK(!memcmp(pic, fb, sizeof pic), "still there after 1.6 s");
        run_ms(900); hb_module.draw(0); CHECK(!splash_on && memcmp(pic, fb, sizeof pic), "then the first page"); memcpy(pic, fb, sizeof pic);
        hb_module.draw(1); CHECK(!memcmp(pic, fb, sizeof pic), "all of it");
        start(); run_ms(50); hb_module.draw(1); size_t a = wav_n; on(60, 100); run_ms(100); hb_module.draw(0);
        float pk = 0; for (size_t i = a; i < wav_n; i++) if (abs(wav[i]) > pk) pk = (float)abs(wav[i]);
        CHECK(!splash_on && pk > 300, "a key at once: it sounds (%.0f) and the picture goes", pk);
#else
        (void)pic; printf("no picture in this build\n");
#endif
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "touch")) {     /* touch: how much louder a firm press is than a soft one, in every sound; the peak of a hard chord */
        int fails = 0; jp_g[G_REVTYPE] = RV_OFF; jp_g[G_LOWC] = 0;
        for (int i = 0; i < (int)JP_FACTORY; i++) {
            static const int VEL[3] = {45, 80, 120}; double e[3]; float pk; char nm[13] = {0}; memcpy(nm, FACTORY[i].name, 12); int lo = !strstr(nm, "BASS") ? 60 : 36;
            for (int k = 0; k < 3; k++) {
                patch_load((uint32_t)i); jp_p[P_DLYSEND] = 0; jp_p[P_ANALOG] = 0; run_ms(2500);
                size_t a = wav_n; e[k] = 0; on(lo, VEL[k]); run_ms(1200); for (size_t j = a; j < wav_n; j++) e[k] += (double)wav[j] * wav[j]; e[k] = 10 * __builtin_log10(e[k] + 1); off(lo); run_ms(1500);
                wav_n = 0;
            }
            peak = 0; { static const int CH[4] = {48, 60, 64, 67}; for (int k = 0; k < 4; k++) on(CH[k], 127); run_ms(900); for (int k = 0; k < 4; k++) off(CH[k]); run_ms(300); } pk = peak; wav_n = 0;
            printf("%-13s vca %3d vcf %2d  45>80 %4.1f dB  45>120 %4.1f dB  e80 %.1f  chord %.1f dBFS\n", nm, FACTORY[i].p[P_VCAVEL], FACTORY[i].p[P_VCFVEL], e[1] - e[0], e[2] - e[0], e[1], 20 * __builtin_log10(pk / 32767.0 + 1e-9));
            if (FACTORY[i].p[P_VCAVEL] >= 60 && e[2] - e[0] < 2.0) { fails++; printf("FAIL: too little\n"); }
        }
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "keylights")) { /* LIGHTS > KEYS: what each choice lights, with one key held; on SEQUENCER its steps */
        int fails = 0;
        static const int LIT[5] = {0, 1, 1, 1, 26}, DIMMED[5] = {0, 0, 0, 26, 0}, HELD[5] = {0, 1, 1, 1, 0};
        for (int m = 0; m < 5; m++) {
            page = PG_LIGHTS; jp_g[G_KEYLT] = (uint8_t)m; hb_module.ui(HB_EV_KEY_DOWN | 5, 90); hb_module.draw(0);
            int a = 0, b = 0; for (int k = 0; k < 27; k++) { a += ledstate[HB_LED_KEY(k)] == 1; b += ledstate[HB_LED_KEY(k)] == 2; }
            CHECK(a == LIT[m] && b == DIMMED[m] && ledstate[HB_LED_KEY(5)] == HELD[m], "%s: %d lit, %d dim", N_KEYLT[m], a, b);
            hb_module.ui(HB_EV_KEY_UP | 5, 0); hb_module.draw(0);
        }
        { int a = 0; for (int k = 0; k < 27; k++) a += ledstate[HB_LED_KEY(k)] == 1; CHECK(a == 27, "ALL, nothing held: all %d", a); }
        page = PG_DRUMS; hb_module.draw(0); { int a = 0; for (int k = 0; k < 27; k++) a += ledstate[HB_LED_KEY(k)] == 1; CHECK(a <= 2, "ALL on the drum page: the steps stay readable (%d lit)", a); }
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "battery")) {   /* battery DIR: the symbol, its steps, the warning; nothing without a reading */
        int fails = 0, warned; static uint16_t was[240 * 20];
#define BT(sec) do { for (int i_ = 0; i_ < (sec) * 4; i_++) { run_ms(250); hb_module.draw(0); } } while (0)
#define SAID (msg && !strncmp(msg, "LOW BATTERY", 11) && H->ms() < msg_until)
        batt_avg = -1; batt_ms = 0; batt_fake = -1; page = PG_VCO1; hb_module.draw(1); memcpy(was, fb, sizeof was);
        BT(3); CHECK(!memcmp(was, fb, sizeof was) && !SAID, "no reading: no symbol and no warning");
        batt_fake = 620; BT(1); CHECK(batt_lvl == 3 && memcmp(was, fb, sizeof was), "full: 3 bars, at once");
        snprintf(path, sizeof path, "%s/batt3.ppm", argv[2]); ppm(path);
        batt_fake = BATT_T[0] - 60; BT(1); CHECK(batt_lvl == 3 && !SAID, "a second's dip (a loud chord) changes nothing");
        batt_fake = BATT_T[1] + 8; BT(60); CHECK(batt_lvl == 2, "2 bars (%d)", batt_lvl);
        batt_fake = BATT_T[0] + 8; BT(60); CHECK(batt_lvl == 1 && !SAID, "1 bar (%d)", batt_lvl);
        snprintf(path, sizeof path, "%s/batt1.ppm", argv[2]); ppm(path);
        { int ch = 0, l = batt_lvl; for (int i = 0; i < 240; i++) { batt_fake = BATT_T[0] + (i / 8 % 2 ? 2 : -1); run_ms(250); hb_module.draw(0); ch += l != batt_lvl; l = batt_lvl; }
          CHECK(ch <= 1, "wavering at a step: %d change", ch); }
        batt_fake = BATT_T[0] - 12; warned = 0;
        for (int i = 0, on_ = 0; i < 190 * 4; i++) { run_ms(250); hb_module.draw(0); int n = SAID; warned += n && !on_; on_ = n; if (warned == 2 && n) { snprintf(path, sizeof path, "%s/batt0.ppm", argv[2]); ppm(path); } }
        CHECK(batt_lvl == 0 && warned >= 2 && warned <= 4, "low: said %d times in 190 s", warned);
        batt_fake = 640; BT(60); CHECK(batt_lvl == 3 && !SAID, "charged: the symbol full, no warning");
        memcpy(was, fb, sizeof was); hb_module.draw(1); CHECK(!memcmp(was, fb, sizeof was), "the same drawn anew");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "onset")) {     /* onset NAME OUT [MIDI note]: 12 notes, dry, for a look at how they start */
        int k = argc > 4 ? atoi(argv[4]) : 36;
        patch_load(pn(argv[2])); jp_p[P_DLYSEND] = 0; jp_p[P_REVSEND] = argc > 5 ? (uint8_t)atoi(argv[5]) : 0;
        if (argc > 6) jp_p[P_ENVMOD] = (uint8_t)atoi(argv[6]);
        run_ms(100);
        for (int i = 0; i < 12; i++) { on(k, 100); run_ms(250); off(k); run_ms(350); }
        wav_write(argv[3]);
        return 0;
    } else if (!strcmp(argv[1], "dlydemo")) {   /* dlydemo OUT_ARP OUT_LEAD SCREEN: each first without the delay, then with it */
        static const int CH[4][3] = {{57, 60, 64}, {53, 57, 60}, {55, 60, 64}, {55, 59, 62}};
        static const int ML[14][2] = {{76, 3}, {74, 1}, {72, 2}, {69, 6}, {0, 4}, {72, 2}, {74, 2}, {76, 3}, {79, 1}, {74, 6}, {0, 4}, {71, 2}, {72, 4}, {0, 8}};
        int s16 = 60000 / 110 / 4;
        jp_g[G_TEMPO] = 70;
        for (int w = 0; w < 3; w++) {           /* dry, centre, ping-pong */
            patch_load(pn("ARP PLUCK")); if (!w) jp_p[P_DLYSEND] = 0; jp_g[G_DLYMODE] = w == 2; jp_arp_on = 1; jp_g[G_ARPRANGE] = 1; jp_g[G_ARPMODE] = AR_UPDOWN;
            for (int c = 0; c < 4; c++) { for (int k = 0; k < 3; k++) on(CH[c][k], 100); run_ms(s16 * 8); for (int k = 0; k < 3; k++) off(CH[c][k]); }
            jp_arp_on = 0; run_ms(w ? 2600 : 1200);
        }
        wav_write(argv[2]); wav_n = 0;
        for (int w = 0; w < 3; w++) {
            patch_load(pn("SQUARE LEAD")); if (!w) jp_p[P_DLYSEND] = 0; jp_g[G_DLYMODE] = w == 2; jp_g[G_DLYTIME] = 6;
            for (int i = 0; i < 14; i++) { if (ML[i][0]) on(ML[i][0], 100); run_ms(s16 * ML[i][1] - 30); if (ML[i][0]) off(ML[i][0]); run_ms(30); }
        }
        wav_write(argv[3]);
        patch_load(pn("SQUARE LEAD")); page = PG_DELAY; hb_module.draw(1); ppm(argv[4]);
        return 0;
    } else if (!strcmp(argv[1], "delay")) {     /* the delay: in time, its sides, stable, silent when off, and the
                                                 * sounds and settings from before it */
        int fails = 0;
        static const float B[8] = {0.125f, 0.25f, 1.0f / 3, 0.375f, 0.5f, 2.0f / 3, 0.75f, 1.0f};
        CHECK(sizeof(jp_settings_prev_t) == 236 && sizeof(jp_settings_80_t) == 236 && sizeof(jp_settings_lc_t) == 240
              && sizeof(jp_settings_t) == 240 && sizeof(jp_patch_t) == 62, "the records' sizes");
        jp_g[G_REVTYPE] = RV_OFF; jp_g[G_TEMPO] = 80; jp_g[G_DLYFB] = 100;   /* 120 BPM */
        for (int m = 0; m < 2; m++)
            for (int t = 0; t < 8; t++) {       /* one click straight into it: where do the echoes land? */
                static float l[256], r[256]; int at[2] = {-1, -1}; float pk[2] = {0, 0}, want = B[t] * 0.5f * 44100.0f;
                jp_p[P_DLYSEND] = 127; jp_g[G_DLYMODE] = (uint8_t)m; jp_g[G_DLYTIME] = (uint8_t)t;
                memset(dl_line, 0, sizeof dl_line); dl_still = DL_LN; dl_send = 1.0f;
                for (int b = 0; b < (int)(want * 1.4f) / 256; b++) {
                    memset(l, 0, sizeof l); memset(r, 0, sizeof r); if (!b) l[0] = l[1] = r[0] = r[1] = 1.0f;
                    delay(l, r, 256);
                    for (int i = 0; i < 256; i++) if (b * 256 + i > 100) {
                        if (fabsf(l[i]) > pk[0]) { pk[0] = fabsf(l[i]); at[0] = b * 256 + i; }
                        if (fabsf(r[i]) > pk[1]) { pk[1] = fabsf(r[i]); at[1] = b * 256 + i; } }
                }
                CHECK(fabsf((float)at[0] - want) < 60 && (m ? pk[1] < 1e-4f : pk[1] == pk[0]), "%s %s at 120: %.1f ms (%.1f)",
                      N_DLM[m], N_DLT[t], at[0] / 44.1, want / 44.1);
            }
        jp_g[G_TEMPO] = 0; jp_g[G_DLYTIME] = 7; CHECK(dl_time() == 16537 && dl_time() < DL_LN / 2, "1/4 at 40 BPM: halved to fit (%u)", dl_time());
        jp_g[G_TEMPO] = 80; CHECK(dl_time() == 11025, "1/4 at 120: whole");
        jp_g[G_DLYTIME] = 6; jp_g[G_DLYFB] = 60; jp_g[G_DLYMODE] = DL_PONG;
        for (int a = 0; a < 2; a++) {           /* a pluck, how loud after it; and the work stops when the line is empty */
            patch_load(pn("ARP PLUCK")); jp_p[P_DLYSEND] = a ? 90 : 0; run_ms(6000);
            on(60, 110); run_ms(60); off(60); run_ms(290);
            size_t s0 = wav_n; run_ms(1200); double e = 0; for (size_t i = s0; i < wav_n; i++) e += (double)wav[i] * wav[i];
            e = sqrt(e / (double)(wav_n - s0));
            CHECK(a ? e > 100 : e < 2, "AMOUNT %d: %.1f after a pluck", a ? 90 : 0, e);
        }
        jp_p[P_DLYSEND] = 0; run_ms(20000); { uint32_t w = dl_w; run_ms(200); CHECK(w == dl_w && dl_still == DL_LN, "AMOUNT 0 and rung out: at rest"); }
        patch_load(pn("SPACE STRING")); jp_p[P_DLYSEND] = 127; jp_p[P_REVSEND] = 127; jp_g[G_DLYFB] = 127; jp_g[G_REVTYPE] = RV_HALL; jp_g[G_REVTIME] = 100;
        for (int m = 0; m < 2; m++) {
            jp_g[G_DLYMODE] = (uint8_t)m; jp_g[G_DLYTIME] = 0;
            on(48, 127); on(55, 127); on(60, 127); on(64, 127); run_ms(20000); peak = 0; run_ms(2000);
            CHECK(peak < 32767.0f, "%s, all up, 20 s of a chord: no runaway (%.0f)", N_DLM[m], peak);
            for (int i = 0; i < 8; i++) { jp_g[G_DLYTIME] = (uint8_t)i; run_ms(30 + 20 * i); }
            off(48); off(55); off(60); off(64); run_ms(60000); peak = 0; run_ms(1000);
            CHECK(peak < 50.0f, "and it dies away (%.0f)", peak);
        }
        {   /* a click when TIME moves? a held sine-ish tone: the largest step between samples, still and while turning */
            float st[2] = {0, 0};
            patch_load(pn("FLUTE")); jp_p[P_DLYSEND] = 100; jp_p[P_REVSEND] = 0; jp_g[G_DLYFB] = 60; jp_g[G_DLYMODE] = DL_CENTER; jp_g[G_DLYTIME] = 4;
            on(60, 100); run_ms(3000);
            for (int k = 0; k < 2; k++) {
                size_t s0 = wav_n; for (int i = 0; i < 16; i++) { if (k) jp_g[G_DLYTIME] = (uint8_t)(i % 8); run_ms(120); }
                for (size_t i = s0 + 4; i < wav_n; i++) { float d = fabsf((float)wav[i] - 2.0f * wav[i - 2] + wav[i - 4]); if (d > st[k]) st[k] = d; }   /* the sharpest corner: a click is one, a louder tone hardly */
            }
            CHECK(st[1] < st[0] * 1.6f, "turning TIME: no click (sharpest corner %.0f, still %.0f)", st[1], st[0]);
            off(60); run_ms(500);
        }
        {   /* a 16 kHz tone in: its fold at 6050 Hz, in dB under it */
            static float l[256], r[256]; double ph = 0, c = 0, d = 0, w = 6.283185307 * 6050.0 / 44100.0; int k = 0;
            jp_p[P_DLYSEND] = 127; jp_g[G_DLYFB] = 0; jp_g[G_DLYMODE] = DL_CENTER; jp_g[G_DLYTIME] = 4;
            for (int b = 0; b < 600; b++) {
                float dry[256]; for (int i = 0; i < 256; i++) { ph += 6.283185307 * 16000.0 / 44100.0; l[i] = r[i] = dry[i] = 0.3f * (float)sin(ph); }
                delay(l, r, 256);
                if (b >= 300) for (int i = 0; i < 256; i++, k++) { c += (l[i] - dry[i]) * cos(w * k); d += (l[i] - dry[i]) * sin(w * k); }
            }
            float db = 20.0f * log10f((float)(2.0 * sqrt(c * c + d * d) / k / 0.3) + 1e-9f);
            CHECK(db < -50.0f, "overtones do not fold back as false tones (%.0f dB)", db);
            jp_g[G_DLYFB] = 60; run_ms(3000);
        }
        hb_module.midi(0xB0, 94, 127); CHECK(jp_p[P_DLYSEND] == 127, "CC 94: the amount");
        page = PG_CHORUS; hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0); CHECK(page == PG_DELAY, "FX after CHORUS and FLANGER: DELAY");
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_FX, 0); CHECK(page == PG_REVERB, "then REVERB");
        jp_ext = 1; dl_bpm = 0.0f; jp_ext_bpm = 100.0f; jp_g[G_DLYTIME] = 7; CHECK(dl_time() == 13230, "a MIDI clock's tempo"); jp_ext = 0;
        {   /* a clock as it comes from a synth, a tick late by up to 1, 3 and 5 blocks (6, 17, 29 ms: a cable, USB, Bluetooth): the echoes keep their time; then another tempo */
            static const int J[3] = {1, 3, 5};
            patch_load(pn("ARP PLUCK")); jp_p[P_DLYSEND] = 100; jp_g[G_DLYTIME] = 6;
            for (int j = 0; j < 3; j++) {
                double next = 0, per = 918.75; uint32_t fr = 0, was = 0; int pend = 0, moved = 0, wait = 0;
                run_ms(800); hb_module.draw(0); srand(7);
                for (int b = 0; b < 172 * 18; b++) {
                    if (b == 172 * 10) { moved = 0; per = 918.75 * 120 / 90; }
                    while (next <= fr) { pend++; next += per; }
                    if (--wait <= 0) { wait = 1 + rand() % J[j]; while (pend) { hb_module.midi(0xF8, 0, 0); pend--; } }
                    block(); fr += 256; if (b > 172 * 4 && dl_new != was) moved++; was = dl_new;
                    if (b == 172 * 10 - 1) CHECK(moved <= 1 && fabsf((float)dl_new - 8268.75f) < (j == 2 ? 420 : 90), "MIDI clock, 120 BPM, ticks up to %d blocks late: the echo stays (%d moves, %u)", J[j], moved, dl_new);
                }
                CHECK(moved >= 1 && moved <= 4 && fabsf((float)dl_new - 11025.0f) < (j == 2 ? 560 : 120), "then 90 BPM: it follows (%d moves, %u)", moved, dl_new);
            }
            run_ms(1000); hb_module.draw(0); CHECK(!jp_ext, "no clock: TEMPO again");
        }
        /* the banks from the version before: every slot stays, untouched factory sounds take the list's delay */
        {
            static struct { uint32_t magic; uint8_t p[128][61]; } b;
            for (int bk = 0; bk < 2; bk++) {
                b.magic = 0x4A50424Eu;
                for (int i = 0; i < 128; i++) {
                    int n = bk * 128 + i; jp_patch_t q;
                    if (n < 80) q = OLD80[n]; else user_patch(&q, (uint32_t)n);
                    if (n == 68) q.p[P_CUTOFF] = 7;
                    if (n == 90 || n == 200) { q.p[P_CUTOFF] = 9; memcpy(q.name, "MINE\0\0\0\0\0\0\0", 12); }
                    memcpy(b.p[i], q.p, 49); memcpy(b.p[i] + 49, q.name, 12);
                }
                memcpy(fbank[bk], &b, sizeof b); fbank_len[bk] = (int32_t)sizeof b;
            }
            start();
            int same = 1; for (uint32_t i = 0; i < JP_FACTORY; i++) if (i != 68 && i != 90 && memcmp(&lib[i], &FACTORY[i], sizeof(jp_patch_t))) same = 0;
            CHECK(same && lib[69].p[P_DLYSEND] > 0, "banks before DELAY: the factory sounds, with their delay (%u)", lib[69].p[P_DLYSEND]);
            CHECK(lib[68].p[P_CUTOFF] == 7 && lib[68].p[P_DLYSEND] == 0, "an edited one where it was, no delay");
            CHECK(lib[90].p[P_CUTOFF] == 9 && lib[200].p[P_CUTOFF] == 9 && !memcmp(lib[200].name, "MINE", 5) && slot_free(255), "the user's own too");
            patch_load(200); fbank_writes[0] = fbank_writes[1] = 0;
            hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
            CHECK(fbank_writes[0] == 1 && fbank_writes[1] == 1, "the first save writes both banks anew");
            start(); CHECK(!lib_old && lib[68].p[P_CUTOFF] == 7 && lib[200].p[P_CUTOFF] == 9, "and they come back");
            fbank_len[0] = fbank_len[1] = -1;
        }
        {   /* a bank of this version saved before ITALO BASS was corrected: the corrected one; an edited one stays */
            static struct { uint32_t magic; jp_patch_t p[128]; } b; static const uint8_t IT[NS] = {1,2,0,0,1,1,65,0,0,0,1,0,110,110,0,127,58,50,0,70,0,0,80,50,0,50,0,36,0,60,70,30,64,0,0,0,0,80,64,70,40,0,0,50,1,0,2,50,0,0};
            start(); b.magic = LIB_MAGIC; for (int i = 0; i < 128; i++) b.p[i] = lib[i];
            memcpy(b.p[77].p, IT, NS); memcpy(b.p[57].p, FACTORY[57].p, NS); b.p[57].p[P_CUTOFF] = 9;
            memcpy(fbank[0], &b, sizeof b); fbank_len[0] = (int32_t)sizeof b; start();
            CHECK(!memcmp(&lib[77], &FACTORY[77], sizeof(jp_patch_t)) && lib[77].p[P_D1] != IT[P_D1] && lib[57].p[P_CUTOFF] == 9, "a saved ITALO BASS: corrected; an edited lead: kept");
            {   /* one saved before the VELOCITY was raised follows, with its own reverb; an edited one stays */
                static const uint8_t ES[NS] = {1, 3, 0, 0, 1, 7, 64, 1, 0, 0, 1, 0, 59, 102, 13, 113, 103, 84, 0, 24, 2, 0, 64, 0, 0, 107, 0, 90, 13, 90, 112, 84, 64, 0, 0, 0, 0, 80, 64, 70, 30, 0, 0, 50, 0, 0, 2, 50, 77, 5};
                start(); for (int i = 0; i < 128; i++) b.p[i] = lib[i];
                memcpy(b.p[0].p, ES, NS); memcpy(b.p[1].p, ES, NS); memcpy(fbank[0], &b, sizeof b); fbank_len[0] = (int32_t)sizeof b; start();
                CHECK(lib[0].p[P_VCAVEL] == FACTORY[0].p[P_VCAVEL] && lib[0].p[P_VCAVEL] != 30 && lib[0].p[P_REVSEND] == 77 && lib[0].p[P_DLYSEND] == 5 && !memcmp(lib[1].p, ES, NS), "a saved NEG SYNC gets the new velocity and keeps its reverb; an edited sound: kept");
            }
            {   /* 1.0's UNISON sounds, saved untouched: the new level, their own delay; an edited one stays */
                start(); for (int i = 0; i < 128; i++) b.p[i] = lib[i];
                b.p[62].p[P_ASSIGN] = b.p[79].p[P_ASSIGN] = AS_SOLO; b.p[62].p[P_DLYSEND] = 7;
                b.p[3].p[P_LEVEL] = b.p[56].p[P_LEVEL] = 80; b.p[56].p[P_DLYSEND] = 9;
                memcpy(fbank[0], &b, sizeof b); fbank_len[0] = (int32_t)sizeof b; start();
                CHECK(lib[3].p[P_LEVEL] == FACTORY[3].p[P_LEVEL] && lib[56].p[P_LEVEL] == FACTORY[56].p[P_LEVEL] && lib[56].p[P_LEVEL] != 80 && lib[56].p[P_DLYSEND] == 9, "1.0's saved UNISON LEAD: the new level, its own delay");
                CHECK(lib[62].p[P_ASSIGN] == AS_SOLO_TR && lib[62].p[P_DLYSEND] == 7 && lib[79].p[P_ASSIGN] == AS_SOLO_TR, "1.0's saved ACID URANUS and POP SAW LEAD: SOLO TR");
                /* a library from before 81 was filled: the new sounds come in where nothing was, and only there */
                for (int i = 80; i < 128; i++) user_patch(&b.p[i], (uint32_t)i);
                b.p[81] = FACTORY[10]; memcpy(b.p[81].name, "MY OWN\0\0\0\0\0", 12); b.p[82].p[P_CUTOFF] = 33;
                jp_patch_t mine[128]; memcpy(mine, b.p, sizeof mine); memcpy(fbank[0], &b, sizeof b); start();
                CHECK(!memcmp(&lib[80], &FACTORY[80], sizeof lib[0]) && !memcmp(&lib[81], &mine[81], sizeof lib[0]) && !memcmp(&lib[82], &mine[82], sizeof lib[0])
                      && !memcmp(&lib[83], &FACTORY[83], ((JP_FACTORY < 128u ? JP_FACTORY : 128u) - 83u) * sizeof lib[0]) && slot_free(JP_FACTORY), "a saved library: the new sounds into the free 81, 84 and on, the user's own 82 and 83 kept");
                {   /* the two sounds only a test build had: free again, but not one that was changed */
                    static const jp_patch_t HIT = {{1, 2, 0, 0, 1, 3, 69, 0, 0, 0, 1, 0, 85, 85, 26, 127, 62, 6, 0, 39, 0, 0, 80, 70, 22, 80, 33, 36, 36, 88, 37, 61, 19, 0, 0, 0, 0, 80, 64, 70, 60, 0, 0, 127, 0, 0, 2, 50, 0, 0}, "EYES HIT"}, BLIP = {{0, 3, 0, 100, 0, 4, 99, 0, 0, 0, 1, 0, 100, 56, 0, 127, 54, 50, 0, 50, 0, 0, 90, 50, 0, 74, 0, 64, 0, 74, 0, 50, 64, 0, 0, 0, 0, 80, 64, 60, 55, 0, 0, 50, 0, 0, 2, 50, 26, 0}, "EYES BLIP"};
                    b.p[81] = HIT; b.p[82] = BLIP; memcpy(fbank[0], &b, sizeof b); start();
                    CHECK(!memcmp(&lib[81], &FACTORY[81], 2 * sizeof lib[0]) && slot_val(81, P_FLMODE) && slot_val(82, P_FLMODE), "a test build's EYES HIT and EYES BLIP: gone, the new sounds there");
                    b.p[81].p[P_CUTOFF] = 5; memcpy(fbank[0], &b, sizeof b); start();
                    CHECK(lib[81].p[P_CUTOFF] == 5 && !slot_val(81, P_FLMODE) && !memcmp(&lib[82], &FACTORY[82], sizeof lib[0]), "a changed one: kept");
                }
                b.p[56].p[P_CUTOFF] = 9; memcpy(fbank[0], &b, sizeof b); start();
                CHECK(lib[56].p[P_LEVEL] == 80 && lib[56].p[P_CUTOFF] == 9, "an edited one: kept");
            }
            fbank_len[0] = -1; start();
        }
        {   /* quick low notes start clean and alike */
            float hi = 0;                       /* the steepest step in a note's first 2 ms, from its first sample */
            patch_load(pn("SUB BASS")); jp_g[G_REVTYPE] = RV_OFF; run_ms(3000);
            for (int i = 0; i < 8; i++) {
                size_t a = wav_n; on(36, 100); run_ms(30); while (a < wav_n && !wav[a] && !wav[a + 1]) a += 2;
                for (size_t k = a + 2; k < a + 176; k += 2) { float d = (float)abs(wav[k] - wav[k - 2]); if (d > hi) hi = d; }
                off(36); run_ms(900 + 37 * i);
            }
            CHECK(hi < 150, "a bass note starts without a click (steepest step %.0f)", hi);
            jp_p[P_ASSIGN] = AS_UNISON; run_ms(3000);
            { size_t a = wav_n; on(36, 100); run_ms(30); while (a < wav_n && !wav[a] && !wav[a + 1]) a += 2;
              hi = 0; for (size_t k = a + 2; k < a + 176; k += 2) { float d = (float)abs(wav[k] - wav[k - 2]); if (d > hi) hi = d; } off(36); run_ms(3000); }
            CHECK(hi < 450, "nor in UNISON (steepest step %.0f)", hi);
        }
        {
            static jp_settings_lc_t o;
            start();
            o.magic = 0x4A50383Fu; for (int i = 0; i < 30; i++) o.g[i] = jp_g[i];
            o.g[G_TEMPO] = 77; o.g[G_LOWC] = 66; o.cur = 200; o.octave = 1; o.page = 20; o.seq[5] = 41; o.seq2[15] = 42; o.pat[7][8] = 0xA5C3; o.pat[0][0] = 0x1234; o.dk[2][7] = 33; o.dk[0][0] = 11;
            memcpy(ld_buf, &o, sizeof o); ld_len = (int32_t)sizeof o;
            jp_g[G_DLYFB] = 1; start();
            CHECK(jp_g[G_TEMPO] == 77 && jp_g[G_LOWC] == 66 && cur == 200 && octave == 1 && page == 20 && jp_seq[5] == 41 && jp_seq2[15] == 42
                  && jp_pat[7][8] == 0xA5C3 && jp_pat[0][0] == 0x1234 && jp_dk[2][7] == 33 && jp_dk[0][0] == 11, "the settings before DELAY: all kept");
            CHECK(jp_g[G_DLYTIME] == 6 && jp_g[G_DLYFB] == 70 && jp_g[G_DLYMODE] == DL_PONG, "and the delay at its defaults");
            settings_build(&set_now); memcpy(ld_buf, &set_now, sizeof set_now); ld_len = (int32_t)sizeof set_now;
            jp_g[G_TEMPO] = 1; start(); CHECK(jp_g[G_TEMPO] == 77 && jp_pat[7][8] == 0xA5C3 && jp_dk[2][7] == 33 && cur == 200, "the new record, there and back");
            ld_len = -1;
        }
        printf("%s\n", fails ? "DELAY TESTS FAILED" : "all delay tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "seqlock")) {   /* PLAY held: the sequence keeps its sound, and PRESETS is the keys' alone */
        int fails = 0;
        #define DOWN(b) hb_module.ui(HB_EV_BTN_DOWN | (b), 0)
        #define UP(b) hb_module.ui(HB_EV_BTN_UP | (b), 0)
        #define RUNS(ms) do { for (int q_ = 0; q_ < (ms); q_ += 10) { run_ms(10); hb_module.draw(0); } } while (0)
        #define TAP() do { DOWN(HB_BTN_PLAY); RUNS(120); UP(HB_BTN_PLAY); } while (0)
        #define HOLD() do { DOWN(HB_BTN_PLAY); RUNS(900); UP(HB_BTN_PLAY); } while (0)
        #define GATED(L) ({ int n_ = 0; for (int v_ = 0; v_ < (int)JP_NV; v_++) n_ += jv[v_].lgate && (int)jv[v_].llayer == (L); n_; })
        #define KEYS_ON(n) ({ int n_ = 0; for (int v_ = 0; v_ < (int)JP_NV; v_++) n_ += jv[v_].lgate && !jv[v_].llayer && (int)jv[v_].lkey == (n); n_; })
        uint32_t A = (uint32_t)pn("ITALO BASS"), B = (uint32_t)pn("GLASS BELLS"); uint8_t was[NP]; int seen[2], wrong;
        jp_g[G_VOICES] = VO_16; patch_load(A); RUNS(50);
        /* the press itself */
        DOWN(HB_BTN_PLAY); CHECK(jp_seq_play, "PLAY: it starts at once"); RUNS(900); UP(HB_BTN_PLAY); CHECK(jp_seq_play && !jp_seqlock, "held from the start: it plays, and nothing is locked");
        DOWN(HB_BTN_PLAY); RUNS(120); CHECK(jp_seq_play, "a press while it plays: not yet"); UP(HB_BTN_PLAY); CHECK(!jp_seq_play && !jp_seqlock, "let go: it stops");
        RUNS(300); TAP(); CHECK(jp_seq_play, "and starts again");
        /* locked: what has been turned, too */
        jp_p[P_CUTOFF] = 77; edited = 1; for (int j = 0; j < (int)NP; j++) was[j] = jp_p[j];
        DOWN(HB_BTN_PLAY); RUNS(500); CHECK(!jp_seqlock, "half a second: not yet"); RUNS(300); CHECK(jp_seqlock && !strcmp(msg, "SEQ SOUND LOCKED"), "0.8 s: locked"); UP(HB_BTN_PLAY); RUNS(50); CHECK(jp_seq_play && jp_seqlock, "let go: it plays on");
        hb_module.ui(HB_EV_ENC | HB_ENC_PRESETS, 1); CHECK(!strcmp(msg, "SEQ LOCKED  HOLD PLAY: FREE"), "another sound: the screen says so"); msg = 0; hb_module.ui(HB_EV_ENC | HB_ENC_PRESETS, 1); CHECK(!msg, "once");
        patch_load(B); RUNS(200); on(72, 100); on(36, 100);
        for (int q = 0, same = 1; q < 300; q++) { run_ms(10); hb_module.draw(0); if (!q) { seen[0] = seen[1] = wrong = 0; }
            for (int v = 0; v < (int)JP_NV; v++) if (jv[v].lgate) { seen[jv[v].llayer]++; if (!jv[v].llayer && jv[v].lkey != 72 && jv[v].lkey != 36) wrong++; if (jv[v].llayer && jv[v].lkey == 36) wrong++; }
            for (int j = 0; j < (int)NP; j++) same &= jp_p2[j] == was[j];
            if (q == 299) CHECK(same, "its sound is as it was, the turned knob too"); }
        CHECK(seen[0] && seen[1] && !wrong, "the keys play the new sound, high and low, the sequence the old (%d, %d, %d)", seen[0], seen[1], wrong);
        CHECK(LA[0].nv == 8 && LA[1].nv == 8, "8 + 8 voices"); off(72); off(36);
        /* free again: nothing hangs, a key that is held goes on */
        on(67, 100); RUNS(100); HOLD(); CHECK(!jp_seqlock && jp_seq_play && !strcmp(msg, "SEQ FOLLOWS PRESETS"), "held again: free, and it plays on"); CHECK(KEYS_ON(67) >= 1, "the held key sounds through it");
        RUNS(1500); CHECK(!GATED(1) && LA[0].nv == 16 && jp_p2[P_CUTOFF] == lib[jp_g[G_LOWER]].p[P_CUTOFF], "then the sequence has the keys' sound and LOWER is LOWER again");
        HOLD(); CHECK(jp_seqlock && KEYS_ON(67) >= 1, "locked with a key held: it sounds on"); off(67);
        /* every way to stop */
        TAP(); RUNS(50); CHECK(!jp_seq_play && !jp_seqlock, "a short press stops and unlocks"); RUNS(3000); CHECK(!GATED(0) && !GATED(1), "nothing hangs");
        TAP(); HOLD(); hb_module.midi(0xFC, 0, 0); RUNS(50); CHECK(!jp_seq_play && !jp_seqlock, "a MIDI Stop too");
        TAP(); HOLD(); jp_g[G_PLAYMODE] = PM_DRUMS; RUNS(50); CHECK(jp_seq_play && !jp_seqlock, "and PLAY = DRUMS"); DOWN(HB_BTN_PLAY); CHECK(!jp_seq_play, "with the drums alone a press stops at once, as before"); UP(HB_BTN_PLAY); jp_g[G_PLAYMODE] = PM_BOTH;
        TAP(); HOLD(); CHECK(jp_seqlock, "(locked)"); jp_g[G_KEYMODE] = KM_SPLIT; RUNS(50); CHECK(!jp_seqlock && jp_seq_play && jp_p2[P_CUTOFF] == lib[jp_g[G_LOWER]].p[P_CUTOFF], "SPLIT: free, and LOWER is its own");
        HOLD(); CHECK(!jp_seqlock && jp_seq_play && !strcmp(msg, "NOT IN SPLIT OR DUAL"), "no lock in SPLIT"); jp_g[G_KEYMODE] = KM_WHOLE; TAP(); RUNS(2000);
        TAP(); DOWN(HB_BTN_REC); UP(HB_BTN_REC); RUNS(50); DOWN(HB_BTN_PLAY); CHECK(!jp_seq_rec && !jp_seq_play, "while it records PLAY is as before"); UP(HB_BTN_PLAY); CHECK(!jp_seq_play, "(and when let go)");
        /* each way of playing, for the sequence and the keys, with a key held through both: never a voice that hangs */
        { static const uint8_t AS[4] = {AS_POLY1, AS_UNISON, AS_SOLO, AS_CHORD}; int hang = 0, lost = 0, two = 0;
          for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) {
            jp_seq2[2] = 64; jp_seq2[3] = SEQ_TIE; jp_seq2[9] = 67;
            patch_load(A); jp_p[P_ASSIGN] = AS[a]; jp_p[P_VDEPTH] = 100; jp_p[P_R2] = 10; on(70, 100); TAP(); RUNS(400); HOLD();
            patch_load(B); jp_p[P_ASSIGN] = AS[b]; jp_p[P_VDEPTH] = 100; jp_p[P_R2] = 10; RUNS(400); on(74, 100); RUNS(400); two += GATED(0) > 0; if (!KEYS_ON(74)) lost++; off(74); off(70); RUNS(200); if (GATED(0)) hang++;
            on(74, 100); RUNS(100); HOLD(); RUNS(300); if (!KEYS_ON(74) && AS[b] != AS_SOLO && AS[b] != AS_UNISON) lost++; off(74); RUNS(1000); if (GATED(1)) hang++; TAP(); RUNS(1500); if (GATED(0) || GATED(1)) hang++; }
          CHECK(!hang && !lost && two == 16, "POLY, UNISON, SOLO and CHORD against each other: %d hang, %d lost", hang, lost); }
        /* it keeps its effects too, and the keys have their own */
        { float e[3][2]; int ends = 0;
          #define RING(line, n) ({ float y_ = 0; for (uint32_t i_ = 0; i_ < (n); i_++) y_ += jp_absf((float)(line)[i_]); y_ / (float)(n); })
          for (int w = 0; w < 3; w++) for (int q = 0; q < 2; q++) {       /* w: nobody has any, the sequence has, the keys' sound has (only the sequence plays) */
            jp_g[G_REVTYPE] = RV_HALL; jp_g[G_REVTIME] = 20; jp_g[G_DLYFB] = 20; jp_g[G_PLAYMODE] = PM_SEQ;
            patch_load(A); jp_p[P_REVSEND] = !q && w == 1 ? 110 : 0; jp_p[P_DLYSEND] = q && w == 1 ? 110 : 0; jp_p[P_CHMODE] = w == 1 ? CH_II : CH_OFF; jp_p[P_FLMODE] = w == 1 ? FL_PHASER : FL_OFF; TAP(); RUNS(300); HOLD();
            patch_load(B); jp_p[P_REVSEND] = !q && w == 2 ? 110 : 0; jp_p[P_DLYSEND] = q && w == 2 ? 110 : 0; jp_p[P_CHMODE] = w == 2 ? CH_II : CH_OFF; jp_p[P_FLMODE] = w == 2 ? FL_PHASER : FL_OFF; RUNS(5000);
            e[w][q] = q ? RING(dl_line, DL_LN) / 16000.0f : RING(rv_line[0], RV_LN); CHECK(fx_two && fl[1].on == (w == 1 ? FL_PHASER : FL_OFF) && fl[0].on == (w == 2 ? FL_PHASER : FL_OFF), "flanger and phaser: each its own (%d, %d)", fl[1].on, fl[0].on);
            TAP(); RUNS(6000); ends += !fx_two; }
          for (int q = 0; q < 2; q++) CHECK(e[1][q] > 1e-4f && e[1][q] > 100.0f * e[0][q] && e[1][q] > 100.0f * e[2][q], "%s: the locked sound's, not the keys' (%g; %g, %g)", q ? "echo" : "reverb", e[1][q], e[0][q], e[2][q]);
          CHECK(ends == 6, "stopped and rung out: as before the lock (%d)", ends); jp_g[G_PLAYMODE] = PM_BOTH; }
        /* locked, and nothing chosen since: as loud, and no click, when it comes and goes */
        { float rms[2], top[2]; static int32_t o[2 * JP_MAXN];
          patch_load(A); jp_p[P_CHMODE] = CH_I; jp_p[P_REVSEND] = 60; jp_p[P_DLYSEND] = 60; TAP(); RUNS(4000);
          for (int w = 0; w < 2; w++) { double sq = 0; int n = 0; top[w] = 0; int32_t was_ = 0; if (w) { play_hold = PH_WAIT; seq_lock(); play_hold = PH_UP; }
            for (int b = 0; b < 1400; b++) { memset(o, 0, sizeof o); hb_module.render(o, JP_MAXN); now_ms += 6; for (uint32_t i = 0; i < JP_MAXN; i++) { sq += (double)o[2 * i] * o[2 * i]; n++; float d = jp_absf((float)(o[2 * i] - was_)); if (b && d > top[w]) top[w] = d; was_ = o[2 * i]; } }
            rms[w] = sqrtf((float)(sq / n)); }
          CHECK(jp_seqlock && rms[1] / rms[0] > 0.85f && rms[1] / rms[0] < 1.18f && top[1] < 1.3f * top[0], "the same sound locked: as loud (%.0f, %.0f), no step (%.0f, %.0f)", rms[0], rms[1], top[0], top[1]);
          TAP(); RUNS(3000); }
        /* PLAY held and OCT-, OCT+: the notes move, and nothing else does */
        { uint8_t s1[JP_STEPS], s2[JP_STEPS]; uint8_t oct = octave; int ok = 1;
          #define SHIFT(b) do { DOWN(b); RUNS(60); UP(b); } while (0)
          #define MOVED(k) ({ int y_ = 1; for (int i_ = 0; i_ < (int)JP_STEPS; i_++) y_ &= jp_seq[i_] == (s1[i_] < 128 ? s1[i_] + 12 * (k) : s1[i_]) && jp_seq2[i_] == (s2[i_] < 128 ? s2[i_] + 12 * (k) : s2[i_]); y_; })
          for (int i = 0; i < (int)JP_STEPS; i++) { s1[i] = jp_seq[i]; s2[i] = jp_seq2[i]; }
          patch_load(A); RUNS(50); CHECK(!jp_seq_play, "(stopped)"); DOWN(HB_BTN_PLAY); RUNS(150); SHIFT(HB_BTN_OCT_DOWN); CHECK(MOVED(-1) && octave == oct, "from stopped: both tracks an octave down, rests and ties as they were, the keys too"); printf("      %s\n", msg);
          UP(HB_BTN_PLAY); RUNS(50); CHECK(jp_seq_play, "PLAY has started it, and it plays on");
          DOWN(HB_BTN_PLAY); RUNS(200); SHIFT(HB_BTN_OCT_UP); SHIFT(HB_BTN_OCT_UP); CHECK(MOVED(1), "twice up while it plays"); printf("      %s\n", msg); RUNS(1500); UP(HB_BTN_PLAY); CHECK(jp_seq_play && !jp_seqlock, "then PLAY neither locks nor stops");
          DOWN(HB_BTN_PLAY); RUNS(900); CHECK(jp_seqlock, "(too slow: locked)"); SHIFT(HB_BTN_OCT_DOWN); UP(HB_BTN_PLAY); RUNS(50); CHECK(!jp_seqlock && MOVED(0), "the lock is taken back");
          HOLD(); patch_load(B); RUNS(300); DOWN(HB_BTN_PLAY); RUNS(900); CHECK(!jp_seqlock, "(too slow when locked: free)"); RUNS(3000); SHIFT(HB_BTN_OCT_UP); UP(HB_BTN_PLAY); RUNS(50); CHECK(jp_seqlock && jp_p2[P_CUTOFF] == lib[A].p[P_CUTOFF] && jp_p2[P_RES] == lib[A].p[P_RES], "locked again, with its own sound"); CHECK(MOVED(1), "(moved)");
          for (int i = 0; i < 12; i++) { DOWN(HB_BTN_PLAY); SHIFT(HB_BTN_OCT_UP); UP(HB_BTN_PLAY); } CHECK(!strcmp(msg, "SEQ: NO HIGHER"), "the top: %s", msg);
          for (int i = 0; i < (int)JP_STEPS; i++) if (jp_seq[i] < 128 && (jp_seq[i] - s1[i]) % 12) ok = 0;
          int n = 0; while (!MOVED(0) && n++ < 20) { DOWN(HB_BTN_PLAY); SHIFT(HB_BTN_OCT_DOWN); UP(HB_BTN_PLAY); } CHECK(ok && MOVED(0) && n > 2, "and all the way back (%d): every note is there", n);
          for (int i = 0; i < 12; i++) { DOWN(HB_BTN_PLAY); SHIFT(HB_BTN_OCT_DOWN); UP(HB_BTN_PLAY); } CHECK(!strcmp(msg, "SEQ: NO LOWER"), "the bottom: %s", msg); n = 0; while (!MOVED(0) && n++ < 20) { DOWN(HB_BTN_PLAY); SHIFT(HB_BTN_OCT_UP); UP(HB_BTN_PLAY); } CHECK(MOVED(0) && n > 1, "and back (%d)", n);
          SHIFT(HB_BTN_OCT_UP); CHECK(octave == oct + 1 && MOVED(0), "OCT+ alone: the keys"); SHIFT(HB_BTN_OCT_DOWN); DOWN(HB_BTN_PLAY); DOWN(HB_BTN_HOME); SHIFT(HB_BTN_OCT_UP); CHECK(octave == oct + 1, "PLAY whose way up is lost in the menu: OCT is the keys' again"); SHIFT(HB_BTN_OCT_DOWN); UP(HB_BTN_PLAY);
          /* stored */
          DOWN(HB_BTN_PLAY); SHIFT(HB_BTN_OCT_DOWN); UP(HB_BTN_PLAY); TAP(); saves = 0; RUNS(9000); for (int i = 0; i < (int)JP_STEPS; i++) { jp_seq[i] = set_last.seq[i]; jp_seq2[i] = set_last.seq2[i]; } CHECK(saves == 1 && MOVED(-1), "stopped: it is stored, once, as it was moved (%d)", saves);
          for (int i = 0; i < (int)JP_STEPS; i++) { jp_seq[i] = s1[i]; jp_seq2[i] = s2[i]; } }
        for (int i = 0; i < JP_STEPS; i++) jp_seq2[i] = SEQ_REST;
        /* the screen */
        patch_load(77); TAP(); HOLD(); patch_load(203); jp_p[P_ASSIGN] = AS_UNISON; jp_arp_on = 1; RUNS(50); msg = "SEQ SOUND LOCKED"; msg_until = H->ms() + 9999; hb_module.draw(1); snprintf(path, sizeof path, "%s/seqlock_1.ppm", argv[2]); ppm(path);
        msg = "SEQ LOCKED  HOLD PLAY: FREE"; msg_until = H->ms() + 9999; jp_arp_on = 0; DOWN(HB_BTN_REC); msg = "SEQ LOCKED  HOLD PLAY: FREE"; patch_load(3); lock_no = 256; hb_module.draw(1); snprintf(path, sizeof path, "%s/seqlock_2.ppm", argv[2]); ppm(path);
        CHECK(H->text_w(0, "SEQ LOCKED  HOLD PLAY: FREE") <= 236, "the text fits: %d", (int)H->text_w(0, "SEQ LOCKED  HOLD PLAY: FREE"));
        printf("%s\n", fails ? "SEQLOCK TESTS FAILED" : "all seqlock tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "voices")) {    /* 16 voices: a 16-note chord, split 8 + 8, DUO / TRIO, unison level */
        int fails = 0;
        /* the CPU figure: calm, and never less than the most there was. Every block takes something else, 30 to 40 % */
        { uint32_t was, changes = 0, k, seed = 1; uint8_t nv = (uint8_t)eng_nv;
          #define LOAD(pc) eng_load(((pc) * 256u + 99u) / 100u, 256)
          for (k = 0; k < 400; k++) LOAD(40u);
          was = jp_cpu; CHECK(was == 40, "a steady load is shown as it is (%u)", was);
          for (k = 0; k < 1723; k++) { seed = seed * 1103515245u + 12345u; LOAD(30u + (seed >> 16) % 11u); if (jp_cpu != was) { changes++; was = jp_cpu; } }
          CHECK(!changes && was == 40, "ten seconds of 30 to 40 %%: the figure stands still (%u changes, %u)", changes, was);
          LOAD(77u); for (k = 0; k < 87; k++) LOAD(30u);
          CHECK(jp_cpu == 77, "one block of 77 %%: shown within half a second (%u)", jp_cpu);
          for (k = 0; k < 172; k++) LOAD(30u);
          CHECK(jp_cpu == 77, "and still there a second later (%u)", jp_cpu);
          for (k = 0; k < 172; k++) LOAD(30u);
          CHECK(jp_cpu == 30, "then what is there now (%u)", jp_cpu);
          eng_nv = nv; }
        patch_load(pn("SPACE STRING"));                         /* SPACE STRING (62) */
        jp_g[G_VOICES] = VO_16;
        for (int k = 0; k < 16; k++) on(40 + k * 3, 100);
        run_ms(300); hb_module.draw(0);
        CHECK(jp_active == 16 && jp_nv_now == 16, "16 keys: %u of %u voices sound", jp_active, jp_nv_now);
        for (int k = 0; k < 16; k++) off(40 + k * 3);
        run_ms(3000);
        jp_g[G_KEYMODE] = KM_SPLIT; jp_g[G_SPLIT] = 60; jp_g[G_LOWER] = (uint8_t)pn("BASS EIGHT"); run_ms(50);
        for (int k = 0; k < 8; k++) { on(36 + k, 100); on(64 + k, 100); }
        run_ms(300); hb_module.draw(0);
        CHECK(LA[0].nv == 8 && LA[1].nv == 8 && jp_active == 16, "split: %u + %u voices, %u sound", LA[0].nv, LA[1].nv, jp_active);
        for (int k = 0; k < 8; k++) { off(36 + k); off(64 + k); }
        jp_g[G_KEYMODE] = KM_WHOLE; run_ms(3000);
        jp_p[P_ASSIGN] = AS_POLY1; jp_p[P_VDEPTH] = 127; jp_p[P_R2] = 0; run_ms(3000);   /* a short release: earlier notes gone */
        on(60, 100); run_ms(100); hb_module.draw(0);
        CHECK(jp_active == 3, "VOICE DEPTH full, 16 voices: a key plays %u (TRIO)", jp_active);
        off(60); run_ms(3000);
        jp_g[G_VOICES] = VO_8; run_ms(50); on(60, 100); run_ms(100); hb_module.draw(0);
        CHECK(jp_active == 2, "VOICE DEPTH full, 8 voices: a key plays %u (DUO)", jp_active);
        off(60); run_ms(3000);
        /* unison loudness: 8 vs 16 voices */
        { double r[2]; for (int t = 0; t < 2; t++) {
            jp_g[G_VOICES] = t ? VO_16 : VO_8; jp_p[P_ASSIGN] = AS_UNISON; jp_p[P_VDEPTH] = 60; run_ms(50);
            on(48, 100); run_ms(200); double acc = 0; long n = 0;
            for (int b = 0; b < 100; b++) { int32_t o[512]; memset(o, 0, sizeof o); hb_module.render(o, 256); now_ms += 6;
                for (int i = 0; i < 512; i++) { acc += (double)o[i] * o[i]; n++; } }
            r[t] = __builtin_sqrt(acc / n); off(48); run_ms(3000); }
          CHECK(r[1] / r[0] > 0.8 && r[1] / r[0] < 1.5, "unison 16 vs 8 voices: %.2fx as loud", r[1] / r[0]); }
        /* SOLO / UNISON: keys that overlap play legato; SOLO TR / UNI TR give each its own attack, but not the way back */
        { static const uint8_t MD[4] = {AS_SOLO, AS_SOLO_TR, AS_UNISON, AS_UNI_TR};
          for (int m = 0; m < 4; m++) for (int po = 0; po < 2; po++) {
            patch_load(pn("SQUARE LEAD")); jp_g[G_VOICES] = VO_16; jp_p[P_ASSIGN] = MD[m]; jp_p[P_PORTA] = (uint8_t)(po ? 80 : 0); jp_p[P_S1] = 0; jp_p[P_D1] = 60; run_ms(600);
            #define E1_MAX(ms) ({ float h_ = 0; for (int i_ = 0; i_ < (ms) / 3; i_++) { run_ms(3); if (jv[LA[0].vl[0]].e1 > h_) h_ = jv[LA[0].vl[0]].e1; } h_; })
            on(60, 100); run_ms(900); float before = jv[LA[0].vl[0]].e1; on(67, 100); float p0 = jv[LA[0].vl[0]].pitch, hit = E1_MAX(60); float p1 = jv[LA[0].vl[0]].pitch;
            run_ms(900); off(67); float back = E1_MAX(60); run_ms(900); int nt = jv[LA[0].vl[0]].note; off(60); run_ms(900);
            CHECK(before < 0.1f && (m & 1 ? hit > 0.2f : hit < 0.1f) && back < 0.1f && nt == 60 && LA[0].nstack == 0 && (po ? p1 > p0 && p1 < 67.0f && p0 < 61.0f : p1 == 67.0f),
                  "%s, PORTA %d: second key's envelope %.2f, back to the first %.2f, pitch %.1f > %.1f", N_AS[MD[m]], po * 80, hit, back, p0, p1);
          } }
        /* LFO KEY: another filter with every key, still while it is held; the wheel's vibrato goes on */
        { patch_load(pn("EYES BASS")); jp_g[G_VOICES] = VO_16; run_ms(300); float lo = 9, hi = -9; int same = 1, held = 1;
          CHECK(jp_p[P_LFOWAVE] == LW_KEY, "EYES BASS uses KEY");
          for (int k = 0; k < 24; k++) { on(49, 100); run_ms(20); int vi = -1; for (int i = 0; i < (int)JP_NV; i++) if (jv[i].gate && jv[i].note == 49) vi = i;
              float a = vi < 0 ? 99 : jv[vi].krnd; static float was; run_ms(150); if (vi < 0 || jv[vi].krnd != a) held = 0; if (k && a != was) same = 0; was = a; if (a < lo) lo = a; if (a > hi) hi = a; off(49); run_ms(60); }
          CHECK(!same && held && lo < -0.5f && hi > 0.5f && lo >= -1.0f && hi <= 1.0f, "KEY: %.2f..%.2f, held through a note", lo, hi); }
        /* unison against one poly voice: about as loud as SOLO (+6 dB), whatever the detune and the number of voices */
        { static const char *const NM[3] = {"ITALO BASS", "TWIN SAW", "SQUARE LEAD"}; static const int DP[3] = {0, 5, 60};
          for (int s = 0; s < 3; s++) for (int vo = VO_8; vo <= VO_16; vo += 2) for (int d = 0; d < 4; d++) {
            static double poly; double acc = 0;
            patch_load(pn(NM[s])); jp_g[G_VOICES] = (uint8_t)vo; jp_p[P_CHMODE] = CH_OFF; jp_p[P_REVSEND] = jp_p[P_DLYSEND] = 0; jp_p[P_R2] = 0;
            jp_p[P_ASSIGN] = d ? AS_UNISON : AS_POLY1; jp_p[P_VDEPTH] = (uint8_t)(d ? DP[d - 1] : 0); run_ms(400);
            for (int k = 0; k < 6; k++) { on(45 + 2 * k, 100);
                for (int b = 0; b < 60; b++) { int32_t o[512]; memset(o, 0, sizeof o); hb_module.render(o, 256); now_ms += 6;
                    for (int i = 0; i < 512; i++) acc += (double)o[i] * o[i]; }
                off(45 + 2 * k); run_ms(150); }
            acc = __builtin_sqrt(acc);
            if (!d) poly = acc;
            else CHECK(acc / poly > 1.5 && acc / poly < 2.8, "%s, %d voices, depth %d: unison %.2fx a poly voice", NM[s], vo == VO_8 ? 8 : 16, DP[d - 1], acc / poly);
          } }
        printf("%s\n", fails ? "VOICE TESTS FAILED" : "all voice tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "editor")) {    /* the web editor: the sound's name in, SAVE's slot, the chosen sound out */
        int fails = 0;
        #define EDCC(v) hb_module.midi(0xB0, 119, (uint32_t)(v))
        uint32_t lim_ = 16;                     /* (a name of 12 letters in the list has no 0 after it) */
        #define EDNAME(s, end) do { EDCC(0); const char *s_ = (s); for (uint32_t n_ = 0; n_ < lim_ && s_[n_]; n_++) EDCC(s_[n_]); EDCC(end); } while (0)
        #define EDVALS(P) do { for (uint32_t i_ = 0; i_ < NS; i_++)   /* (as an editor page from before 1.1: 50 values) */ \
            hb_module.midi(0xB0, P_CC[i_], (uint32_t)(P)[i_] * 127u / knob_of(i_)->max); } while (0)
        uint8_t v[NP];
        run_ms(100); patch_load(48); out_ln = 0;
        for (int i = 0; i < 100; i++) { run_ms(18); hb_module.draw(0); }
        CHECK(out_ln == 0, "no editor there: nothing is sent (%u)", out_ln);
        for (uint32_t i = 0; i < JP_LIST_1_1; i += 7) {
            patch_load(2); EDVALS(FACTORY[i].p); lim_ = 12; EDNAME(FACTORY[i].name, 1); lim_ = 16;
            if (cur != i || edited || ed_named || memcmp((const void *)jp_p, FACTORY[i].p, NS) || memcmp((const void *)&jp_p[NS], NEW0, NX)) CHECK(0, "factory %u from the editor -> slot %u", i, cur);
        }
        for (uint32_t i = JP_LIST_1_1; i < JP_FACTORY; i++) {
            patch_load(2); for (uint32_t i_ = 0; i_ < NP; i_++) hb_module.midi(0xB0, P_CC[i_], ((uint32_t)slot_val(i, i_) * 127u + knob_of(i_)->max - 1u) / knob_of(i_)->max); lim_ = 12; EDNAME(FACTORY[i].name, 1); lim_ = 16;
            int same = 1; for (uint32_t i_ = 0; i_ < NP; i_++) if (jp_p[i_] != slot_val(i, i_)) same = 0;
            if (cur != i || edited || ed_named || !same) CHECK(0, "factory %u, with its flanger, from the editor -> slot %u (%d)", i, cur, same);
        }
        CHECK(1, "a factory sound from the editor: its own slot is chosen");
        patch_load(48); memcpy(v, (const void *)jp_p, NP); v[P_CUTOFF] ^= 5; EDVALS(v); EDNAME("My Own 1", 1);
        CHECK(!strcmp(name_now(), "MY OWN 1") && ed_new && edited && cur == 48, "a sound of its own: '%s'", name_now());
        jp_p[P_PWM2] = 2; jp_p[P_PW2] = 99; EDVALS(v); EDNAME("My Own 1", 1);
        CHECK(!memcmp((const void *)&jp_p[NS], NEW0, NX), "an editor page from before 1.1 sends 50 values: the rest is not the last sound's");
        jp_p[P_VCFE3] = 1; for (uint32_t i_ = 0; i_ < P_VCFE3; i_++) hb_module.midi(0xB0, P_CC[i_], (uint32_t)(i_ < NS ? v[i_] : NEW0[i_ - NS]) * 127u / knob_of(i_)->max); EDNAME("My Own 1", 1); CHECK(!jp_p[P_VCFE3], "and one from 1.1 sends 60");
        jp_p[P_VCFE3] = 1; EDVALS(v); hb_module.midi(0xB0, P_CC[P_VCFE3], 127); EDNAME("My Own 1", 1); CHECK(jp_p[P_VCFE3], "ENV-3 for the filter comes with a sound from 1.2");
        EDVALS(v); hb_module.midi(0xB0, 3, 55); hb_module.midi(0xB0, 9, 127); EDNAME("My Own 1", 1);
        CHECK(jp_p[P_PW2] == 55 && jp_p[P_PWM2] == 3, "one that sends them: they stay");
        out_ln = 0; EDCC(4); hb_module.draw(0); hb_module.draw(0); CHECK(out_ln == 3 && out_log[0][0] == 119 && out_log[0][1] == 6 && out_log[1][0] == 119 && out_log[1][1] == 7 && out_log[2][0] == 119 && out_log[2][1] == 8, "asked what it knows: what came with 1.1 (6) and with 1.2 (7), and that KIT is SOFT (8), once");
        EDNAME("My Own 1", 5); CHECK(jp_p[P_PW2] == 55, "and a new name takes nothing away");
        EDVALS(v); EDNAME("My Own 1", 1);
        bad_text = 0; hb_module.draw(1); CHECK(!bad_text, "and it draws");
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
        CHECK(save_to == JP_FACTORY, "SAVE starts at the first free slot (%u)", save_to + 1u);
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
        CHECK(cur == JP_FACTORY && !strcmp(lib[cur].name, "MY OWN 1") && !memcmp(lib[cur].p, v, NS) && !ed_named && !edited, "saved there with its name");
        CHECK(!memcmp(&lib[48], &FACTORY[48], sizeof lib[48]), "slot 49 is as it was");
        patch_load(3); v[P_RES] ^= 3; EDVALS(v); EDNAME("MY OWN 1", 1); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
        CHECK(save_to == JP_FACTORY, "changed and sent again: back to its slot (%u)", save_to + 1u);
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_HOME, 0);
        patch_load(JP_FACTORY); EDNAME("NEWNAME", 5); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
        CHECK(!ed_new && save_to == JP_FACTORY && !strcmp(name_now(), "NEWNAME"), "only renamed: the same slot");
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); CHECK(!strcmp(lib[JP_FACTORY].name, "NEWNAME"), "and saved: '%s'", lib[JP_FACTORY].name);
        patch_load(5); CHECK(!strcmp(name_now(), FACTORY[5].name), "another slot: its own name again");
        EDCC(65); EDCC(1); EDCC(5); EDCC(0); EDCC(1); CHECK(!ed_named, "stray values name nothing");
        EDNAME("ABCDEFGHIJKLMNOP", 1); CHECK(!strncmp(ed_name, "ABCDEFGHIJKL", 12), "a long name: 12 letters"); hb_module.draw(1);
        EDCC(3); out_ln = 0; for (int i = 0; i < 20; i++) { run_ms(18); hb_module.draw(0); }
        CHECK(out_ln == 0, "the editor's own sound is not sent back (%u)", out_ln);
        for (uint32_t s = 0; s < JP_FACTORY; s++) {
            char nm[13] = ""; uint32_t n = 0, ok = 1;
            EDCC(3); out_ln = 0; hb_module.ui(HB_EV_ENC | HB_ENC_PRESETS, 1); run_ms(400);
            for (int i = 0; i < 10; i++) { uint32_t b = out_ln; run_ms(18); hb_module.draw(0); if (out_ln - b > 9u) ok = 0; }
            if (out_log[0][0] != 119 || out_log[0][1] != 2 || out_log[out_ln - 1][1] != 1) ok = 0;
            for (uint32_t i = 1; i <= NP; i++) if (out_log[i][0] != P_CC[i - 1] || (out_log[i][1] * knob_of(i - 1)->max * 2u + 127u) / 254u != slot_val(cur, i - 1)) ok = 0;
            for (uint32_t i = NP + 2; i < out_ln - 1 && n < 12; i++) nm[n++] = (char)out_log[i][1];
            if (!ok || strncmp(nm, lib[cur].name, 12)) CHECK(0, "slot %u to the editor: '%s'", cur + 1u, nm);
        }
        CHECK(1, "PRESETS: every sound goes to the editor whole, a few messages at a time");
        run_ms(6000); hb_module.draw(0); patch_load(9); out_ln = 0; for (int i = 0; i < 20; i++) { run_ms(18); hb_module.draw(0); }
        CHECK(out_ln == 0, "the editor is gone: silent again");
        EDCC(3); for (int i = 0; i < 20; i++) { run_ms(18); hb_module.draw(0); } CHECK(out_ln > NP, "and back: it hears what was chosen meanwhile");
        /* the drum kit: 8 SOFT, 9 HARD, both ways, and never back to the one who said it */
        { const jp_knob_t *kit = &PAGES[PG_KIT].k[0];
          #define HEARD(v) (out_ln == 1 && out_log[0][0] == 119 && out_log[0][1] == (v))
          #define POLL() do { EDCC(3); out_ln = 0; for (int i_ = 0; i_ < 20; i_++) { run_ms(18); hb_module.draw(0); } } while (0)
          POLL(); saves = 0; EDCC(9); CHECK(valget(kit) == 1, "9 from the editor: HARD"); POLL(); CHECK(out_ln == 0, "not sent back (%u)", out_ln);
          for (int i = 0; i < 300; i++) { run_ms(18); hb_module.draw(0); } CHECK(saves == 1, "and stored in the pause (%d)", saves);
          EDCC(3); hb_module.draw(0); out_ln = 0; EDCC(4); hb_module.draw(0); CHECK(out_ln == 3 && out_log[2][1] == 9, "asked: it is HARD (9)");
          page = PG_KIT; hb_module.ui(HB_EV_ENC | HB_ENC_KNOB1, -1); POLL(); CHECK(valget(kit) == 0 && HEARD(8), "turned here: the editor hears of it, once (%u)", out_ln);
          { uint8_t w[3] = {'w', 177, (uint8_t)(128 + jp_dk[0][0])}; hb_module.data(w, 3); } POLL(); CHECK(HEARD(9), "written by USB: that too");
          EDCC(0); EDCC(65); EDCC(8); EDCC(66); EDCC(5); CHECK(valget(kit) == 0 && !strcmp(name_now(), "AB"), "in the middle of a name: both come right ('%s')", name_now());
          run_ms(6000); hb_module.draw(0); hb_module.ui(HB_EV_ENC | HB_ENC_KNOB1, 1); out_ln = 0; for (int i = 0; i < 20; i++) { run_ms(18); hb_module.draw(0); } CHECK(out_ln == 0, "no editor there: nothing is said");
          POLL(); CHECK(HEARD(9), "and when one comes it is told (%u)", out_ln); }
        printf("%s\n", fails ? "EDITOR TESTS FAILED" : "all editor tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "midi")) {      /* MIDI clock, CC in and out, the knobs' glide */
        int fails = 0;
        for (uint32_t i = 0; i < JP_FACTORY; i++) {     /* every factory name draws whole, the 12-letter ones too */
            patch_load(i); page = PG_VCO1; bad_text = 0; hb_module.draw(1);
            if (bad_text) CHECK(0, "sound %u (%.12s) draws a character outside the font", i + 1u, FACTORY[i].name);
        }
        CHECK(1, "all factory names draw within the font");
        patch_load(pn("BASS EIGHT"));
        for (int i = 0; i < 16; i++) { jp_seq[i] = (uint8_t)(48 + (i & 3)); jp_seq2[i] = SEQ_REST; }
        jp_g[G_SEQLEN] = 15; jp_g[G_PLAYMODE] = PM_SEQ; jp_g[G_SWING] = 0; jp_g[G_TEMPO] = 0;   /* TEMPO 40: not followed */
        hb_module.midi(0xFA, 0, 0);
        uint8_t st0 = ck_step;
        clock_ticks(192, 100.0);                /* 100 BPM: 192 ticks = 32 sixteenths */
        CHECK(jp_ext == 1, "clock seen: EXT");
        CHECK((uint8_t)(ck_step - st0) >= 31 && (uint8_t)(ck_step - st0) <= 33, "32 sixteenths from 192 ticks (%u)", (uint8_t)(ck_step - st0));
        CHECK(jp_ext_bpm > 97.0f && jp_ext_bpm < 103.0f, "tempo measured %.1f BPM", jp_ext_bpm);
        { char b[24]; val_text(&PAGES[PG_ARP].k[2], jp_g[G_TEMPO], b); CHECK(!strncmp(b, "EXT", 3), "TEMPO shows '%s'", b); }
        hb_module.midi(0xFC, 0, 0); run_ms(700); hb_module.draw(0);
        CHECK(jp_seq_play == 0 && jp_ext == 0, "STOP, then no clock: internal again");
        jp_g[G_SWING] = 127; hb_module.midi(0xFA, 0, 0); st0 = 0;   /* START: from step 0 */
        clock_ticks(96, 100.0);
        CHECK((uint8_t)(ck_step - st0) >= 15 && (uint8_t)(ck_step - st0) <= 17, "swung: still 16 sixteenths in 96 ticks (%u)", (uint8_t)(ck_step - st0));
        hb_module.midi(0xFC, 0, 0); run_ms(700); hb_module.draw(0); jp_g[G_SWING] = 0;
        /* CC in */
        hb_module.midi(0xB0, 74, 0);   CHECK(jp_p[P_CUTOFF] == 0, "CC74 0 -> cutoff 0");
        hb_module.midi(0xB0, 74, 127); CHECK(jp_p[P_CUTOFF] == 127, "CC74 127 -> cutoff 127");
        hb_module.midi(0xB0, 14, 127); CHECK(jp_p[P_V1WAVE] == 3, "CC14 127 -> VCO-1 wave %u (SQR)", jp_p[P_V1WAVE]);
        hb_module.midi(0xB0, 14, 50);  CHECK(jp_p[P_V1WAVE] == 1, "CC14 50 -> VCO-1 wave %u (SAW)", jp_p[P_V1WAVE]);
        hb_module.midi(0xB0, 112, 127); CHECK(jp_p[P_ASSIGN] == AS_SOLO_TR, "CC112 127 -> assign %u (SOLO TR)", jp_p[P_ASSIGN]);
        hb_module.midi(0xB0, 112, 0);
        { int all = 1; for (int i = 0; i < NP; i++) if (!knob_of((uint32_t)i)) { all = 0; printf("  no knob for %d\n", i); }
          CHECK(all, "every patch value has a knob (and so a CC)"); }
        { int dup = 0; for (int i = 0; i < NP; i++) for (int j = i + 1; j < NP; j++) if (P_CC[i] == P_CC[j]) dup = 1;
          CHECK(!dup, "no CC twice"); }
        /* CC out */
        page = PG_VCF; out_n = 0; hb_module.ui(HB_EV_ENC | HB_ENC_KNOB1, -1);
        CHECK(out_n == 1 && out_st == 0xB0 && out_d1 == 74 && out_d2 == 126, "a turn sends CC%u %u", out_d1, out_d2);
        /* the glide */
        patch_load(pn("BASS EIGHT")); run_ms(200);
        jp_p[P_CUTOFF] = 0; run_ms(200); float c0 = jcl[0].cut;
        jp_p[P_CUTOFF] = 127; block(); float c1 = jcl[0].cut; run_ms(250); float c2 = jcl[0].cut;
        CHECK(c0 < 0.05f && c1 > 0.1f && c1 < 4.0f && c2 > 9.8f, "cutoff glides: %.2f -> %.2f -> %.2f (of 10)", c0, c1, c2);
        /* the knobs: a click a step where there are steps, further with speed where there are none */
        #define TURN(n, dir, ms) for (int t_ = 0; t_ < (n); t_++) { hb_module.ui(HB_EV_ENC | HB_ENC_KNOB1, dir); run_ms(ms); }
        {
            int c;
            run_ms(600); page = PG_VCF; jp_p[P_CUTOFF] = 0; TURN(6, 1, 300);
            CHECK(jp_p[P_CUTOFF] == 6, "CUTOFF, 6 slow clicks: %u", jp_p[P_CUTOFF]);
            jp_p[P_CUTOFF] = 0; run_ms(600); for (c = 0; jp_p[P_CUTOFF] < 127 && c < 200; c++) TURN(1, 1, 60);
            CHECK(c >= 18 && c <= 38, "CUTOFF 0 to 10 in %d brisk clicks", c);
            jp_p[P_CUTOFF] = 0; run_ms(600); for (c = 0; jp_p[P_CUTOFF] < 127 && c < 200; c++) TURN(1, 1, 24);
            CHECK(c >= 12 && c <= 22, "and in %d quick ones", c);
            hb_module.ui(HB_EV_ENC | HB_ENC_KNOB1, -1);
            CHECK(jp_p[P_CUTOFF] == 126, "turned back: one at first (%u)", jp_p[P_CUTOFF]);
            run_ms(600); page = PG_VCO1; jp_p[P_V1WAVE] = 0; TURN(2, 1, 12);
            CHECK(jp_p[P_V1WAVE] == 2, "WAVE, 2 quick clicks: 2 steps (%u)", jp_p[P_V1WAVE]);
            run_ms(600); page = PG_SEQ; jp_g[G_SEQLEN] = 0;
            for (c = 0; c < 9; c++) { hb_module.ui(HB_EV_ENC | HB_ENC_KNOB2, 1); run_ms(12); }
            CHECK(jp_g[G_SEQLEN] == 9, "LENGTH, 9 quick clicks: 9 steps (%u)", jp_g[G_SEQLEN]);
            run_ms(600); page = PG_VCO2; jp_p[P_V2FINE] = 40;
            for (c = 0; c < 60 && jp_p[P_V2FINE] < 64; c++) { hb_module.ui(HB_EV_ENC | HB_ENC_KNOB3, 1); run_ms(24); }
            CHECK(jp_p[P_V2FINE] == 64, "FINE stops at its middle (%u)", jp_p[P_V2FINE]);
            jp_g[G_SEQLEN] = 15; run_ms(600);
        }
        /* 256 slots in two banks: SAVE writes only the slot's bank, both come back; bank select + program change */
        CHECK(!strcmp(lib[JP_PATCHES - 1].name, "USER 256"), "slot 256: %s", lib[JP_PATCHES - 1].name);
        patch_load(3); jp_p[P_CUTOFF] = 33;
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
        for (int i = 0; i < 14; i++) { run_ms(18); hb_module.ui(HB_EV_ENC | HB_ENC_PRESETS, 1); }
        CHECK(save_to > 40, "14 quick PRESETS clicks: slot %u", save_to + 1u);
        run_ms(600); { uint8_t w = save_to; for (int i = 0; i < 5; i++) { hb_module.ui(HB_EV_ENC | HB_ENC_PRESETS, -1); run_ms(200); }
          CHECK(save_to == w - 5, "5 slow ones back: 5 slots"); }
        save_to = 199;
        fbank_writes[0] = fbank_writes[1] = 0;
        hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
        CHECK(fbank_writes[0] == 0 && fbank_writes[1] == 1, "SAVE to 200: only bank 2 written (%d, %d)", fbank_writes[0], fbank_writes[1]);
        patch_load(5); jp_p[P_CUTOFF] = 44; hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0); hb_module.ui(HB_EV_BTN_DOWN | HB_BTN_SAVE, 0);
        CHECK(fbank_writes[0] == 1 && fbank_writes[1] == 1, "SAVE to 6: only bank 1 written (%d, %d)", fbank_writes[0], fbank_writes[1]);
        start();
        CHECK(lib[199].p[P_CUTOFF] == 33 && lib[5].p[P_CUTOFF] == 44, "both banks back after a restart (%u, %u)", lib[199].p[P_CUTOFF], lib[5].p[P_CUTOFF]);
        hb_module.midi(0xB0, 0, 1); hb_module.midi(0xC0, 71, 0);
        CHECK(cur == 199, "bank select 1 + program 71: slot %u (200)", cur + 1u);
        hb_module.midi(0xB0, 0, 0); hb_module.midi(0xC0, 0, 0);
        CHECK(cur == 0, "bank select 0 + program 0: slot %u (1)", cur + 1u);
        { char b[8]; val_text(&PAGES[PG_KEYMODE].k[1], 199, b); CHECK(!strcmp(b, "200"), "LOWER shows %s", b); }
        printf("%s\n", fails ? "MIDI TESTS FAILED" : "all MIDI tests ok");
        return fails ? 1 : 0;
    } else if (!strcmp(argv[1], "bench")) {
        int nv = argc > 3 ? atoi(argv[3]) : 8;  /* bench [voices]: STRINGS 88, that many keys */
        patch_load(pn("SPACE STRING"));
        jp_g[G_VOICES] = nv > 12 ? VO_16 : nv > 8 ? VO_12 : VO_8;
        if (argc > 4) jp_g[G_REVTYPE] = (uint8_t)atoi(argv[4]);   /* bench [voices] [reverb type] */
        jp_p[P_DLYSEND] = argc > 5 ? (uint8_t)atoi(argv[5]) : 0;    /* [delay amount] */
        if (argc > 6) jp_p[P_FLMODE] = (uint8_t)atoi(argv[6]);      /* [1 flanger, 2 phaser] */
        for (int i = 0; i < nv; i++) on(40 + i * 3, 100);
        run_ms(200);
        clock_t t = clock();
        for (int i = 0; i < 2000; i++) block();
        double us = (double)(clock() - t) / CLOCKS_PER_SEC * 1e6 / 2000;
        printf("%d keys, %u voices sounding: %.1f us per 256-frame block on this computer (the block lasts 5805 us)\n",
               nv, jp_active, us);
    }
    return 0;
}
