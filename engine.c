/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1's engine: a loop is made from seeds (gen_*), played by a small voice pool, and put through a bus in
 * stereo at the full rate: low-pass, echo, room, gentle drive, tape wow, dust. Float only, no libm. */
#include "engine.h"
#include "fastmath.h"

/* ----------------------------------------------------------------- tables --- */
static float g_sin[1025];
static inline float sn(float p)          /* sine, p in turns, any p >= 0 */
{
    float x = (p - (float)(int32_t)p) * 1024.0f, f;
    int32_t i = (int32_t)x;
    f = x - (float)i;
    return g_sin[i] + (g_sin[i + 1] - g_sin[i]) * f;
}
static inline float wrap(float p) { return p >= 1.0f ? p - 1.0f : p; }
static float hz(float note) { return 440.0f * fm_exp2f((note - 69.0f) / 12.0f); }
static float coef(float f) { return 1.0f - fm_expf(-FM_TWO_PI * f / GR_SR); }   /* one-pole low-pass */
static float decay(float s) { return fm_expf(-6.9f / (s * GR_SR)); }            /* -60 dB in s seconds */

uint32_t gr_rand(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}
static uint32_t rn(uint32_t *s, uint32_t n) { return (gr_rand(s) >> 8) % n; }
static int pct(uint32_t *s, uint32_t p) { return rn(s, 100) < p; }

/* ---------------------------------------------------------------- harmony --- */
typedef struct { int8_t off; uint8_t type; } chord_t;
/* no type holds a major triad, not even inside it (a minor 7th does: its top three notes) */
enum { MIN, MADD9, MMAJ, DIM, HDIM, FLAT2, NTYPE };
static const int8_t CH[NTYPE][4] = {{0, 3, 7, 12}, {0, 3, 7, 14}, {0, 3, 7, 11}, {0, 3, 6, 9}, {0, 3, 6, 10}, {0, 7, 12, 13}};
static const chord_t PROG[NPROG][4] = {                   /* 1 and 2 bars play the first and the last */
    {{0, MIN}, {0, MMAJ}, {0, FLAT2}, {0, DIM}},
    {{0, MIN}, {0, MADD9}, {-4, MIN}, {-4, MIN}},         /* minor chords a third apart: no key to rest in */
    {{0, MIN}, {1, MIN}, {0, MIN}, {-1, DIM}},
    {{0, MIN}, {0, MIN}, {6, MIN}, {6, DIM}},             /* the tritone */
    {{0, MMAJ}, {0, MIN}, {-1, DIM}, {-1, DIM}},
    {{0, MIN}, {-1, MIN}, {-2, MIN}, {-3, DIM}},          /* down by semitones */
    {{0, FLAT2}, {0, MIN}, {0, FLAT2}, {1, DIM}},
    {{0, MADD9}, {3, DIM}, {0, MADD9}, {-5, MIN}},
    {{0, MADD9}, {5, MIN}, {6, DIM}, {-5, HDIM}},
    {{0, MIN}, {0, MIN}, {0, MIN}, {1, MIN}}};
static const int8_t SCALE[2][7] = {{0, 2, 3, 5, 7, 8, 11}, {0, 1, 3, 5, 7, 8, 10}};   /* harmonic minor, phrygian */

/* ---------------------------------------------------------------- pattern --- */
typedef struct { uint8_t n[GR_STEPS][4], len[GR_STEPS], vel[GR_STEPS]; } trk_t;
typedef struct {
    loop_t l;
    trk_t t[NTRK];
    uint8_t cut[GR_STEPS];               /* a chop: what sounds is cut here */
    uint8_t steps;
} pat_t;
static pat_t pat[2];
static volatile uint32_t cur;            /* the one the audio plays */
static volatile uint8_t pend, pend_restart;

static const chord_t *chord_at(const loop_t *l, int step)
{
    int bar = step / 16;
    return &PROG[l->prog % NPROG][l->bars == 1 ? (step % 16) / 8 * 3 : l->bars == 2 ? bar * 3 : bar];
}

static void voicing(const loop_t *l, const chord_t *c, int inv, uint8_t out[4])
{
    int j;
    for (j = 0; j < 4; j++) {
        int n = 43 + l->root + c->off + CH[c->type][j] + (j < inv ? 12 : 0);
        while (n > 67) n -= 12;                           /* kept in the middle: a piano loop, not a pad stack */
        while (n < 43) n += 12;
        out[j] = (uint8_t)n;
    }
}

