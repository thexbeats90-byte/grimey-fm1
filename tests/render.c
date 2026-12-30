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
static float A[88200 * 10], C[88200 * 10];
static void take(const loop_t *l, float *o)  /* two bars from the top, always from the same state */
{
    int i;
    gr_panic(); memset(&F, 0, sizeof F); memset(echo_b, 0, sizeof echo_b); memset(comb_b, 0, sizeof comb_b); memset(ap_b, 0, sizeof ap_b);
    memset(wow_b, 0, sizeof wow_b); memset(wid_b, 0, sizeof wid_b); noise = 77; for (i = 0; i < NLAY; i++) lev[i] = (float)l->level[i] / 100.0f;
    pend = 0; gr_set(l, 1); gr_play(1);
    for (i = 0; i < 88200 * 10; i += 512) { float b[512]; int k; gr_render(b, 256); for (k = 0; k < 512 && i + k < 88200 * 10; k++) o[i + k] = b[k]; }
}
static double differ(const loop_t *l)     /* dB of what changed against take A */
{
    double e = 0, s = 0; int i; take(l, C);
    for (i = 0; i < 88200 * 10; i++) { e += (double)(A[i] - C[i]) * (A[i] - C[i]); s += (double)A[i] * A[i]; }
    return 10 * log10(e / s + 1e-12);
}
static double keydiff(int a, int b, float *t[]) /* dB of the difference of two takes of the same length */
{
    double e = 0, s = 0; int i;
    for (i = 0; i < 44100; i++) { e += (double)(t[a][i] - t[b][i]) * (t[a][i] - t[b][i]); s += (double)t[a][i] * t[a][i] + (double)t[b][i] * t[b][i]; }
    return 10 * log10(e / (s + 1e-9) + 1e-12);
}
static void clean(loop_t *c) { c->attack = 0; c->vinyl = c->tape = c->dist = c->wow = c->flutter = c->room = c->echo = c->width = c->trem = 0; c->locut = 0; c->cut = 100; c->level[L_DUST] = 0; }
static void still(void) { gr_panic(); memset(&F, 0, sizeof F); memset(echo_b, 0, sizeof echo_b); memset(comb_b, 0, sizeof comb_b); memset(ap_b, 0, sizeof ap_b); memset(wow_b, 0, sizeof wow_b); memset(wid_b, 0, sizeof wid_b); noise = 77; pend = 0; }
static void half_s(float *o) { float b[512]; int i, j; for (i = 0; i < 44100; i += 256) { gr_render(b, 256); for (j = 0; j < 256 && i + j < 44100; j++) o[i + j] = b[2 * j]; } }
static int keys(void)                     /* the keyboard: 16 chops and 11 of them backwards, on every record: stopped and over the loop */
{
    static float *t[27], bg[44100]; loop_t l; int r, k, j, m, n = 0; double worst[2] = {99, 99}, low = 0, leak = -99; char s[96];
    for (k = 0; k < 27; k++) t[k] = malloc(44100 * 4);
    gr_init(); gr_defaults(&l);
    for (r = 0; r < NREC; r++) {
        int q; for (q = 1; q < 16; q++) if (REC[r].pad[q] <= REC[r].pad[q - 1]) n++;
        if (REC[r].pad[0] || REC[r].pad[15] * 16u >= REC[r].len) n++;
        for (m = 0; m < 2; m++) {
            float b[512];
            gr_new(&l, 77u + (uint32_t)r, 1); l.rec = l.timb[0] = (uint8_t)r; l.bpm = (uint8_t)gr_natural_bpm(&l); clean(&l);
            for (k = 0; k < 27; k++) {
                int pad = PAD(k < 16 ? k : k - 16, k > 15, 2); double p = 0;
                still(); gr_set(&l, 1); gr_render(b, 256); if (m) { gr_play(1); half_s(bg); }
                gr_live(L_LOOP, pad, 100); half_s(t[k]); gr_live(L_LOOP, pad, 0);
                for (j = 0; j < 44100; j++) p += (double)t[k][j] * t[k][j];
                p = 10 * log10(p / 44100 + 1e-12); if (p < low) low = p;
                for (j = 0; j < k; j++) { double d = keydiff(j, k, t); if (d < worst[m]) worst[m] = d; if (d < -5) printf("     alike: %s, keys %d and %d, %.1f dB\n", REC[r].name, j + 1, k + 1, d); }
            }
        }
    }
    ok(n == 0, "every record has sixteen chops, in order");
    for (m = 0; m < 2; m++) { snprintf(s, sizeof s, "all 27 keys differ on %d records, %s (closest pair %.0f dB)", NREC, m ? "running" : "stopped", worst[m]); ok(worst[m] > -6, s); }
    snprintf(s, sizeof s, "no key is silent (quietest %.0f dB)", low); ok(low > -40, s);
    {   /* over the loop, a chop held is all there is of the record; let go, the loop is back */
        float b[512]; double e = 0, q = 0; clean(&l); l.mute = 0x1E;
        still(); gr_set(&l, 1); gr_render(b, 256); gr_live(L_LOOP, PAD(4, 0, 2), 100); half_s(t[0]);
        still(); gr_set(&l, 1); gr_render(b, 256); gr_play(1); gr_live(L_LOOP, PAD(4, 0, 2), 100); half_s(t[1]);
        for (j = 4000; j < 40000; j++) { e += (double)(t[0][j] - t[1][j]) * (t[0][j] - t[1][j]); q += (double)t[0][j] * t[0][j]; }
        leak = 10 * log10(e / q + 1e-12); snprintf(s, sizeof s, "the loop makes way for a chop (%.0f dB left of it)", leak); ok(leak < -30, s);
        gr_live(L_LOOP, PAD(4, 0, 2), 0); half_s(t[0]); half_s(t[0]); for (e = 0, j = 0; j < 44100; j++) e += (double)t[0][j] * t[0][j]; ok(e / 44100 > 1e-4, "and comes back");
    }
    {   /* the pitch knob, with a chop sounding: a fifth up is a fifth up, at once */
        double e = 0, q = 0, p = 4; int i; static float u[2][44100]; loop_t c = l; clean(&c); c.pitch = 5;
        for (k = 0; k < 2; k++) { float b[512]; c.pitch = 5; still(); gr_set(&c, 1); gr_render(b, 256); gr_live(L_LOOP, PAD(0, 0, 2), 100); if (k) { c.pitch = 12; gr_set(&c, 1); } half_s(u[k]); gr_live(L_LOOP, 0, 0); }
        for (i = 4000; i < 28000; i++) { double x = (i - p) * 1.498307 + p, f = x - (int)x, y = u[0][(int)x] * (1 - f) + u[0][(int)x + 1] * f; e += (y - u[1][i]) * (y - u[1][i]); q += y * y; }
        snprintf(s, sizeof s, "pitch, seven up, while it sounds: a fifth (%.0f dB off)", 10 * log10(e / q)); ok(e / q < 0.05, s);
    }
    {   /* one shot: a tap plays the whole chop; hold: a tap is a tap */
        double e[2] = {0, 0}; float b[512]; for (k = 0; k < 2; k++) { still(); l.shot = (uint8_t)k; gr_set(&l, 1); gr_render(b, 256); gr_live(L_LOOP, PAD(2, 0, 2), 100); gr_render(b, 256); gr_live(L_LOOP, PAD(2, 0, 2), 0); half_s(t[k]); for (j = 11025; j < 17640; j++) e[k] += (double)t[k][j] * t[k][j]; }
        ok(e[0] < 0.01 * e[1], "KEYS: HOLD stops with the key, ONE SHOT plays on"); l.shot = 0;
    }
    return fails != 0;
}
static int knobs(void)                    /* every knob and preset must be heard */
{
    static const char *const N[GR_NKNOB] = {"cut", "vinyl", "reverb", "distort", "cassette", "echo", "low cut", "tremolo", "wow", "flutter", "low", "mid", "high", "width", "attack", "length", "release", "chop", "repeat", "reverse", "holes", "tune"};
    loop_t l, m; int i, k; char t[80]; uint8_t *p;
    gr_init(); gr_defaults(&l); l.style = ST_BRUTAL; gr_new(&l, 11, 1); l.start = 0; l.level[L_LEAD] = 60;
    for (i = 0; i < GR_NKNOB; i++) {
        double lo = 200; int v, was; m = l; p = &m.cut + i;
        for (k = 0; k < 4; k++) {                          /* from each quarter to the next */
            double d; v = k * 25; was = v; *p = (uint8_t)was; take(&m, A); *p = (uint8_t)(v + 25); d = differ(&m); if (d < lo) lo = d; }
        snprintf(t, sizeof t, "%s: every quarter turn is heard (least %.0f dB)", N[i], lo); ok(lo > -36, t);
    }
    {   /* chop, repeat, reverse, holes: on any seed, not only this one */
        int n[4] = {0, 0, 0, 0}, s; for (s = 0; s < 4000; s++) for (i = 0; i < 4; i++) for (k = 0; k < 4; k++) { uint8_t x[NSLOTS], y[NSLOTS]; gr_new(&m, (uint32_t)s * 7919u + 1u, 1); m.chop = 30; m.repeat = m.reverse = m.holes = 0; p = &m.chop + i; *p = (uint8_t)(k * 25); gen_slots(&m, x); *p = (uint8_t)(k * 25 + 25); gen_slots(&m, y); n[i] += !memcmp(x, y, NSLOTS); }
        for (i = 0; i < 4; i++) { snprintf(t, sizeof t, "%s: a quarter turn does nothing in %d of 16000", N[17 + i], n[i]); ok(n[i] == 0, t); }
    }
    m = l; m.start = 0; take(&m, A); m.start = 6; ok(differ(&m) > -10, "start is heard"); m = l; m.flip = 12; take(&m, A); m.flip = 9; ok(differ(&m) > -10, "flip is heard");
    for (i = 1; i < NTIME; i++) { m = l; m.echo = 60; m.etime = (uint8_t)(i - 1); take(&m, A); m.etime = (uint8_t)i; ok(differ(&m) > -20, "echo time is heard"); }
    for (i = 1; i < NDIV; i++) { m = l; m.trem = 60; m.trate = (uint8_t)(i - 1); take(&m, A); m.trate = (uint8_t)i; ok(differ(&m) > -20, "tremolo rate is heard"); }
    for (i = 0; i < NLAY; i++) {          /* each layer's presets, alone */
        double worst = 99; m = l; m.mute = (uint8_t)(0x1F & ~(1 << i)); m.level[i] = 90;
        for (k = 1; k < gr_ntimb(i); k++) {
            double d; m.timb[i] = 0; if (i == L_LOOP) m.rec = 0; take(&m, A);
            m.timb[i] = (uint8_t)k; if (i == L_LOOP) m.rec = (uint8_t)k; d = differ(&m); if (d < worst) worst = d; }
        snprintf(t, sizeof t, "layer %d: all %d presets differ (%.0f dB)", i, gr_ntimb(i), worst); ok(worst > -20, t);
    }
    take(&l, A); m = l; m.pitch = (uint8_t)(l.pitch + 1); ok(differ(&m) > -10, "pitch is heard"); m = l; m.bpm = (uint8_t)(l.bpm + 6); ok(differ(&m) > -10, "bpm is heard");
    m = l; m.swing = 50; take(&m, A); m.swing = 66; ok(differ(&m) > -20, "swing is heard");
    m = l; take(&m, A); m.ed[2] = 9 | PL_REV << 4; ok(differ(&m) > -20, "an edited step is heard"); m.ed[2] = 9 | 2 << 6; ok(differ(&m) > -20, "and its repeats"); m.ed[2] = 9 | 3 << 6; ok(differ(&m) > -20, "and late");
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
    if (argc > 1 && !strcmp(argv[1], "keys")) return keys();
    gr_init(); gr_defaults(&l);
    {   /* the decoder gives what crate/codec.py meant */
        double s = 0; int k, j, n;
        for (k = 0; k < NREC + NINST; k++) for (n = (int)src_nf(k), i = 0; i < n; i++) { int16_t *x; uint8_t u = frame(k, (uint32_t)i), v = frame(k, (uint32_t)((i + 1) % n)); x = fr_b[u] + FN; for (j = 0; j < FN; j++) s += abs(lim(2 * (x[j] + fr_b[v][j]), -32768, 32767)); }
        printf("crate %.0f of %.0f\n", s, (double)CRATE_SUM); ok(fabs(s / (double)CRATE_SUM - 1) < 1e-5, "the crate is decoded as it was made");
    }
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
    for (i = 0; i < NTRK; i++) { int k = 64; gr_live(i, k, 100); meter(); run(0, 22050); ok(peak > 0.02, "a key sounds"); gr_live(i, k, 0); run(0, 44100 * 5); meter(); run(0, 4410); ok(peak < 0.003, "and lets go"); }
    gr_play(1); run(0, 44100); gr_live(L_DUST, 60, 100); run(0, 44100); l.level[L_DUST] = 0; gr_set(&l, 0); run(0, 44100 * 4); meter(); run(0, 4410); ok(peak < 0.01, "a key on DUST stops the tape"); gr_live(L_DUST, 60, 0); run(0, 44100); meter(); run(0, 44100); ok(peak > 0.05, "and lets it run");
    printf(fails ? "%d FAILED\n" : "all ok\n", fails); return fails != 0;
}
