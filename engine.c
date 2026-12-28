/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1's engine: a sampler. A loop is a record from the crate (crate.h), slowed, cut in slices and put together
 * again from seeds, with a ghost of itself, a soloist and stabs over it; then a bus in stereo: filters, echo, room,
 * gentle drive, tape wow, dust. No oscillators: every note is a recording. Float only, no libm. */
#include "engine.h"
#include "fastmath.h"
#include "crate.h"

static float g_sin[1025];
static inline float sn(float p)          /* sine, p in turns, any p >= 0 */
{
    float x = (p - (float)(int32_t)p) * 1024.0f, f;
    int32_t i = (int32_t)x;
    f = x - (float)i;
    return g_sin[i] + (g_sin[i + 1] - g_sin[i]) * f;
}
static inline float wrap(float p) { return p >= 1.0f ? p - 1.0f : p; }
static float coef(float f) { return 1.0f - fm_expf(-FM_TWO_PI * f / GR_SR); }   /* one-pole low-pass */
static float decay(float s) { return fm_expf(-6.9f / (s * GR_SR)); }            /* -60 dB in s seconds */
static int32_t lim(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

uint32_t gr_rand(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}
static uint32_t rn(uint32_t *s, uint32_t n) { return (gr_rand(s) >> 8) % n; }
static int pct(uint32_t *s, uint32_t p) { return rn(s, 100) < p; }

/* ------------------------------------------------------------ the loops --- */
enum { R_CELESTE, R_GIALLO, R_GALLOWS, R_WIDOW, R_FOG, R_CHAPEL, R_NOIR, R_HARP, R_GLASS, R_REEDS, R_SAX, R_TREMOR };
typedef struct { uint8_t rec[6], plo, phi, cut, drive, echo, room, width, wow, chop, repeat, reverse, holes, swing, ghost, lead, stab; } style_t;
static const style_t STY[NSTYLE] = {                      /* the records it digs for, how far it slows them, its sound */
    {{R_GALLOWS, R_NOIR, R_CELESTE, R_WIDOW, R_TREMOR, R_CHAPEL}, 7, 10, 66, 28, 10, 28, 35, 26, 45, 15, 10, 10, 57, 45, 35, 40},
    {{R_CELESTE, R_CELESTE, R_GLASS, R_FOG, R_GIALLO, R_TREMOR}, 7, 10, 74, 20, 14, 34, 45, 36, 22, 8, 10, 6, 58, 50, 25, 25},
    {{R_FOG, R_SAX, R_HARP, R_REEDS, R_WIDOW, R_GLASS}, 8, 12, 78, 16, 18, 30, 50, 34, 10, 5, 8, 0, 55, 50, 30, 15},
    {{R_TREMOR, R_GALLOWS, R_GIALLO, R_CHAPEL, R_HARP, R_REEDS}, 6, 11, 76, 40, 12, 24, 40, 18, 70, 35, 25, 18, 56, 50, 25, 60}};

int gr_ntimb(int lay) { return lay == L_LOOP ? NREC : lay == L_GHOST ? NGHOST : lay == L_LEAD ? NINST : lay == L_STAB ? 4 : NDUST; }
static float ratio(const loop_t *l) { return fm_exp2f(((float)l->pitch - 12.0f + ((float)l->tune - 50.0f) / 100.0f) / 12.0f); }
int gr_natural_bpm(const loop_t *l) { return lim((int32_t)((float)REC[l->rec].bpm * ratio(l) + 0.5f), 50, 120); }

void gr_defaults(loop_t *l)
{
    static const uint8_t LV[NLAY] = {85, 45, 42, 50, 25};
    uint8_t *b = (uint8_t *)l;
    uint32_t i;
    for (i = 0; i < sizeof *l; i++) b[i] = 0;
    for (i = 0; i < NLAY; i++) l->level[i] = LV[i];
    for (i = 0; i < NSLOTS; i++) l->ed[i] = 0xFF;
    l->style = ST_BUFFALO; l->bars = 4; l->bpm = 70; l->swing = 56; l->pitch = 9; l->length = 100; l->tune = 50; l->locut = 20; l->flutter = 15;
}
void gr_new_layer(loop_t *l, int lay, uint32_t seed)
{
    int i;
    l->seed[lay] = gr_rand(&seed);
    if (lay == L_LOOP) for (i = 0; i < NSLOTS; i++) l->ed[i] = 0xFF;      /* other cuts of the same record */
    if (lay != L_LOOP) l->timb[lay] = (uint8_t)rn(&seed, (uint32_t)gr_ntimb(lay));
}
void gr_new(loop_t *l, uint32_t seed, int sound)
{
    const style_t *t = &STY[l->style];
    uint32_t s = seed;
    int i, old = l->rec;
    if (!(l->lock >> L_LOOP & 1u)) {
        l->gseed = gr_rand(&s);
        for (i = 0; i < 8 && l->rec == old; i++) l->rec = t->rec[rn(&s, 6)];     /* always another record */
        l->timb[L_LOOP] = l->rec;
        l->pitch = (uint8_t)(t->plo + rn(&s, (uint32_t)(t->phi - t->plo + 1)));
        l->start = pct(&s, 70) ? 0 : (uint8_t)(4 * rn(&s, 4));
        l->bpm = (uint8_t)gr_natural_bpm(l);
    }
    for (i = 0; i < NLAY; i++)
        if (!(l->lock >> i & 1u)) gr_new_layer(l, i, gr_rand(&s));
    if (sound) {
        l->cut = t->cut; l->drive = t->drive; l->echo = t->echo; l->room = t->room; l->width = t->width; l->wow = t->wow;
        l->chop = t->chop; l->repeat = t->repeat; l->reverse = t->reverse; l->holes = t->holes; l->swing = t->swing;
    }
    l->timb[L_DUST] = DU_VINYL;
}

typedef struct { uint8_t on, src, pl; int8_t semi; uint8_t vel, len; } ev_t;     /* len in steps */
typedef struct {
    loop_t l;
    uint8_t slot[NSLOTS], at[NSLOTS];    /* as gr_slot; the slice under each slot, for the harmony */
    ev_t e[NTRK][NSLOTS * 2];            /* what starts at each step */
    int steps;
} pat_t;

static void gen_slots(const loop_t *l, uint8_t *o)
{
    uint32_t s = l->seed[L_LOOP] ^ 0x51CEu, k;
    int i, j, cur = l->start;
    for (i = 0; i < NSLOTS; i++) {                        /* two bars, then the same again with another end */
        int in = i & 15;
        if (i >= 16 && i < 28) { o[i] = o[i - 16]; cur = (o[i] & 15) + 1; continue; }
        if (in == 0) cur = l->start;
        else if (!(in & 1) && pct(&s, l->chop)) {         /* a jump: back to the top, to a strong slice, or anywhere */
            k = rn(&s, 10);
            cur = k < 4 ? l->start : k < 8 ? REC[l->rec].stab[k - 4] : (int)rn(&s, 8) * 2;
        }
        k = rn(&s, 100);
        j = in == 0 ? PL_FWD : pct(&s, l->holes) && (in & 1) ? PL_OFF : k < (uint32_t)l->reverse / 2u ? PL_REV : PL_FWD;
        k = j == PL_FWD && in > 1 && pct(&s, l->repeat / 2u) ? 1u + rn(&s, 2) : 0u;
        o[i] = (uint8_t)((cur & 15) | j << 4 | (int)k << 6);
        cur++;
    }
    for (i = 0; i < NSLOTS; i++)
        if (l->ed[i] != 0xFF) o[i] = l->ed[i];
    for (i = 1; i < NSLOTS; i++) {                        /* slices that simply go on are not cut */
        int p = o[i - 1];
        if (l->ed[i] == 0xFF && (o[i] >> 4) == PL_FWD && (i & 3) && (p >> 6) == 0 && ((p >> 4 & 3) == PL_FWD || (p >> 4 & 3) == PL_ON) && (((p & 15) + 1) & 15) == (o[i] & 15))
            o[i] |= PL_ON << 4;
    }
}
uint8_t gr_slot(const loop_t *l, int slot)
{
    uint8_t o[NSLOTS];
    gen_slots(l, o);
    return o[slot & (NSLOTS - 1)];
}

static void build(pat_t *p, const loop_t *l)
{
    static const uint8_t PLACE[4][3] = {{6, 14, 22}, {10, 26, 30}, {0, 11, 27}, {4, 13, 20}};
    const rec_t *r = &REC[l->rec];
    const style_t *t = &STY[l->style];
    uint32_t s, i, k, j;
    int last;
    p->l = *l;
    p->steps = l->bars * 16;
    for (i = 0; i < NTRK; i++)
        for (k = 0; k < NSLOTS * 2; k++) p->e[i][k] = (ev_t){0, 0, 0, 0, 0, 0};
    gen_slots(l, p->slot);
    for (i = 0; i < NSLOTS; i++) {
        int c = p->slot[i] >> 4 & 3;
        p->at[i] = p->slot[i] & 15;
        if (c != PL_ON) p->e[L_LOOP][i * 2] = (ev_t){c != PL_OFF, p->slot[i] & 15, (uint8_t)c, 0, 118, 0};
    }
    s = l->seed[L_GHOST] ^ 0x6057u;                       /* the ghost: the same record behind itself */
    for (i = 0; i < NSLOTS; i += 4) {
        int g = l->timb[L_GHOST];
        if (g == GH_REVERSE && (i & 4 || pct(&s, 30))) p->e[L_GHOST][i * 2] = (ev_t){1, p->at[(i + 4) % (l->bars * 8u)], PL_REV, 0, 100, 8};
        if (g == GH_FREEZE && !(i & 4)) p->e[L_GHOST][i * 2] = (ev_t){1, p->at[i], PL_FWD, 0, 90, 16};
        if (g == GH_OCTAVE && pct(&s, 65)) { k = i + rn(&s, 4); p->e[L_GHOST][k * 2] = (ev_t){1, p->at[k], PL_FWD, 12, 90, (uint8_t)(2 + 2 * rn(&s, 2))}; }
        if (g == GH_ECHO && pct(&s, 80)) for (j = 0; j < 3; j++) p->e[L_GHOST][(i * 2 + 3 + j * 3) % 64] = (ev_t){1, p->at[i], PL_FWD, 0, (uint8_t)(100 - 30 * j), 2};
    }
    s = l->seed[L_LEAD] ^ 0x1EADu;                        /* the soloist: a short answer, in the record's own harmony */
    last = 66 + (int)rn(&s, 10);
    for (i = 0; i < 32; i++) {
        uint32_t half = i / 16u, st = i % 16u * 2u, x;
        if (!(st >= 14 || (st >= 6 && st < 12)) || (!pct(&s, t->lead) && st != 14 && st != 22)) continue;   /* two notes at least */
        x = s;
        {
            uint32_t at = half * 32u + st, m = r->pcs[p->at[at / 2] / 2];
            int d, best = 0, bs = 99;
            for (d = -7; d <= 7; d++) {                   /* the nearest note that sounds there, seldom the same */
                int q = last + d, c = d < 0 ? -d : d;
                if (q < 62 || q > 81 || !(m >> (q % 12) & 1u)) continue;
                c = c == 0 ? 6 : c + (int)rn(&x, 5);
                if (c < bs) { bs = c; best = q; }
            }
            if (best) { p->e[L_LEAD][at] = (ev_t){1, (uint8_t)best, PL_FWD, 0, (uint8_t)(76 + rn(&x, 36)), (uint8_t)(2 + rn(&x, 5))}; last = best; }
        }
    }
    s = l->seed[L_STAB] ^ 0x57ABu;                        /* stabs: a strong slice, short */
    j = rn(&s, 4);
    for (i = 0; i < 3; i++)
        if (pct(&s, t->stab) || i == 0) { k = (PLACE[j][i] * 2u + rn(&s, 2)) & 63u; p->e[L_STAB][k] = (ev_t){1, r->stab[l->timb[L_STAB] & 3], PL_FWD, 0, 112, 3}; }
}

static pat_t pat[2];                     /* one plays, the other is being built */
static volatile uint32_t cur;
static volatile uint8_t pend, pend_restart;
static uint32_t noise = 0x1234567u;
static inline float nz(void) { noise = noise * 1664525u + 1013904223u; return (float)(int32_t)noise * 4.6566e-10f; }

/* ------------------------------------------------------------- playback --- */
#define NV 12
#define BLK 512u
#define ORD 10
typedef struct {
    uint8_t on, lay, live, rel, src, pp;   /* src: a record, or NREC + an instrument; pp: to and fro in [lo, hi) */
    int16_t note, rev;
    int32_t ip, lo, hi, gate;
    uint32_t left, age;                    /* samples still to play of a sound that ends */
    float fr, inc, env, att, rk, vel, y;
    uint32_t tag[2];
} voice_t;
static voice_t V[NV];
GR_BIG static int16_t vc[NV][2][BLK];    /* two decoded blocks a voice */
static uint32_t v_clock;

static void unpack(int16_t *o, uint32_t off, int bits, uint32_t b)
{
    uint32_t sz = (2u + 4u * ORD + ((BLK - ORD) * (uint32_t)bits + 7u) / 8u + 3u) & ~3u, i, w, m = (1u << bits) - 1u, acc = 0, nb = 0;
    const uint8_t *d = (const uint8_t *)CRATE + off + b * sz;
    int32_t sh = d[0] | d[1] << 8, c[ORD], k, x;
    for (i = 0; i < ORD; i++) {
        c[i] = (int16_t)(d[2 + 2 * i] | d[3 + 2 * i] << 8);
        o[i] = (int16_t)(d[2 + 2 * ORD + 2 * i] | d[3 + 2 * ORD + 2 * i] << 8);
    }
    d += 2 + 4 * ORD;
    for (i = ORD; i < BLK; i++) {
        int64_t p = 2048;
        for (k = 0; k < ORD; k++) p += (int64_t)c[k] * o[(int32_t)i - 1 - k];
        if (nb < (uint32_t)bits) { acc |= (uint32_t)*d++ << nb; nb += 8; }
        w = acc & m; acc >>= bits; nb -= (uint32_t)bits;
        k = w > m >> 1 ? (int32_t)w - (int32_t)m - 1 : (int32_t)w;
        x = (int32_t)(p >> 12) + ((2 * k + 1) * sh >> 1);
        o[i] = (int16_t)lim(x, -32768, 32767);
    }
}
static inline float smp(voice_t *v, int32_t i)
{
    int inst = v->src >= NREC;
    int32_t n = (int32_t)(inst ? INST[v->src - NREC].len : REC[v->src].len);
    uint32_t b, h;
    int vi = (int)(v - V);
    if (inst) { if (i < 0 || i >= n) return 0.0f; }
    else { while (i < 0) i += n; while (i >= n) i -= n; } /* a record goes round */
    b = (uint32_t)i / BLK; h = b & 1u;
    if (v->tag[h] != b) {
        v->tag[h] = b;
        unpack(vc[vi][h], inst ? INST[v->src - NREC].off : REC[v->src].off, inst ? INST[v->src - NREC].bits : REC[v->src].bits, b);
    }
    return (float)vc[vi][h][(uint32_t)i & (BLK - 1u)];
}
static voice_t *start(int lay, int src, int32_t at, int rev, float inc, int32_t gate, float vel, int live, int note, float att)
{
    voice_t *v = 0;
    float worst = 1e9f;
    int i;
    for (i = 0; i < NV; i++) {
        float q = !V[i].on ? -1.0f : V[i].env * (V[i].rel ? 0.2f : 1.0f) + (V[i].live ? 1.0f : 0.0f);
        if (q < worst) { worst = q; v = &V[i]; }
    }
    v->on = 1; v->lay = (uint8_t)lay; v->src = (uint8_t)src; v->live = (uint8_t)live; v->rel = 0; v->pp = 0; v->note = (int16_t)note;
    v->ip = at; v->rev = (int16_t)rev; v->fr = 0.0f; v->inc = inc; v->gate = gate; v->vel = vel; v->env = 0.0f; v->age = v_clock++;
    v->att = 1.0f / (att * GR_SR); v->rk = decay(0.05f); v->left = 0xFFFFFFFFu; v->tag[0] = v->tag[1] = 0xFFFFFFFFu;
    if (src >= NREC) v->left = INST[src - NREC].len;
    return v;
}
static float voice(voice_t *v, float speed)
{
    float a, b, c, d, f = v->fr, y;
    int32_t i = v->ip, s = v->rev ? -1 : 1, n;
    if (v->gate > 0 && --v->gate == 0) v->rel = 1;
    if (v->rel) { v->env *= v->rk; if (v->env < 0.0005f) { v->on = 0; return 0.0f; } }
    else if (v->env < 1.0f) { v->env += v->att; if (v->env > 1.0f) v->env = 1.0f; }
    a = smp(v, i - s); b = smp(v, i); c = smp(v, i + s); d = smp(v, i + 2 * s);
    y = b + 0.5f * f * (c - a + f * (2.0f * a - 5.0f * b + 4.0f * c - d + f * (3.0f * (b - c) + d - a)));   /* Hermite */
    f += v->inc * speed;
    n = (int32_t)f;
    v->fr = f - (float)n;
    v->ip = i + s * n;
    if (v->src < NREC) {
        int32_t len = (int32_t)REC[v->src].len;
        if (v->pp) { if (v->ip >= v->hi) { v->ip = v->hi - 1; v->rev = 1; } else if (v->ip < v->lo) { v->ip = v->lo; v->rev = 0; } }
        else if (v->ip >= len) v->ip -= len;
        else if (v->ip < 0) v->ip += len;
    } else if (v->ip >= (int32_t)INST[v->src - NREC].len) { v->on = 0; }
    return y * (1.0f / 32768.0f) * v->env * v->vel;
}

/* ------------------------------------------------------------- sequencer --- */
static volatile uint8_t want_play, want_export, want_panic, tape_stop;
static uint8_t playing;
static int32_t pos, len, nstep, nat, spp;                 /* samples into the loop; the next step and when; samples a step */
static volatile int32_t part = -1, shown_step = -1;
static int32_t gap;                      /* samples of silence left between the parts */
static volatile uint8_t mask = 0x1F;
static float lev[NLAY], speed = 1.0f;
static struct { int32_t n, per, in, sl; } rq;             /* a slot's repeats still to come */

static int32_t step_at(const pat_t *p, int32_t s)         /* sixteenths swing, off-beat eighths half as much */
{
    float w = (float)spp * ((float)p->l.swing - 50.0f) / 50.0f;
    return s * spp + ((s & 1) ? (int32_t)w : (s & 2) ? (int32_t)(w * 0.5f) : 0);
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
static void hush(int lay, float t)       /* the loop's sounds let go (lay -1: all); the player's stay */
{
    int i;
    for (i = 0; i < NV; i++)
        if (V[i].on && !V[i].live && (lay < 0 || V[i].lay == lay)) { V[i].rel = 1; V[i].rk = decay(t); }
}
static float g_inc(const loop_t *l) { return 0.5f * ratio(l); }                 /* the crate is at 22050 Hz */
static int32_t slice_at(const loop_t *l, int s) { return (int32_t)(REC[l->rec].len / NSLICE) * (s & 15); }
static float g_att(const loop_t *l) { return 0.003f + (float)(l->attack * l->attack) * 0.000025f; }
static void cut_in(const loop_t *l, int sl, int rev, int32_t dur)               /* the main loop: one slice at a time */
{
    int32_t a = slice_at(l, sl), g = l->length >= 100 ? 0 : (int32_t)((float)dur * (0.08f + 0.0092f * (float)l->length));
    hush(L_LOOP, 0.012f);
    start(L_LOOP, l->rec, rev ? a + (int32_t)(REC[l->rec].len / NSLICE) - 1 : a, rev, g_inc(l), g, 0.92f, 0, 0, g_att(l));
}
static int32_t until_next(const pat_t *p, int s)          /* samples to the loop's next cut */
{
    int k;
    for (k = s + 1; k < p->steps; k++)
        if (!(k & 1) && (p->slot[k / 2] >> 4 & 3) != PL_ON) break;
    return (k - s) * spp;
}
static void ghost(const loop_t *l, const ev_t *e, float semi, int32_t gate, int live, int note, float vel)
{
    voice_t *v;
    float inc = g_inc(l) * fm_exp2f((semi + (float)e->semi) / 12.0f);
    int32_t a = slice_at(l, e->src), q = (int32_t)(REC[l->rec].len / NSLICE);
    if (e->pl == PL_REV) {                                /* backwards, so that it ends where the slice starts */
        int32_t w = gate ? (int32_t)((float)gate * inc) : q * 4;
        v = start(L_GHOST, l->rec, (a + w) % (int32_t)REC[l->rec].len, 1, inc, gate, vel * 0.8f, live, note, 0.25f);
    } else {
        v = start(L_GHOST, l->rec, a, 0, inc, gate, vel * 0.8f, live, note, l->timb[L_GHOST] == GH_FREEZE ? 0.35f : 0.004f);
    }
    if (l->timb[L_GHOST] == GH_FREEZE) { v->pp = 1; v->lo = a + q / 3; v->hi = a + q; v->ip = v->lo; v->rk = decay(0.7f); v->rev = 0; }
}
static void lead(const loop_t *l, int note, float semi, int32_t gate, int live, float vel)
{
    int i = l->timb[L_LEAD] % NINST;
    voice_t *v = start(L_LEAD, NREC + i, 0, 0, 0.5f * fm_exp2f(((float)note + semi - (float)INST[i].note) / 12.0f), gate, vel, live, note, 0.003f);
    v->rk = decay(0.35f);
}
static void fire(const pat_t *p, int s)
{
    const loop_t *l = &p->l;
    const ev_t *e = &p->e[L_LOOP][s];
    float tr = (float)l->pitch - 12.0f + ((float)l->tune - 50.0f) / 100.0f;
    shown_step = s;
    if (!(s & 1) && (p->slot[s / 2] >> 4 & 3) != PL_ON) {
        rq.n = 0;
        if (!e->on || !(mask & 1u << L_LOOP)) {
            hush(L_LOOP, 0.02f);
        } else {
            int r = p->slot[s / 2] >> 6;
            int32_t d = until_next(p, s);
            if (r) { rq.per = spp * 2 >> r; rq.n = (1 << r) - 1; rq.in = rq.per; rq.sl = e->src; d = rq.per; }
            cut_in(l, e->src, e->pl == PL_REV, d);
        }
    }
    e = &p->e[L_GHOST][s];
    if (e->on && mask >> L_GHOST & 1u) { hush(L_GHOST, l->timb[L_GHOST] == GH_FREEZE ? 0.7f : 0.03f); ghost(l, e, 0.0f, e->len * spp, 0, 0, (float)e->vel / 127.0f); }
    e = &p->e[L_LEAD][s];
    if (e->on && mask >> L_LEAD & 1u) { hush(L_LEAD, 0.12f); lead(l, e->src, tr, e->len * spp, 0, (float)e->vel / 127.0f); }
    e = &p->e[L_STAB][s];
    if (e->on && mask >> L_STAB & 1u) { hush(L_STAB, 0.02f); start(L_STAB, l->rec, slice_at(l, e->src), 0, g_inc(l), e->len * spp, 0.9f, 0, 0, 0.002f); }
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
    const pat_t *p = &pat[cur];
    const loop_t *l = &p->l;
    float g = 0.35f + (float)vel / 195.0f;
    int i;
    if (lay == L_DUST) { tape_stop = vel != 0; return; }
    if (!vel) {
        for (i = 0; i < NV; i++)
            if (V[i].on && V[i].live && V[i].note == note && V[i].lay == lay) { V[i].rel = 1; V[i].live = 0; }
        return;
    }
    if (lay == L_LOOP) {                                  /* a pad: its slice, over the loop */
        int32_t a = slice_at(l, note & 15), q = (int32_t)(REC[l->rec].len / NSLICE);
        for (i = 0; i < NV; i++) if (V[i].on && V[i].lay == L_LOOP && V[i].live) { V[i].rel = 1; V[i].rk = decay(0.015f); }
        start(L_LOOP, l->rec, note >> 4 & 1 ? a + 2 * q - 1 : a, note >> 4 & 1, g_inc(l) * fm_exp2f((float)((note >> 5) - 2)), 0, g, 1, note, g_att(l));
    } else if (lay == L_GHOST) {
        int st = shown_step < 0 ? 0 : shown_step / 2, m = l->timb[L_GHOST];
        ev_t e = {1, p->at[st], m == GH_REVERSE ? PL_REV : PL_FWD, m == GH_OCTAVE ? 12 : 0, 0, 0};
        ghost(l, &e, (float)(note - 60), 0, 1, note, g);
    } else if (lay == L_LEAD) {
        lead(l, note, 0.0f, 0, 1, g);
    } else {
        start(L_STAB, l->rec, slice_at(l, REC[l->rec].stab[l->timb[L_STAB] & 3]), 0, g_inc(l) * fm_exp2f((float)(note - 60) / 12.0f), spp * 6, g, 1, note, 0.002f);
    }
}

/* ------------------------------------------------------------------- bus --- */
#define ECHO_N 32768                     /* 0.74 s */
#define WOW_N 1024
GR_BIG static int16_t echo_b[ECHO_N];
GR_BIG static float comb_b[8][1700];
GR_BIG static float ap_b[4][600];
GR_BIG static float wow_b[WOW_N][2];
GR_BIG static float wid_b[1024];
static const int32_t COMB[8] = {1187, 1361, 1523, 1657, 1213, 1327, 1559, 1621}, AP[4] = {547, 211, 523, 233};
static struct {
    int32_t ew, el, ci[8], ai[4], ww;
    float elp, clp[8], m[2][2], hp[2], wph, fph, tph, hiss, crk, crk_lp, pop, drop, dph;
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
    if (pend_restart) { hush(-1, 0.03f); rq.n = 0; pos = 0; len = 0; }
    timing(&pat[cur]);
    pend = 0;
}
static void set_mask(const loop_t *l) { mask = (uint8_t)(part > 0 ? 1u << (part - 1) : ~(uint32_t)l->mute & 0x1Fu); }
static void go(const pat_t *p, int pt) { hush(-1, 0.03f); rq.n = 0; playing = 1; pos = 0; part = pt; gap = 0; timing(p); }

void gr_render(float *out, uint32_t n)
{
    const pat_t *p;
    const loop_t *l;
    uint32_t i, k;
    float mk, hk, drive, dg, wd, fd, td, elev, rlev, dl, wi, wid;
    if (want_panic) { gr_panic(); want_panic = 0; }
    take_pattern();
    p = &pat[cur];
    l = &p->l;
    if (want_export) { want_export = 0; go(p, 0); }
    if (want_play == 1) go(p, -1);
    if (want_play == 2) { playing = 0; part = -1; rq.n = 0; hush(-1, 0.08f); shown_step = -1; }
    want_play = 0;
    while (lq_r != lq_w) {
        uint32_t r = lq_r & 31u;
        gr_live_irq(lq[r][0], lq[r][1], lq[r][2]);
        lq_r++;
    }
    set_mask(l);
    if (!(mask & 1u << L_LOOP)) { hush(L_LOOP, 0.05f); rq.n = 0; }
    if (!(mask & 1u << L_GHOST)) hush(L_GHOST, 0.05f);
    mk = coef(500.0f * fm_exp2f((float)l->cut * 0.053f));                  /* 500 Hz .. 19 kHz */
    hk = coef(20.0f * fm_exp2f((float)l->locut * 0.052f));                 /* 20 .. 730 Hz */
    drive = 0.8f + (float)l->drive * 0.04f;
    dg = 1.0f / (0.45f + 0.55f * drive);
    wid = (float)l->width * 0.0045f;
    wd = (float)l->wow * 0.9f;
    fd = (float)l->flutter * 0.05f;
    td = (float)l->trem * 0.0045f;
    elev = (float)l->echo / 100.0f;
    rlev = (float)l->room / 100.0f;
    F.el = spp * 3;                                                       /* a dotted eighth */
    if (F.el < 64) F.el = 64;
    if (F.el > ECHO_N - 1) F.el = ECHO_N - 1;
    wi = len ? (float)(1 + len / 70000) / (float)len : 0.6f / GR_SR;      /* whole turns in a loop: its ends meet */
    dl = (float)l->level[L_DUST] / 100.0f;
    for (i = 0; i < n; i++) {
        float in[2], d = 0.0f, e, mono = 0.0f, y, a, fr;
        int32_t ri;
        if (playing) {
            if (gap > 0) {
                if (--gap == 0) { pos = 0; nstep = 0; nat = 0; }
            } else {
                while (nstep < p->steps && pos >= nat) {
                    fire(p, nstep++);
                    nat = nstep < p->steps ? step_at(p, nstep) : len;
                }
                if (rq.n && --rq.in <= 0) { rq.n--; rq.in = rq.per; cut_in(l, rq.sl, 0, rq.per); }
                if (++pos >= len) {
                    pos = 0; nstep = 0; nat = 0;
                    if (part >= 0) {                      /* the export: the next part after a bar's silence */
                        if (++part > NLAY) { part = -1; playing = 0; shown_step = -1; }
                        gap = spp * 16;
                        hush(-1, 0.3f);
                        set_mask(l);
                    }
                }
            }
        }
        for (k = 0; k < NLAY; k++)                        /* levels glide: a turned knob does not click */
            lev[k] += ((float)l->level[k] / 100.0f - lev[k]) * 0.002f;
        if (tape_stop) { speed -= 1.0f / (0.7f * GR_SR); if (speed < 0.0f) speed = 0.0f; }
        else if (speed < 1.0f) { speed += 1.0f / (0.12f * GR_SR); if (speed > 1.0f) speed = 1.0f; }
        for (k = 0; k < NV; k++)
            if (V[k].on) mono += voice(&V[k], speed) * lev[V[k].lay];
        if (tape_stop || speed < 1.0f) mono *= speed < 0.2f ? speed * 5.0f : 1.0f;
        F.tph = wrap(F.tph + 1.0f / (float)(spp * 4));    /* tremolo: four to a bar */
        mono *= 1.0f - td * (1.0f + sn(F.tph));
        wid_b[F.ww] = mono;                               /* the sides: the same a little later, with opposite signs */
        a = wid_b[(F.ww - 487) & (WOW_N - 1)] - 0.6f * wid_b[(F.ww - 911) & (WOW_N - 1)];
        in[0] = mono + wid * a;
        in[1] = mono - wid * a;
        for (k = 0; k < 2; k++) {
            F.hp[k] += hk * (in[k] - F.hp[k]);
            in[k] -= F.hp[k];
            F.m[k][0] += mk * (in[k] - F.m[k][0]);
            F.m[k][1] += mk * (F.m[k][0] - F.m[k][1]);
            in[k] = F.m[k][1];
        }
        mono = 0.5f * (in[0] + in[1]);
        e = (float)echo_b[(F.ew - F.el) & (ECHO_N - 1)] / 32768.0f;
        F.elp += 0.3f * (e - F.elp);                      /* each repeat darker */
        echo_b[F.ew] = q15((mono + F.elp * 0.5f) * 0.7f);
        F.ew = (F.ew + 1) & (ECHO_N - 1);
        for (k = 0; k < 2; k++) {
            y = in[k] + F.elp * elev * 1.3f;
            y += room((int)k, (y * 0.5f + mono * 0.5f) * rlev) * 0.7f;
            in[k] = soft(y * drive * 0.9f) * dg * 1.0f;
        }
        /* dust: vinyl (hiss, crackle, a pop now and then), tape (hiss that breathes) or rain */
        if (playing && gap <= 0 && dl > 0.0f && mask >> L_DUST & 1u) {
            float w = nz();
            int du = l->timb[L_DUST];
            F.hiss += (du == DU_TAPE ? 0.5f : 0.25f) * (w - F.hiss);
            if (du == DU_RAIN) {
                if ((noise >> 11 & 0x1FFu) == 0u) { F.drop = 0.12f + 0.3f * fm_fabsf(w) * fm_fabsf(w); F.dph = 0.02f + 0.05f * fm_fabsf(nz()); }
                F.drop *= 0.988f; F.pop = wrap(F.pop + F.dph);
                d = (F.hiss * 0.05f + F.drop * sn(F.pop) * 0.35f) * dl;
            } else if (du == DU_TAPE) {
                d = F.hiss * 0.06f * (1.0f + 0.5f * sn(F.wph)) * dl;
            } else {
                if ((noise >> 12 & 0x3FFFu) == 0u) F.crk = 0.25f + 0.5f * fm_fabsf(w);
                if ((noise >> 10 & 0x3FFFFu) == 7u) F.pop = 0.8f;
                F.crk *= 0.90f; F.pop *= 0.975f;
                F.crk_lp += 0.4f * (F.crk * w + F.pop * 0.5f * w - F.crk_lp);
                d = (F.hiss * 0.04f + F.crk_lp * 1.1f) * dl;
            }
        }
        wow_b[F.ww][0] = in[0] + d;                       /* tape: wow and flutter */
        wow_b[F.ww][1] = in[1] + d;
        F.wph = wrap(F.wph + wi);
        F.fph = wrap(F.fph + wi * 17.0f);
        a = 4.0f + wd * (1.0f + sn(F.wph)) * 1.6f + fd * (1.0f + sn(F.fph)) * 1.3f;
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
    playing = 0; part = -1; shown_step = -1; rq.n = 0; tape_stop = 0; speed = 1.0f;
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
int gr_note_at(int lay, int s) { return lay < NTRK ? pat[cur].e[lay][s].on : 0; }