static void put(trk_t *t, int s, int n0, int n1, int n2, int n3, int len, int vel)
{
    t->n[s][0] = (uint8_t)n0; t->n[s][1] = (uint8_t)n1; t->n[s][2] = (uint8_t)n2; t->n[s][3] = (uint8_t)n3;
    t->len[s] = (uint8_t)len; t->vel[s] = (uint8_t)vel;
}
static int chord_new(const pat_t *p, int i)      /* a chord starts at step i: how long it stays, else 0 */
{
    const chord_t *c = chord_at(&p->l, i);
    int j;
    if (i % 16 && c == chord_at(&p->l, i - 1)) return 0;
    for (j = i + 1; j < p->steps && j % 16 && chord_at(&p->l, j) == c; j++)
        ;
    return j - i;
}

static void gen_keys(pat_t *p)
{
    static const uint16_t STAB[5] = {0x0001, 0x0441, 0x0409, 0x0091, 0x1041};
    static const uint8_t ARP[4][8] = {{0, 2, 3, 2, 1, 2, 3, 2}, {3, 2, 1, 0, 3, 2, 1, 2}, {0, 1, 2, 3, 2, 1, 2, 1},
                                      {3, 3, 2, 3, 1, 3, 2, 3}};
    static const uint8_t MODE[NSTYLE][4] = {{2, 2, 0, 0}, {0, 0, 1, 2}, {1, 1, 0, 0}, {1, 1, 0, 2}};
    uint32_t s = p->l.seed[L_KEYS];
    int mode = MODE[p->l.style][rn(&s, 4)], inv = (int)rn(&s, 3), i;
    uint32_t stab = STAB[rn(&s, 5)], a = rn(&s, 4), rest = rn(&s, 256);
    for (i = 0; i < p->steps; i++) {
        int b = i % 16, fresh = chord_new(p, i);
        uint8_t v[4];
        voicing(&p->l, chord_at(&p->l, i), inv, v);
        if (mode == 2) {                                  /* a broken chord in eighths, some left out; the left hand */
            if ((b & 1) || ((rest >> (b / 2) & 1u) && b && (i / 16 & 1)))
                continue;
            put(&p->t[L_KEYS], i, v[ARP[a][b / 2]], fresh && v[0] > 55 ? v[0] - 12 : 0, 0, 0, 3, (b % 4 ? 70 : 92) + (int)rn(&s, 14));
        } else if (mode == 0 ? fresh : (int)(stab >> b & 1u)) {
            put(&p->t[L_KEYS], i, v[0], v[1], v[2], v[3], mode == 0 ? fresh : 3 + (int)rn(&s, 4), 84 + (int)rn(&s, 22));
        }
    }
}

static void gen_pad(pat_t *p)            /* behind the keys: held chords, one held note, or only in the second half */
{
    uint32_t s = p->l.seed[L_PAD];
    int mode = (int)rn(&s, 4), inv = (int)rn(&s, 3), i, len;
    for (i = 0; i < p->steps; i++) {
        uint8_t v[4];
        if ((len = chord_new(p, i)) == 0 || (mode == 2 && i < p->steps / 2))
            continue;
        voicing(&p->l, chord_at(&p->l, i), inv, v);
        if (mode == 1)
            put(&p->t[L_PAD], i, v[0], v[0] + 12, 0, 0, len, 96);   /* the root, bare */
        else
            put(&p->t[L_PAD], i, v[1], v[2], v[3], 0, len, 88);
    }
}

