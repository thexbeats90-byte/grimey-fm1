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
static int many(int from, int to)         /* loops from..to: notes in range, nothing blows up */
{
    loop_t l; int i, s, range = 1; long b2 = 0, c2 = 0, t2 = 0; double lo = 99, hi = -99;
    gr_init(); gr_defaults(&l);
    for (i = from; i < to; i++) {
        l.style = (uint8_t)(i % 4); l.bars = (uint8_t)(1 << (i % 3)); gr_new(&l, (uint32_t)i * 2654435761u + 5u, 1);
        gr_set(&l, 1); gr_play(1); meter(); run(0, 44100 * 5 / 2);
        b2 += bad; c2 += clip; t2 += cnt; if (rms() < lo) lo = rms(); if (rms() > hi) hi = rms();
        for (s = 0; s < l.bars * 16; s++) {
            int t, j;
            for (t = 0; t < NTRK; t++)
                for (j = 0; j < 4; j++) { int n = pat[cur].t[t].n[s][j]; if (n && (n < 34 || n > 97)) range = 0; }
        }
    }
    printf("loops %d..%d: rms %.1f .. %.1f dB, clipped %.4f %%\n", from, to, lo, hi, 100.0 * (double)c2 / (double)t2);
    ok(!b2, "no NaN, within full scale"); ok(range, "notes in range"); ok(hi - lo < 16, "a similar level");
    return fails != 0;
}
int main(int argc, char **argv)
{
    static const char *const SN[] = {"queens", "buffalo", "loop", "brutal"};
    const char *dir = argc > 1 ? argv[1] : ".";
    loop_t l, m; int st, i; char n[64]; FILE *f;
    if (argc > 3 && !strcmp(argv[1], "loops")) return many(atoi(argv[2]), atoi(argv[3]));
    gr_init(); gr_defaults(&l);
    for (st = 0; st < NSTYLE; st++)
        for (i = 1; i <= 2; i++) {
            l.style = (uint8_t)st; l.bars = i == 1 ? 2 : 4; l.lock = 0;
            gr_new(&l, (uint32_t)(st * 77 + i * 1009), 1);
            gr_panic(); gr_set(&l, 1); gr_play(1); run(0, 256);
            gr_play(1); meter(); snprintf(n, sizeof n, "%s-%d", SN[st], i); f = wopen(dir, n);
            run(f, (long)(44100.0 * 60 / l.bpm * 4 * l.bars * (l.bars == 2 ? 2 : 1))); wclose(f);
            printf("%-10s %d bpm key %d prog %d  peak %.2f rms %.1f dB clip %ld\n", n, l.bpm, l.root, l.prog, peak, rms(), clip);
            ok(!bad && peak > 0.2 && rms() > -28 && clip < cnt / 2000, n);
        }
    /* dark: no major triad in a chord, nor in what keys and pad start together */
    { int ty, a, b, c, mj = 0; for (ty = 0; ty < NTYPE; ty++) for (a = 0; a < 4; a++) for (b = 0; b < 4; b++) for (c = 0; c < 4; c++)
        if ((CH[ty][b] - CH[ty][a] + 24) % 12 == 4 && (CH[ty][c] - CH[ty][a] + 24) % 12 == 7) mj = 1;
      ok(!mj, "no major triads"); }
    /* clean: a held note never repeats a sample value for long (no rate or bit reduction) */
    { float b[512]; int k, same = 0; l.level[L_DUST] = 0; gr_set(&l, 1); gr_play(0); run(0, 44100 * 6); gr_live(L_PAD, 57, 110); run(0, 22050);
      for (i = 0; i < 40; i++) { gr_render(b, 256); for (k = 2; k < 512; k++) same += b[k] == b[k - 2]; }
      gr_live(L_PAD, 57, 0); run(0, 44100 * 5); ok(same < 20, "no sample-rate or bit reduction"); l.level[L_DUST] = 25; }
    /* the export: six parts, then it stops; the gaps are quiet */
    l.bars = 1; gr_set(&l, 1); gr_export(); f = wopen(dir, "export-sp404");
    { int seen = 0, guard = 0; do { run(f, 256); if (gr_export_part() >= 0) seen |= 1 << gr_export_part(); } while (gr_playing() && ++guard < 20000); ok(seen == 0x3F, "export plays the full loop and five layers"); ok(!gr_playing(), "export stops by itself"); }
    run(f, 44100); wclose(f);
    run(0, 44100 * 8); meter(); run(0, 44100); ok(peak < 0.002, "silent when stopped");
    /* locks: the locked layer and the harmony stay */
    l.lock = 1 << L_KEYS; m = l; gr_new(&l, 4242, 0);
    ok(l.seed[L_KEYS] == m.seed[L_KEYS] && l.root == m.root && l.prog == m.prog && l.bpm == m.bpm, "locked keys: same chords, key and tempo");
    ok(l.seed[L_PAD] != m.seed[L_PAD] && l.seed[L_LEAD] != m.seed[L_LEAD], "the other layers are new");
    /* the same seed gives the same loop */
    { pat_t a, b; memset(&a, 0, sizeof a); memset(&b, 0, sizeof b); build(&a, &l); build(&b, &l); ok(!memcmp(&a, &b, sizeof a), "a saved loop comes back the same"); }
    /* the keys, stopped */
    gr_play(0); run(0, 44100 * 5);
    for (i = 0; i < NTRK; i++) { gr_live(i, 60, 100); meter(); run(0, 8820); ok(peak > 0.02, "a key sounds"); gr_live(i, 60, 0); run(0, 44100 * 5); meter(); run(0, 4410); ok(peak < 0.003, "and lets go"); }
    printf(fails ? "%d FAILED\n" : "all ok\n", fails); return fails != 0;
}
