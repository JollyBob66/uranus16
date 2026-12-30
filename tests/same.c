/* SPDX-License-Identifier: GPL-3.0-only */
/* The same samples as 1.0.3: built once with that version's module and once with this one (tests/run.sh), it writes a hash of
 * what every factory sound, some hundred random ones, SPLIT and DUAL play. The two files have to be equal.   same OUT [WAV of sound N] */
#include "host_fm1.h"
static uint32_t lcg = 1;
static uint32_t rnd(uint32_t n) { lcg = lcg * 1664525u + 1013904223u; return (lcg >> 12) % n; }
static uint64_t hash;
static void play(uint32_t blocks)
{
    static int32_t out[512];
    for (uint32_t b = 0; b < blocks; b++) {
        memset(out, 0, sizeof out);
        hb_module.render(out, 256);
        for (int i = 0; i < 512; i++) hash = (hash ^ (uint32_t)out[i]) * 1099511628211ull;
        now_ms += 6;
    }
}
static void fresh(void) { hb_module.release(); jp_rng = 0x9E3779B9u; eng_init(); defaults(); play(4); hash = 1469598103934665603ull; }
static void notes(void)
{
    on(48, 100); on(60, 40); play(14); on(67, 120); hb_module.midi(0xB0, 1, 60); play(10); hb_module.midi(0xD0, 110, 0); off(48); play(8);
    hb_module.midi(0xE0, 0, 90); on(72, 90); play(8); off(60); off(67); off(72); hb_module.midi(0xE0, 0, 64); hb_module.midi(0xB0, 1, 0); hb_module.midi(0xD0, 0, 0); play(16);
}
int main(int argc, char **argv)
{
    FILE *f = fopen(argc > 1 ? argv[1] : "/dev/stdout", "w");
    hb_module.init(&HOST);
    for (uint32_t i = 0; i < JP_FACTORY; i++) { fresh(); patch_load(i); notes(); fprintf(f, "%.12s %016llx\n", FACTORY[i].name, (unsigned long long)hash); }
    for (uint32_t i = 0; i < 300; i++) {
        for (uint32_t j = 0; j < sizeof lib[200].p; j++) lib[200].p[j] = (uint8_t)rnd(knob_of(j)->max + 1u);
        fresh(); patch_load(200); notes(); fprintf(f, "random %u %016llx\n", i, (unsigned long long)hash);
    }
    for (uint32_t i = 0; i < 20; i++) {
        fresh(); patch_load(rnd(JP_FACTORY)); jp_g[G_KEYMODE] = i & 1u ? KM_DUAL : KM_SPLIT; jp_g[G_LOWER] = (uint8_t)rnd(JP_FACTORY); hb_module.draw(1);
        notes(); fprintf(f, "two sounds %u %016llx\n", i, (unsigned long long)hash);
    }
    fclose(f);
    return 0;
}