static void gen_lead(pat_t *p)
{
    uint32_t s = p->l.seed[L_LEAD];
    uint8_t at[5], deg[5];
    int n = 2 + (int)rn(&s, 3), i, bar, d = 4 + (int)rn(&s, 3), sc = (int)rn(&s, 2);
    int every = p->l.style == ST_BUFFALO ? 2 : 1 + (int)rn(&s, 2), tail = pct(&s, 50);
    for (i = 0; i < n; i++) {                             /* the motif: few notes, mostly falling */
        at[i] = (uint8_t)(i ? at[i - 1] + 2 + (int)rn(&s, 3) : (int)rn(&s, 3) * 2);
        d += (int)rn(&s, 4) - 2;
        d = d < 0 ? 0 : d > 7 ? 7 : d;
        deg[i] = (uint8_t)d;
    }
    for (bar = 0; bar < p->l.bars; bar += every)
        for (i = 0; i < n; i++) {
            int st = bar * 16 + at[i], dg = deg[i], nt, q, off;
            const chord_t *c = chord_at(&p->l, st);
            if (st >= p->steps)
                break;
            if (tail && bar && i == n - 1)
                dg = dg > 1 ? dg - 1 : dg + 1;
            nt = SCALE[sc][dg % 7] + 12 * (dg / 7);
            off = ((nt - c->off) % 12 + 12) % 12;         /* a semitone off the chord: onto it */
            for (q = 0; q < 4; q++) {
                if (off == CH[c->type][q] % 12)
                    break;
                if ((off + 11) % 12 == CH[c->type][q] % 12) {
                    nt--;
                    break;
                }
            }
            put(&p->t[L_LEAD], st, 60 + (p->l.root + 5) % 12 - 5 + nt, 0, 0, 0, i == n - 1 ? 6 : at[i + 1] - at[i], 100);
        }
}

static void gen_hit(pat_t *p)            /* a stab or two, off the beat: the thing the ear waits for */
{
    static const uint8_t AT[6] = {3, 6, 7, 10, 11, 14};
    uint32_t s = p->l.seed[L_HIT];
    int bar, a = AT[rn(&s, 6)], b = AT[rn(&s, 6)], two = pct(&s, 35), odd = pct(&s, 55), inv = (int)rn(&s, 3);
    for (bar = 0; bar < p->l.bars; bar++) {
        int k;
        if (p->l.bars > 1 && odd && !(bar & 1))
            continue;
        for (k = 0; k < 1 + two; k++) {
            int st = bar * 16 + (k ? b : a);
            uint8_t v[4];
            voicing(&p->l, chord_at(&p->l, st), inv, v);
            put(&p->t[L_HIT], st, v[1], v[2], 0, 0, 2 + (int)rn(&s, 3), 100);
        }
    }
}

/* the chop: the loop as beats on pads, some played in place of others. Where the tape would jump, what sounds is cut
 * and what the new beat was already holding starts there */
static void chop(pat_t *p)
{
    static pat_t o;                      /* (main loop only) */
    uint32_t s = p->l.gseed ^ 0x5bd1e995u;
    int nb = p->steps / 4, i, k, t, j, prev = nb - 1;
    o = *p;
    for (i = 0; i < nb; i++) {
        int r = pct(&s, 70), alt = (int)rn(&s, (uint32_t)nb), src = i && r && pct(&s, p->l.chop) ? alt : i, jump;
        jump = src != (prev + 1) % nb;
        prev = src;
        p->cut[i * 4] = (uint8_t)jump;
        for (t = 0; t < NTRK; t++)
            for (k = 0; k < 4; k++) {
                int from = src * 4 + k, to = i * 4 + k;
                for (j = 0; j < 4; j++) p->t[t].n[to][j] = o.t[t].n[from][j];
                p->t[t].len[to] = o.t[t].len[from];
                p->t[t].vel[to] = o.t[t].vel[from];
                if (k || !jump || o.t[t].n[from][0])
                    continue;
                for (j = from - 1; j >= 0 && !o.t[t].n[j][0]; j--)
                    ;
                if (j >= 0 && j + o.t[t].len[j] > from)
                    put(&p->t[t], to, o.t[t].n[j][0], o.t[t].n[j][1], o.t[t].n[j][2], o.t[t].n[j][3],
                        j + o.t[t].len[j] - from, o.t[t].vel[j] * 3 / 4);
            }
    }
}

static void build(pat_t *p, const loop_t *l)
{
    uint32_t i;
    for (i = 0; i < sizeof *p; i++) ((uint8_t *)p)[i] = 0;
    p->l = *l;
    if (p->l.bars != 1 && p->l.bars != 2)
        p->l.bars = 4;
    p->l.style %= NSTYLE;
    p->steps = (uint8_t)(p->l.bars * 16);
    gen_keys(p);
    gen_pad(p);
    gen_lead(p);
    gen_hit(p);
    chop(p);
}

void gr_defaults(loop_t *l)
{
    uint32_t i;
    uint8_t *b = (uint8_t *)l;
    for (i = 0; i < sizeof *l; i++)
        b[i] = 0;
    l->bars = 2;
    l->bpm = 88;
    l->swing = 57;
    l->level[L_KEYS] = 80; l->level[L_PAD] = 50; l->level[L_LEAD] = 60; l->level[L_HIT] = 50; l->level[L_DUST] = 25;
    l->cut = 66; l->width = 60; l->drive = 20; l->wow = 25; l->echo = 25; l->room = 40; l->chop = 25;
}

