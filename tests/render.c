/* SPDX-License-Identifier: MPL-2.0 */
/* The engine on a computer: checks it, and writes WAVs. cc -O2 -Itests/.. -I$FM1_BASE/include tests/render.c -lm; ./a.out OUTDIR | loops FROM TO */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../engine.c"
static int fails;
static void ok(int c, const char *w) { printf("%s %s\n", c ? "ok  " : "FAIL", w); fails += !c; }
static void w32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static FILE *wopen(const char *dir, const char *n)
{
    char p[512]; FILE *f; snprintf(p, sizeof p, "%s/%s.wav", dir, n);
    f = fopen(p, "wb"); fwrite("RIFF\0\0\0\0WAVEfmt ", 1, 16, f); w32(f, 16); w32(f, 1 | 2 << 16); w32(f, 44100);
    w32(f, 176400); w32(f, 4 | 16 << 16); fwrite("data\0\0\0\0", 1, 8, f); return f;
}
static void wclose(FILE *f) { uint32_t n = (uint32_t)ftell(f); fseek(f, 4, SEEK_SET); w32(f, n - 8); fseek(f, 40, SEEK_SET); w32(f, n - 44); fclose(f); }
static double peak, sum; static long cnt, bad, clip;
static void run(FILE *f, long frames)
{
    float b[512]; int i;
    for (; frames > 0; frames -= 256) {
        gr_render(b, 256);
        for (i = 0; i < 512; i++) {
            int16_t s; double a = fabs(b[i]);
            if (!(a <= 1.0)) { bad++; b[i] = 0; }
            if (a > 0.975) clip++;
            if (a > peak) peak = a;
            sum += a * a; cnt++;
            s = (int16_t)lrintf(b[i] * 32767.0f); if (f) fwrite(&s, 2, 1, f);
        }
    }
}
static void meter(void) { peak = sum = 0; cnt = bad = clip = 0; }
static double rms(void) { return 20 * log10(sqrt(sum / (double)cnt) + 1e-9); }
static float A[88200 * 7], C[88200 * 7];
static void take(const loop_t *l, float *o)  /* two bars from the top, always from the same state */
{
    int i;
    gr_panic(); memset(&F, 0, sizeof F); memset(echo_b, 0, sizeof echo_b); memset(comb_b, 0, sizeof comb_b); memset(ap_b, 0, sizeof ap_b);
    memset(wow_b, 0, sizeof wow_b); memset(wid_b, 0, sizeof wid_b); noise = 77; for (i = 0; i < NLAY; i++) lev[i] = (float)l->level[i] / 100.0f;
    pend = 0; gr_set(l, 1); gr_play(1);
    for (i = 0; i < 88200 * 7; i += 512) { float b[512]; int k; gr_render(b, 256); for (k = 0; k < 512 && i + k < 88200 * 7; k++) o[i + k] = b[k]; }
}
static double differ(const loop_t *l)     /* dB of what changed against take A */
{
    double e = 0, s = 0; int i; take(l, C);
    for (i = 0; i < 88200 * 7; i++) { e += (double)(A[i] - C[i]) * (A[i] - C[i]); s += (double)A[i] * A[i]; }
    return 10 * log10(e / s + 1e-12);
}
static int knobs(void)                    /* every knob and preset must be heard */
{
    static const char *const N[] = {"cut", "drive", "echo", "room", "attack", "length", "width", "wow", "flutter", "tremolo", "chop", "repeat", "reverse", "holes", "start", "tune", "low cut"};
    loop_t l, m; int i, k; char t[80]; uint8_t *p;
    gr_init(); gr_defaults(&l); l.style = ST_BRUTAL; gr_new(&l, 11, 1); l.start = 0; l.level[L_LEAD] = 60;
    for (i = 0; i < 17; i++) {
        double best = -200; int v; m = l; p = &m.cut + i;
        *p = i == 14 ? 0 : i == 15 ? 50 : i == 0 ? 90 : i == 5 ? 100 : 0; take(&m, A);
        for (k = 1; k <= 3; k++) { double d; v = i == 14 ? k * 4 : i == 15 ? 50 + k * 10 : i == 0 ? 90 - k * 25 : i == 5 ? 100 - k * 25 : k * 33; *p = (uint8_t)v; d = differ(&m); if (d > best) best = d; }
        snprintf(t, sizeof t, "%s is heard (%.0f dB)", N[i], best); ok(best > -30, t);
    }
    for (i = 0; i < NLAY; i++) {          /* each layer's presets, alone */
        double worst = 99; m = l; m.mute = (uint8_t)(0x1F & ~(1 << i)); m.level[i] = 90;
        for (k = 1; k < gr_ntimb(i); k++) {
            double d; m.timb[i] = 0; if (i == L_LOOP) m.rec = 0; take(&m, A);
            m.timb[i] = (uint8_t)k; if (i == L_LOOP) m.rec = (uint8_t)k; d = differ(&m); if (d < worst) worst = d; }
        snprintf(t, sizeof t, "layer %d: all %d presets differ (%.0f dB)", i, gr_ntimb(i), worst); ok(worst > -20, t);
    }
    take(&l, A); m = l; m.pitch = (uint8_t)(l.pitch + 1); ok(differ(&m) > -10, "pitch is heard"); m = l; m.bpm = (uint8_t)(l.bpm + 6); ok(differ(&m) > -10, "bpm is heard");
    m = l; m.swing = 50; take(&m, A); m.swing = 66; ok(differ(&m) > -20, "swing is heard");
    m = l; take(&m, A); m.ed[2] = 9 | PL_REV << 4; ok(differ(&m) > -20, "an edited step is heard"); m.ed[2] = 9 | 2 << 6; ok(differ(&m) > -20, "and its repeats");
    take(&l, A); ok(differ(&l) < -100, "the same loop sounds the same");
    return fails != 0;
}
static int many(int from, int to)         /* loops from..to: nothing blows up, a similar level */
{
    loop_t l; int i; long b2 = 0, c2 = 0, t2 = 0; double lo = 99, hi = -99;
    gr_init(); gr_defaults(&l);
    for (i = from; i < to; i++) {
        l.style = (uint8_t)(i % 4); l.bars = (uint8_t)(1 << (i % 3)); gr_new(&l, (uint32_t)i * 2654435761u + 5u, 1);
        gr_set(&l, 1); gr_play(1); meter(); run(0, 44100 * 5 / 2);
        b2 += bad; c2 += clip; t2 += cnt; if (rms() < lo) lo = rms(); if (rms() > hi) hi = rms();
    }
    printf("loops %d..%d: rms %.1f .. %.1f dB, clipped %.4f %%\n", from, to, lo, hi, 100.0 * (double)c2 / (double)t2);
    ok(!b2, "no NaN, within full scale"); ok(hi - lo < 14, "a similar level"); ok(c2 * 2000 < t2, "hardly any clipping");
    return fails != 0;
}
int main(int argc, char **argv)
{
    static const char *const SN[] = {"queens", "buffalo", "loop", "brutal"};
    const char *dir = argc > 1 ? argv[1] : ".";
    loop_t l, m; int st, i; char n[64]; FILE *f;
    if (argc > 3 && !strcmp(argv[1], "loops")) return many(atoi(argv[2]), atoi(argv[3]));
    if (argc > 1 && !strcmp(argv[1], "knobs")) return knobs();
    gr_init(); gr_defaults(&l);
    for (st = 0; st < NSTYLE; st++)
        for (i = 1; i <= 3; i++) {
            l.style = (uint8_t)st; l.bars = i == 1 ? 2 : 4; l.lock = 0;
            gr_new(&l, (uint32_t)(st * 77 + i * 1009), 1);
            gr_panic(); gr_set(&l, 1); gr_play(1); meter(); snprintf(n, sizeof n, "%s-%d-%s", SN[st], i, REC[l.rec].name); f = wopen(dir, n);
            run(f, (long)(44100.0 * 60 / l.bpm * 4 * l.bars * (l.bars == 2 ? 2 : 1))); wclose(f);
            printf("%-20s %d bpm pitch %+d ghost %d peak %.2f rms %.1f dB clip %ld\n", n, l.bpm, l.pitch - 12, l.timb[L_GHOST], peak, rms(), clip);
            ok(!bad && peak > 0.2 && rms() > -26 && clip < cnt / 2000, n);
        }
    /* the export: six parts, then it stops; the gaps are quiet */
    l.bars = 1; gr_set(&l, 1); gr_export(); f = wopen(dir, "export-sp404");
    { int seen = 0, guard = 0; do { run(f, 256); if (gr_export_part() >= 0) seen |= 1 << gr_export_part(); } while (gr_playing() && ++guard < 20000); ok(seen == 0x3F, "export plays the full loop and five layers"); ok(!gr_playing(), "export stops by itself"); }
    run(f, 44100); wclose(f);
    run(0, 44100 * 8); meter(); run(0, 44100); ok(peak < 0.002, "silent when stopped");
    l.lock = 1 << L_LOOP; m = l; gr_new(&l, 4242, 0);
    ok(l.seed[L_LOOP] == m.seed[L_LOOP] && l.rec == m.rec && l.pitch == m.pitch && l.bpm == m.bpm, "locked loop: same record, pitch and tempo");
    ok(l.seed[L_GHOST] != m.seed[L_GHOST] && l.seed[L_LEAD] != m.seed[L_LEAD], "the other layers are new");
    gr_play(0); run(0, 44100 * 5);        /* the keys, stopped */
    for (i = 0; i < NTRK; i++) { int k = i == L_LOOP ? 5 | 2 << 5 : 64; gr_live(i, k, 100); meter(); run(0, 22050); ok(peak > 0.02, "a key sounds"); gr_live(i, k, 0); run(0, 44100 * 5); meter(); run(0, 4410); ok(peak < 0.003, "and lets go"); }
    gr_play(1); run(0, 44100); gr_live(L_DUST, 60, 100); run(0, 44100); l.level[L_DUST] = 0; gr_set(&l, 0); run(0, 44100 * 4); meter(); run(0, 4410); ok(peak < 0.01, "a key on DUST stops the tape"); gr_live(L_DUST, 60, 0); run(0, 44100); meter(); run(0, 44100); ok(peak > 0.05, "and lets it run");
    printf(fails ? "%d FAILED\n" : "all ok\n", fails); return fails != 0;
}
