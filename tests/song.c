/* SPDX-License-Identifier: GPL-3.0-only */
/* URANUS 16: render one part of a song. Events on stdin, one per line, sorted by frame:
 *   <frame> P <patch 0..63>        load a patch
 *   <frame> V <param> <value>      set a patch value
 *   <frame> N <note> <velocity>    note on
 *   <frame> F <note>               note off
 *   <frame> D <note> <velocity>    a drum (General MIDI note, channel 10)
 *   <frame> G <global> <value>     set a global value
 *   <frame> E                      the end
 * cc -O2 -Itests -Imodules/uranus88 tests/song.c -o build/song && build/song out.raw < part.txt
 * Writes float32 stereo interleaved, 44.1 kHz. */
#include <stdio.h>
#include <string.h>
#include "../modules/uranus88/uranus88.c"

static uint32_t now;
static uint32_t f_ms(void) { return now; }
static uint32_t f_ticks(void) { return 0; }
static void f_log(const char *s) { (void)s; }
static void f_log_u32(const char *s, uint32_t v) { (void)s; (void)v; }
static void f_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
static void f_text(int32_t x, int32_t y, int32_t w, uint32_t b, const char *s, uint16_t c, uint32_t ce) { (void)x; (void)y; (void)w; (void)b; (void)s; (void)c; (void)ce; }
static void f_cv_begin(int32_t w, int32_t h, uint16_t c) { (void)w; (void)h; (void)c; }
static void f_cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
static void f_cv_line(int32_t a, int32_t b, int32_t c, int32_t d, uint16_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
static void f_cv_pixel(int32_t x, int32_t y, uint16_t c) { (void)x; (void)y; (void)c; }
static void f_cv_text(int32_t x, int32_t y, uint32_t b, const char *s, uint16_t c) { (void)x; (void)y; (void)b; (void)s; (void)c; }
static void f_cv_blit(int32_t x, int32_t y) { (void)x; (void)y; }
static void f_led(uint32_t a, uint32_t b) { (void)a; (void)b; }
static uint32_t f_rand(void) { return 0; }
static int f_load(void *p, uint32_t n) { (void)p; (void)n; return -1; }
static void f_save(const void *p, uint32_t n) { (void)p; (void)n; }
static void f_midi_send(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }
static uint32_t f_master(void) { return 4096; }
static int32_t f_text_w(uint32_t b, const char *s) { (void)b; return (int32_t)strlen(s) * 8; }
static int f_bank_load(void *p, uint32_t n) { (void)p; (void)n; return -1; }
static int f_bank_save(const void *p, uint32_t n) { (void)p; (void)n; return 0; }
static int f_bank_load_n(uint32_t b, void *p, uint32_t n) { (void)b; (void)p; (void)n; return -1; }
static int f_bank_save_n(uint32_t b, const void *p, uint32_t n) { (void)b; (void)p; (void)n; return -1; }
static uint32_t f_bank_free(void) { return 0; }
static int f_c1_run(void (*fn)(uint32_t), uint32_t a) { fn(a); return 1; }
static int f_c1_wait(void) { return 0; }

int main(int argc, char **argv)
{
    static hb_host_t h;
    FILE *o = fopen(argv[1], "wb");
    char line[128];
    uint32_t frame = 0, at;
    int32_t out[512];
    float f[512];
    (void)argc;
    h.abi = HB_ABI; h.size = sizeof h; h.ms = f_ms; h.ticks = f_ticks; h.log = f_log; h.log_u32 = f_log_u32;
    h.fill = f_fill; h.text = f_text; h.cv_begin = f_cv_begin; h.cv_rect = f_cv_rect; h.cv_line = f_cv_line;
    h.cv_pixel = f_cv_pixel; h.cv_text = f_cv_text; h.cv_blit = f_cv_blit; h.led = f_led; h.rand = f_rand;
    h.load = f_load; h.save = f_save; h.midi_send = f_midi_send; h.master = f_master; h.text_w = f_text_w;
    h.bank_load = f_bank_load; h.bank_save = f_bank_save; h.bank_load_n = f_bank_load_n; h.bank_save_n = f_bank_save_n; h.bank_free = f_bank_free; h.c1_run = f_c1_run; h.c1_wait = f_c1_wait;
    hb_module.init(&h);
    jp_g[G_VOICES] = VO_8;
    while (fgets(line, sizeof line, stdin)) {
        char t;
        int a = 0, b = 0;
        if (sscanf(line, "%u %c %d %d", &at, &t, &a, &b) < 2) continue;
        while (frame + 256u <= at) {
            int i;
            memset(out, 0, sizeof out);
            hb_module.render(out, 256);
            for (i = 0; i < 512; i++) f[i] = (float)out[i] / 32768.0f;
            fwrite(f, 4, 512, o);
            frame += 256u;
            now = frame / 44u;
        }
        if (t == 'P') patch_load((uint32_t)a);
        else if (t == 'V') jp_p[a] = (uint8_t)b;
        else if (t == 'N') hb_module.midi(0x90, (uint32_t)a, (uint32_t)b);
        else if (t == 'F') hb_module.midi(0x80, (uint32_t)a, 0);
        else if (t == 'D') hb_module.midi(0x99, (uint32_t)a, (uint32_t)b);   /* channel 10: the 808 */
        else if (t == 'G') jp_g[a] = (uint8_t)b;
        else if (t == 'E') break;
    }
    fclose(o);
    return 0;
}