/* timbres that suit each style (enum T_* below) */
static const uint8_t TM[NTRK][NSTYLE][3] = {
    {{1, 1, 6}, {1, 1, 6}, {0, 1, 3}, {1, 6, 7}}, {{2, 2, 3}, {2, 2, 2}, {2, 2, 3}, {2, 7, 2}},
    {{4, 2, 1}, {6, 6, 4}, {5, 6, 2}, {6, 2, 4}}, {{7, 4, 2}, {2, 4, 6}, {7, 3, 2}, {7, 7, 2}}};

void gr_new_layer(loop_t *l, int lay, uint32_t seed)
{
    uint32_t s = seed;
    gr_rand(&s);
    l->seed[lay] = gr_rand(&s);
    l->timb[lay] = lay < NTRK ? TM[lay][l->style % NSTYLE][rn(&s, 3)] : 0;
}

void gr_new(loop_t *l, uint32_t seed, int sound)
{
    static const uint8_t BPM[NSTYLE][2] = {{76, 9}, {64, 10}, {70, 11}, {74, 10}};   /* from, how many */
    static const uint8_t FXS[NSTYLE][7] = {   /* cut width drive wow echo room chop */
        {68, 50, 18, 25, 15, 45, 15}, {70, 60, 18, 35, 25, 55, 15}, {74, 65, 12, 30, 30, 35, 45}, {78, 50, 30, 18, 15, 40, 35}};
    uint32_t s = seed;
    int i, st = l->style % NSTYLE;
    int tonal = l->lock & (1u << L_KEYS | 1u << L_PAD | 1u << L_LEAD | 1u << L_HIT);
    gr_rand(&s);
    l->gseed = gr_rand(&s);
    if (!tonal) {                                         /* a locked melodic layer keeps the key and the chords */
        l->root = (uint8_t)rn(&s, 12);
        l->prog = (uint8_t)rn(&s, NPROG);
        if (st == ST_BUFFALO && pct(&s, 35)) l->prog = 7;  /* the one that sounds most like it */
    }
    if (!l->lock) {
        l->bpm = (uint8_t)(BPM[st][0] + rn(&s, BPM[st][1]));
        l->swing = (uint8_t)(54 + rn(&s, 8));
    }
    if (sound) {
        l->cut = FXS[st][0]; l->width = FXS[st][1]; l->drive = FXS[st][2];
        l->wow = FXS[st][3]; l->echo = FXS[st][4]; l->room = FXS[st][5]; l->chop = FXS[st][6];
    }
    for (i = 0; i < NLAY; i++)
        if (!(l->lock >> i & 1u))
            gr_new_layer(l, i, gr_rand(&s));
}

/* ----------------------------------------------------------------- voices --- */
enum { T_RHODES, T_PIANO, T_STRINGS, T_ORGAN, T_BELL, T_FLUTE, T_CELESTE, T_BRASS };
typedef struct { uint8_t kind; float ratio, idx, idec, att, dec, rel, cut, gain; } timb_t;
static const timb_t TB[NTIMB] = {        /* kind 0 FM, 1 saws, 2 organ, 3 flute; dec 0 = held */
    {0, 1.0f, 0.20f, 0.9f, 0.003f, 3.6f, 0.30f, 6000.0f, 0.50f},
    {0, 2.0f, 0.26f, 0.6f, 0.002f, 4.2f, 0.30f, 8500.0f, 0.55f},
    {1, 0, 0, 0.6f, 0.14f, 0, 0.45f, 3200.0f, 0.25f},
    {2, 0, 0, 0, 0.006f, 0, 0.08f, 5000.0f, 0.32f},
    {0, 3.51f, 0.30f, 1.1f, 0.002f, 3.4f, 0.9f, 9000.0f, 0.40f},
    {3, 0, 0, 0, 0.05f, 0, 0.12f, 6000.0f, 0.50f},
    {0, 4.0f, 0.20f, 0.35f, 0.001f, 2.6f, 0.9f, 12000.0f, 0.42f},   /* celeste: a struck bar, an octave up (fire) */
    {1, 0, 0, 0.35f, 0.02f, 0, 0.09f, 2800.0f, 0.27f}};
typedef struct {
    uint8_t on, lay, timb, live, rel, note;
    int32_t gate, age;                   /* samples of gate left; since the start (the oldest is stolen) */
    float p1, p2, p3, i1, i2, i3;
    float env, att, dk, rk, ienv, idk, lp, lp2, lk, vel;
} voice_t;
#define NV 14
static voice_t V[NV];

static uint32_t noise = 0x1234567u;
static inline float nz(void)
{
    noise = noise * 1664525u + 1013904223u;
    return (float)(int32_t)noise * 4.656613e-10f;
}

static void note_on(int lay, int note, float vel, int32_t gate, int live, int timb)
{
    int i, best = 0;
    int32_t old = -1;
    voice_t *v;
    const timb_t *t = &TB[timb % NTIMB];
    float f = hz((float)note);
    for (i = 0; i < NV; i++) {
        if (!V[i].on) { best = i; break; }
        if (V[i].age + (V[i].rel ? 1 << 24 : 0) > old) { old = V[i].age + (V[i].rel ? 1 << 24 : 0); best = i; }
    }
    v = &V[best];
    v->on = 1; v->rel = 0; v->lay = (uint8_t)lay; v->timb = (uint8_t)(timb % NTIMB); v->live = (uint8_t)live;
    v->note = (uint8_t)note; v->gate = gate; v->age = 0;
    v->p1 = v->p2 = 0.0f; v->p3 = 0.37f;
    v->i1 = f / GR_SR;
    v->i2 = t->kind == 0 ? f * t->ratio / GR_SR : f * 1.0065f / GR_SR;
    v->i3 = f * 1.0035f / GR_SR;
    v->env = 0.0f; v->att = 1.0f / (t->att * GR_SR);
    v->dk = t->dec > 0 ? decay(t->dec * fm_exp2f((60.0f - (float)note) / 30.0f)) : 1.0f;
    v->rk = decay(t->rel * 2.0f);
    v->ienv = 1.0f; v->idk = t->idec > 0 ? decay(t->idec) : 1.0f;
    v->lp = v->lp2 = 0.0f;
    v->lk = coef(t->cut * (0.6f + 0.5f * vel));
    v->vel = vel * t->gain;
}

static inline float saw(float p, float inc)               /* with a polyBLEP step */
{
    float y = 2.0f * p - 1.0f, x;
    if (p < inc) { x = p / inc; y -= x + x - x * x - 1.0f; }
    else if (p > 1.0f - inc) { x = (p - 1.0f) / inc; y -= x * x + x + x + 1.0f; }
    return y;
}

static float lfo_ph;                                      /* a slow one all voices share: vibrato, tremolo */
static float voice(voice_t *v, float lfo)
{
    const timb_t *t = &TB[v->timb];
    float y;
    v->age++;
    if (v->gate > 0 && --v->gate == 0)
        v->rel = 1;
    if (v->att > 0.0f) {
        v->env += v->att;
        if (v->env >= 1.0f) { v->env = 1.0f; v->att = 0.0f; }
    } else {
        v->env *= v->dk;
    }
    if (v->rel) { v->env *= v->rk; v->att = 0.0f; }
    if (v->env < 0.0004f && v->att <= 0.0f) { v->on = 0; return 0.0f; }
    v->ienv *= v->idk;
    v->p1 = wrap(v->p1 + v->i1);
    v->p3 = wrap(v->p3 + v->i3);
    v->p2 = v->p2 + v->i2;
    v->p2 -= (float)(int32_t)v->p2;
    if (t->kind == 0) {
        float m = t->idx * (0.25f + 0.75f * v->ienv) * sn(v->p2);
        y = sn(v->p1 + m + 2.0f) + 0.7f * sn(v->p3 + m + 2.0f);
        if (v->timb == T_RHODES)
            y *= 1.0f + 0.12f * lfo;
        if (v->timb == T_PIANO) {                         /* the hammer */
            float h = v->ienv * v->ienv;
            h *= h;
            y += 0.16f * h * h * h * h * nz();
        }
    } else if (t->kind == 1) {
        y = saw(v->p1, v->i1) + saw(v->p2, v->i2) + 0.7f * saw(v->p3, v->i3);
        v->lp2 += v->lk * (0.5f + 0.5f * v->ienv) * (y - v->lp2);
        y = v->lp2;
    } else if (t->kind == 2) {
        y = sn(v->p1) + 0.55f * sn(v->p1 * 2.0f) + 0.35f * sn(v->p1 * 3.0f) + 0.15f * sn(v->p3 * 8.0f);
        y *= 1.0f + 0.1f * lfo;
    } else {
        v->p1 += v->i1 * 0.006f * lfo;
        if (v->p1 < 0.0f) v->p1 += 1.0f;
        y = 1.3f * sn(v->p1 + 1.0f) + 0.2f * sn(v->p1 * 2.0f + 1.0f) + 0.1f * nz();
    }
    v->lp += v->lk * (y - v->lp);
    return v->lp * v->env * v->vel;
}

/* ------------------------------------------------------------- sequencer --- */
static volatile uint8_t want_play, want_export, want_panic;
static uint8_t playing;
static int32_t pos, len;                 /* samples into the loop */
static int32_t nstep, nat;               /* the next step and when */
static int32_t spp;                      /* samples a step */
static volatile int32_t part = -1, shown_step = -1;
static int32_t gap;                      /* samples of silence left between the parts */
static volatile uint8_t mask = 0x1F;
static float lev[NLAY];

static int32_t step_at(const pat_t *p, int32_t s)
{
    return s * spp + ((s & 1) ? (int32_t)((float)spp * ((float)p->l.swing - 50.0f) / 50.0f) : 0);
}
static void timing(const pat_t *p)
{
    int32_t old = len;
    spp = (int32_t)(GR_SR * 15.0f / (float)p->l.bpm);
    len = spp * p->steps;
    if (old && old != len)
        pos = (int32_t)((float)pos * ((float)spp * (float)p->steps) / (float)old);
    if (pos >= len) pos = 0;
    for (nstep = 0; nstep < p->steps && step_at(p, nstep) < pos; nstep++)
        ;
    nat = nstep < p->steps ? step_at(p, nstep) : len;
}
static void hush(void)                   /* the loop's notes let go; the player's stay */
{
    int i;
    for (i = 0; i < NV; i++)
        if (V[i].on && !V[i].live) V[i].rel = 1;
}
static void fire(const pat_t *p, int s)
{
    int i, j, t;
    shown_step = s;
    if (p->cut[s])                       /* a chop: the loop's notes stop at once, in 15 ms */
        for (i = 0; i < NV; i++)
            if (V[i].on && !V[i].live) { V[i].rel = 1; V[i].rk = decay(0.015f); }
    for (t = 0; t < NTRK; t++)
        if (mask >> t & 1u)
            for (j = 0; j < 4; j++)
                if (p->t[t].n[s][j])
                    note_on(t, p->t[t].n[s][j] + (p->l.timb[t] == T_CELESTE ? 12 : 0), (float)p->t[t].vel[s] / 127.0f, p->t[t].len[s] * spp - spp / 8, 0, p->l.timb[t]);
}

/* live notes: a ring from the main loop */
static volatile uint8_t lq[32][3];
static volatile uint32_t lq_w, lq_r;
void gr_live(int lay, int note, int vel)
{
    uint32_t w = lq_w;
    if (w - lq_r >= 32u)
        return;
    lq[w & 31u][0] = (uint8_t)lay; lq[w & 31u][1] = (uint8_t)note; lq[w & 31u][2] = (uint8_t)vel;
    lq_w = w + 1u;
}
void gr_live_irq(int lay, int note, int vel)
{
    const loop_t *l = &pat[cur].l;
    int i;
    if (lay >= NTRK) lay = L_KEYS;
    if (vel) {
        note_on(lay, note, (float)vel / 127.0f, 0, 1, l->timb[lay]);
    } else {
        for (i = 0; i < NV; i++)
            if (V[i].on && V[i].live && V[i].note == note && V[i].lay == lay) { V[i].rel = 1; V[i].live = 0; }
    }
}

/* ------------------------------------------------------------------- bus --- */
#define ECHO_N 32768                     /* 0.74 s */
#define WOW_N 1024
GR_BIG static int16_t echo_b[ECHO_N];
GR_BIG static float comb_b[8][1700];
GR_BIG static float ap_b[4][600];
GR_BIG static float wow_b[WOW_N][2];
static const int32_t COMB[8] = {1187, 1361, 1523, 1657, 1213, 1327, 1559, 1621}, AP[4] = {547, 211, 523, 233};
static struct {
    int32_t ew, el, ci[8], ai[4], ww;
    float elp, clp[8], m[2][2], wph, fph, hiss, crk, crk_lp, pop;
} F;
static int16_t q15(float x) { return (int16_t)(fm_clampf(x, -1.0f, 1.0f) * 32767.0f); }

static float soft(float x)               /* clean when quiet, round at the top */
{
    x = fm_clampf(x, -1.5f, 1.5f);
    return x - x * x * x * 0.148148f;
}
static float room(int side, float x)
{
    float s = 0.0f, y;
    int i;
    for (i = side * 4; i < side * 4 + 4; i++) {
        y = comb_b[i][F.ci[i]];
        F.clp[i] += 0.32f * (y - F.clp[i]);
        comb_b[i][F.ci[i]] = x * 0.5f + F.clp[i] * 0.84f + 1e-12f;
        if (++F.ci[i] >= COMB[i]) F.ci[i] = 0;
        s += y;
    }
    s *= 0.5f;
    for (i = side * 2; i < side * 2 + 2; i++) {
        float d = ap_b[i][F.ai[i]], w = s + 0.5f * d;
        ap_b[i][F.ai[i]] = w;
        if (++F.ai[i] >= AP[i]) F.ai[i] = 0;
        s = d - 0.5f * w;
    }
    return s;
}

static void take_pattern(void)
{
    if (!pend)
        return;
    cur ^= 1u;
    if (pend_restart) { hush(); pos = 0; len = 0; }
    timing(&pat[cur]);
    pend = 0;
}

void gr_render(float *out, uint32_t n)
{
    const pat_t *p;
    const loop_t *l;
    uint32_t i, k;
    float mk, drive, dg, wd, elev, rlev, dl, wi, wid;
    if (want_panic) { gr_panic(); want_panic = 0; }
    take_pattern();
    p = &pat[cur];
    l = &p->l;
    if (want_export) { want_export = 0; hush(); playing = 1; pos = 0; part = 0; gap = 0; timing(p); }
    if (want_play == 1) { hush(); playing = 1; pos = 0; part = -1; gap = 0; timing(p); }
    if (want_play == 2) { playing = 0; part = -1; hush(); shown_step = -1; }
    want_play = 0;
    while (lq_r != lq_w) {
        uint32_t r = lq_r & 31u;
        gr_live_irq(lq[r][0], lq[r][1], lq[r][2]);
        lq_r++;
    }
    mask = (uint8_t)(part > 0 ? 1u << (part - 1) : ~(uint32_t)l->mute & 0x1Fu);
    mk = coef(1100.0f * fm_exp2f((float)l->cut * 0.041f));                 /* the music's low-pass: 1 .. 19 kHz */
    drive = 0.7f + (float)l->drive * 0.025f;
    dg = 1.0f / (0.45f + 0.55f * drive);
    wid = (float)l->width * 0.0045f;                                      /* how far a voice sits from the middle */
    wd = (float)l->wow * 0.9f;
    elev = (float)l->echo / 100.0f;
    rlev = (float)l->room / 100.0f;
    F.el = spp * 3;                                                  /* a dotted eighth: three steps */
    if (F.el < 64) F.el = 64;
    if (F.el > ECHO_N - 1) F.el = ECHO_N - 1;
    wi = len ? (float)(1 + len / 70000) / (float)len : 0.6f / GR_SR;      /* whole turns in a loop: its ends meet */
    dl = (float)l->level[L_DUST] / 100.0f;
    for (i = 0; i < n; i++) {
        float in[2] = {0.0f, 0.0f}, d = 0.0f, e, mono, y, lfo, a, fr;
        int32_t ri;
        if (playing) {
            if (gap > 0) {
                if (--gap == 0) { pos = 0; nstep = 0; nat = 0; }
            } else {
                while (nstep < p->steps && pos >= nat) {
                    fire(p, nstep++);
                    nat = nstep < p->steps ? step_at(p, nstep) : len;
                }
                if (++pos >= len) {
                    pos = 0; nstep = 0; nat = 0;
                    if (part >= 0) {                      /* the export: the next part after a bar's silence */
                        if (++part > NLAY) { part = -1; playing = 0; shown_step = -1; }
                        gap = spp * 16;
                        hush();
                        mask = (uint8_t)(part > 0 ? 1u << (part - 1) : ~(uint32_t)l->mute & 0x1Fu);
                    }
                }
            }
        }
        for (k = 0; k < NLAY; k++)                        /* levels glide: a turned knob does not click */
            lev[k] += ((float)l->level[k] / 100.0f - lev[k]) * 0.002f;
        lfo_ph = wrap(lfo_ph + 4.7f / GR_SR);
        lfo = sn(lfo_ph);
        for (k = 0; k < NV; k++)
            if (V[k].on) {
                y = voice(&V[k], lfo) * lev[V[k].lay] * 0.5f;
                a = V[k].note & 1 ? wid : -wid;           /* neighbours in a chord to either side */
                in[0] += y * (1.0f - a);
                in[1] += y * (1.0f + a);
            }
        for (k = 0; k < 2; k++) {                         /* two poles of low-pass */
            F.m[k][0] += mk * (in[k] - F.m[k][0]);
            F.m[k][1] += mk * (F.m[k][0] - F.m[k][1]);
            in[k] = F.m[k][1];
        }
        mono = 0.5f * (in[0] + in[1]);
        e = (float)echo_b[(F.ew - F.el) & (ECHO_N - 1)] / 32768.0f;
        F.elp += 0.3f * (e - F.elp);                      /* each repeat darker */
        echo_b[F.ew] = q15(mono + F.elp * 0.45f);
        F.ew = (F.ew + 1) & (ECHO_N - 1);
        for (k = 0; k < 2; k++) {
            y = in[k] + F.elp * elev;
            y += room((int)k, (y * 0.5f + mono * 0.5f) * rlev) * 0.8f;
            in[k] = soft(y * drive * 1.5f) * dg * 0.95f;
        }
        /* dust: hiss, crackle and a pop now and then */
        if ((playing || F.hiss != 0.0f) && dl > 0.0f) {
            float w = nz();
            F.hiss += 0.25f * (w - F.hiss);
            if ((noise >> 12 & 0x3FFFu) == 0u) F.crk = 0.25f + 0.5f * fm_fabsf(w);
            if ((noise >> 10 & 0x3FFFFu) == 7u) F.pop = 0.8f;
            F.crk *= 0.90f; F.pop *= 0.975f;
            F.crk_lp += 0.4f * (F.crk * w + F.pop * 0.5f * w - F.crk_lp);
            if (mask >> L_DUST & 1u && playing && gap <= 0)
                d = (F.hiss * 0.045f + F.crk_lp * 1.1f) * dl;
        }
        /* tape: wow and a little flutter */
        wow_b[F.ww][0] = in[0] + d;
        wow_b[F.ww][1] = in[1] + d;
        F.wph = wrap(F.wph + wi);
        F.fph = wrap(F.fph + wi * 11.0f);
        a = 4.0f + wd * (1.0f + sn(F.wph)) * 1.6f + wd * 0.035f * (1.0f + sn(F.fph));
        ri = (int32_t)a;
        fr = a - (float)ri;
        for (k = 0; k < 2; k++)
            out[2 * i + k] = fm_clampf(wow_b[(F.ww - ri) & (WOW_N - 1)][k] * (1.0f - fr)
                                       + wow_b[(F.ww - ri - 1) & (WOW_N - 1)][k] * fr, -0.98f, 0.98f);
        F.ww = (F.ww + 1) & (WOW_N - 1);
    }
}

/* --------------------------------------------------------------- control --- */
void gr_panic(void)
{
    int i;
    for (i = 0; i < NV; i++) V[i].on = 0;
    playing = 0; part = -1; shown_step = -1;
}
void gr_init(void)
{
    int i;
    loop_t l;
    for (i = 0; i <= 1024; i++) g_sin[i] = fm_sinf((float)i * FM_TWO_PI / 1024.0f);
    gr_defaults(&l);
    gr_new(&l, 90210u, 1);
    build(&pat[0], &l);
    cur = 0;
    timing(&pat[0]);
}
int gr_set(const loop_t *l, int restart)
{
    if (pend)
        return 0;
    build(&pat[cur ^ 1u], l);
    pend_restart = (uint8_t)restart;
    pend = 1;
    return 1;
}
void gr_play(int on) { want_play = on ? 1 : 2; }
void gr_export(void) { want_export = 1; }
int gr_playing(void) { return playing; }
int gr_export_part(void) { return part; }
int gr_step(void) { return shown_step; }
int gr_note_at(int lay, int s) { return lay < NTRK ? pat[cur].t[lay].n[s][0] : 0; }
int gr_cut_at(int s) { return pat[cur].cut[s]; }
