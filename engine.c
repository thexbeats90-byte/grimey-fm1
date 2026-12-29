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
#define NDIG 10
typedef struct { uint8_t rec[NDIG], plo, phi, cut, vinyl, room, dist, tape, echo, width, chop, repeat, reverse, holes, swing, flip, lead, stab; } style_t;
static const style_t STY[NSTYLE] = {                      /* the records it digs for, how far it slows them, its sound */
    {{R_OPERA, R_HITMAN, R_STASH, R_KINGPIN, R_CZARDAS, R_LAST_ARIA, R_PELHAM, R_SIX_SHOTS, R_GREASE, R_CONSIGLIERE}, 8, 11, 86, 24, 30, 14, 26, 10, 35, 30, 6, 6, 8, 57, 45, 20, 25},
    {{R_OLD_SINGER, R_LOUNGE, R_PENTHOUSE, R_MARBLE, R_TESTIMONY, R_SMOKE_RING, R_SUNDAY, R_LONG_WAY, R_SCALES, R_COURTROOM}, 8, 11, 90, 30, 34, 10, 30, 14, 45, 12, 0, 8, 4, 58, 20, 15, 15},
    {{R_CURTAIN, R_CHURCH, R_FUNERAL, R_WIDOW, R_PRAYER, R_LACKAWANNA, R_MONTANA, R_EAST_SIDE, R_LAST_ARIA, R_LONG_WAY}, 9, 12, 94, 26, 30, 6, 22, 18, 50, 0, 0, 0, 0, 55, 10, 15, 10},
    {{R_BLACK_GLOVES, R_PIZZERIA, R_CONSIGLIERE, R_INDICTMENT, R_WIRETAP, R_HITMAN, R_CZARDAS, R_OPERA, R_SIX_SHOTS, R_SMOKE_RING}, 7, 11, 92, 20, 26, 28, 36, 12, 40, 50, 18, 18, 20, 56, 30, 15, 35}};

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
    l->style = ST_BUFFALO; l->bars = 4; l->bpm = 70; l->swing = 56; l->pitch = 9; l->length = 100; l->tune = 50; l->locut = 38; l->flutter = 10;
    l->low = l->mid = l->high = 50; l->flip = 12; l->mute = 1u << L_GHOST | 1u << L_LEAD | 1u << L_STAB; l->etime = 3;    /* the sample alone: the rest is there to be let in */
     l->trate = 1; l->arate = 1; l->arange = 1; l->arnd = 20;
}
void gr_new_arp(loop_t *l, uint32_t seed)
{
    static const uint8_t RATE[8] = {1, 1, 1, 1, 2, 3, 3, 0};
    seed = (seed + 1u) * 2654435761u; gr_rand(&seed); gr_rand(&seed);
    l->aseed = gr_rand(&seed);
    l->arp = (uint8_t)(1 + (l->arp ? l->arp - 1 + 1 + rn(&seed, NARP - 2) : rn(&seed, NARP - 1)) % (NARP - 1));     /* never the same way twice running */
    l->arate = RATE[rn(&seed, 8)];
    l->arange = (uint8_t)(1 + rn(&seed, 2));
    l->arnd = (uint8_t)(15 + rn(&seed, 7) * 5);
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
        for (i = 0; i < 8 && l->rec == old; i++) l->rec = t->rec[rn(&s, NDIG)];     /* always another record */
        l->timb[L_LOOP] = l->rec;
        l->pitch = (uint8_t)(t->plo + rn(&s, (uint32_t)(t->phi - t->plo + 1)));
        l->start = pct(&s, 70) ? 0 : (uint8_t)(4 * rn(&s, 4));
        l->bpm = (uint8_t)gr_natural_bpm(l);
        l->flip = 12;                                     /* every other bar lower or higher, the Queensbridge way */
        if (pct(&s, t->flip)) { static const uint8_t FL[6] = {9, 10, 7, 11, 15, 9}; l->flip = FL[rn(&s, 6)]; }
        if (l->arp) gr_new_arp(l, gr_rand(&s));
    }
    for (i = 0; i < NLAY; i++)
        if (!(l->lock >> i & 1u)) gr_new_layer(l, i, gr_rand(&s));
    if (sound) {
        l->cut = t->cut; l->vinyl = t->vinyl; l->room = t->room; l->dist = t->dist; l->tape = t->tape; l->echo = t->echo; l->width = t->width;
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
    uint32_t s = l->seed[L_LOOP] ^ 0x51CEu, k, m, r = l->seed[L_LOOP] >> 7;
    int i, j, cur = l->start;
    for (i = 0; i < NSLOTS; i++) {                        /* two bars, then the same again with another end */
        uint32_t in = (uint32_t)i & 15u, mix = in * 7u + r + (i >= 28 ? 5u : 0u);
        if (i >= 16 && i < 28) { o[i] = o[i - 16]; cur = (o[i] & 15) + 1; continue; }
        k = rn(&s, 10); m = rn(&s, 8);                    /* drawn whether used or not: a knob only adds to what is there, */
        if (in == 0) cur = l->start;                      /* a slot at a time as it opens */
        else if (!(in & 1u) && ((in / 2u * 3u + r) % 7u) * 14u + 7u <= l->chop) {      /* a jump: back to the top, to a strong slice, or anywhere */
            j = k < 4 ? l->start : k < 8 ? REC[l->rec].stab[k - 4] : (int)m * 2;
            cur = j == (cur & 15) ? cur + 4 : j;
        }
        j = in == 0 ? PL_FWD : (in & 1u) && ((in / 2u * 3u + r / 7u) & 7u) * 12u + 6u <= l->holes ? PL_OFF
            : (mix * 3u & 15u) * 12u + 6u <= l->reverse ? PL_REV : PL_FWD;
        k = j == PL_FWD && in > 1 && ((mix + 8u) & 15u) * 7u + 4u <= l->repeat ? 1u + (m & 1u) : 0u;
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
        if (g == GH_OCTAVE && pct(&s, 35)) { k = i + rn(&s, 4); p->e[L_GHOST][k * 2] = (ev_t){1, p->at[k], PL_FWD, 12, 90, (uint8_t)(2 + 2 * rn(&s, 2))}; }
        if (g == GH_ECHO && pct(&s, 45)) for (j = 0; j < 3; j++) p->e[L_GHOST][(i * 2 + 3 + j * 3) % 64] = (ev_t){1, p->at[i], PL_FWD, 0, (uint8_t)(100 - 30 * j), 2};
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

/* ----------------------------------------------------------- the crate --- */
/* crate/codec.py's frames: 512 lines, from a range coder with fixed tables, through an MDCT; each overlaps the next. They
 * are kept, the 28 last used, so that voices on the same record share them, backwards too. */
#define NFR 28
#define FFT (FN / 2)
GR_BIG static int16_t fr_b[NFR][2 * FN];
static uint32_t fr_tag[NFR], fr_use[NFR], fr_clock;       /* a frame of FRAME[] + 1 */
static float d_win[FN], d_tw[FFT][2], d_step[64], d_x[FN], d_z[FFT][2];
typedef struct { const uint8_t *p, *end; uint32_t code, rng; } rc_t;

static void rc_norm(rc_t *r) { while (r->rng < 1u << 24) { r->code = r->code << 8 | (r->p < r->end ? *r->p : 0u); r->p++; r->rng <<= 8; } }
static int rc_sym(rc_t *r, const uint16_t *cum)
{
    uint32_t q = r->rng >> 12, i = 0;
    while (cum[i + 1] * q <= r->code) { if (cum[i + 1] >= 4096u) break; i++; }
    r->code -= cum[i] * q;
    r->rng = (uint32_t)(cum[i + 1] - cum[i]) * q;
    rc_norm(r);
    return (int)i;
}
static uint32_t rc_bit(rc_t *r)
{
    uint32_t q = r->rng >> 1, b = r->code >= q;
    if (b) r->code -= q;
    r->rng = q;
    rc_norm(r);
    return b;
}
static uint32_t src_off(int s) { return s < NREC ? REC[s].off : s < NREC + NINST ? INST[s - NREC].off : (uint32_t)sizeof CRATE; }
static int32_t src_len(int s) { return (int32_t)(s < NREC ? REC[s].len : INST[s - NREC].len); }
static uint32_t src_nf(int s) { return s < NREC ? REC[s].nf : INST[s - NREC].len / FN; }      /* the frames it has: a bar of a record may go round */
static uint32_t src_idx(int s) { return s < NREC ? REC[s].idx : INST[s - NREC].idx; }

static void dct4(void)                   /* d_x in place, through a complex transform of half the length */
{
    uint32_t n, j = 0, h, k;
    for (n = 0; n < FFT; n++) {                           /* turned, and in the order the butterflies want */
        float a = d_x[2 * n], b = d_x[FN - 1 - 2 * n], c = d_tw[n][0], s = d_tw[n][1];
        d_z[j][0] = a * c + b * s;
        d_z[j][1] = b * c - a * s;
        for (k = FFT >> 1; j & k; k >>= 1) j ^= k;
        j |= k;
    }
    for (h = 1; h < FFT; h <<= 1)
        for (k = 0; k < h; k++) {
            uint32_t t = k * (512u / h);                  /* k / 2h of a turn, in 1024ths */
            float c = g_sin[(t + 256u) & 1023u], s = g_sin[t];
            for (n = k; n < FFT; n += 2 * h) {
                float *u = d_z[n], *v = d_z[n + h], re = v[0] * c + v[1] * s, im = v[1] * c - v[0] * s;
                v[0] = u[0] - re; v[1] = u[1] - im;
                u[0] += re; u[1] += im;
            }
        }
    for (n = 0; n < FFT; n++) {
        float c = d_tw[n][0], s = d_tw[n][1], a = d_z[n][0], b = d_z[n][1];
        d_x[2 * n] = (a * c + b * s) * 0.0625f;           /* sqrt(2 / 512) */
        d_x[FN - 1 - 2 * n] = (a * s - b * c) * 0.0625f;
    }
}
static int16_t r16(float x) { x *= 0.5f; return (int16_t)lim((int32_t)(x + (x < 0.0f ? -0.5f : 0.5f)), -32768, 32767); }     /* at half: before they overlap, two halves can each be louder than their sum */
static void unpack(int16_t *o, int src, uint32_t f)
{
    const uint8_t *base = (const uint8_t *)CRATE + src_off(src);
    const uint16_t *ix = FRAME + src_idx(src);
    uint32_t nf = src_nf(src), i, k, a, a1, a2;
    int last = 24, d;
    rc_t r = {base + ix[f], f + 1u < nf ? base + ix[f + 1u] : (const uint8_t *)CRATE + src_off(src + 1), 0, 0};
    for (i = 0; i < 4; i++) { r.code = r.code << 8 | (r.p < r.end ? *r.p : 0u); r.p++; }
    r.rng = 0xFFFFFFFFu;
    a1 = a2 = 0;
    for (i = 0; i < NBAND; i++) {
        float st;
        d = rc_sym(&r, STEPC);
        if (d == 31) { for (k = BANDS[i]; k < BANDS[i + 1]; k++) d_x[k] = 0.0f; a1 = a2 = 0; continue; }
        last = lim(last + d - 15, 0, 63);
        st = d_step[last];
        for (k = BANDS[i]; k < BANDS[i + 1]; k++) {
            uint32_t c = 2u * a1 + a2;
            a = (uint32_t)rc_sym(&r, LINEC[CTXQ[c > 28u ? 28u : c]]);
            if (a == 15u) {                               /* a big one: its length, then its bits */
                uint32_t n = 0, v = 0, j;
                while (n < 15u && !rc_bit(&r)) n++;
                for (v = 1, j = 0; j < n; j++) v = v << 1 | rc_bit(&r);
                a = v + 14u;
            }
            d_x[k] = a ? (float)a * (rc_bit(&r) ? -st : st) : 0.0f;
            a2 = a1; a1 = a;
        }
    }
    dct4();
    for (i = 0; i < FN / 2; i++) {                        /* unfolded, windowed */
        o[i] = r16(d_x[FN / 2 + i] * d_win[i]);
        o[FN / 2 + i] = r16(-d_x[FN - 1 - i] * d_win[FN / 2 + i]);
        o[FN + i] = r16(-d_x[FN / 2 - 1 - i] * d_win[FN - 1 - i]);
        o[FN + FN / 2 + i] = r16(-d_x[i] * d_win[FN / 2 - 1 - i]);
    }
}
static uint8_t frame(int src, uint32_t f)                 /* where it is, unpacked if it was not */
{
    uint32_t tag = src_idx(src) + f + 1u, i, old = 0;
    for (i = 0; i < NFR; i++) {
        if (fr_tag[i] == tag) { fr_use[i] = ++fr_clock; return (uint8_t)i; }
        if ((int32_t)(fr_use[i] - fr_use[old]) < 0) old = i;
    }
    unpack(fr_b[old], src, f);
    fr_tag[old] = tag;
    fr_use[old] = ++fr_clock;
    return (uint8_t)old;
}
static void crate_init(void)
{
    uint32_t i;
    for (i = 0; i < FN; i++) { float s = fm_sinf(FM_TWO_PI * ((float)i + 0.5f) / (4.0f * FN)); d_win[i] = fm_sinf(FM_TWO_PI * 0.25f * s * s); }
    for (i = 0; i < FFT; i++) { float t = FM_TWO_PI * (float)(4u * i + 1u) / (8.0f * FN); d_tw[i][0] = fm_sinf(t + FM_TWO_PI * 0.25f); d_tw[i][1] = fm_sinf(t); }
    for (i = 0; i < 64; i++) d_step[i] = fm_exp2f((float)i * 0.25f);
}

/* ------------------------------------------------------------- playback --- */
#define NV 12
typedef struct {
    uint8_t on, lay, live, rel, src, pp;   /* src: a record, or NREC + an instrument; pp: to and fro in [lo, hi) */
    uint8_t full, s0, s1;                  /* full: h holds the four samples round ip; the frames in use */
    int16_t note, rev;
    int32_t ip, lo, hi, gate, blk;
    float fr, inc, env, att, rk, vel, h[4];
} voice_t;
static voice_t V[NV];
static volatile uint8_t nv = NV;          /* how many may sound: fewer when the FM-1 is short of time (gr_load) */

static float smp(voice_t *v, int32_t i)
{
    int32_t n = src_len(v->src), b;
    uint32_t k;
    if (v->src >= NREC) { if (i < 0 || i >= n) return 0.0f; }
    else { while (i < 0) i += n; while (i >= n) i -= n; } /* a record goes round */
    b = i / FN;
    n = (int32_t)src_nf(v->src);
    if (b >= n) b -= n;
    k = src_idx(v->src) + 1u;
    if (v->blk != b || fr_tag[v->s0] != k + (uint32_t)b || fr_tag[v->s1] != k + (uint32_t)(b + 1 >= n ? 0 : b + 1)) {
        v->s0 = frame(v->src, (uint32_t)b);
        v->s1 = frame(v->src, (uint32_t)(b + 1 >= n ? 0 : b + 1));
        v->blk = b;
    }
    i &= FN - 1;
    return 2.0f * (float)(fr_b[v->s0][FN + i] + fr_b[v->s1][i]);
}
static voice_t *start(int lay, int src, int32_t at, int rev, float inc, int32_t gate, float vel, int live, int note, float att)
{
    voice_t *v = 0;
    float worst = 1e9f;
    int i;
    for (i = 0; i < nv; i++) {
        float q = !V[i].on ? -1.0f : V[i].env * (V[i].rel ? 0.2f : 1.0f) + (V[i].live ? 1.0f : 0.0f);
        if (q < worst) { worst = q; v = &V[i]; }
    }
    v->on = 1; v->lay = (uint8_t)lay; v->src = (uint8_t)src; v->live = (uint8_t)live; v->rel = 0; v->pp = 0; v->note = (int16_t)note;
    v->ip = at; v->rev = (int16_t)rev; v->fr = 0.0f; v->inc = inc; v->gate = gate; v->vel = vel; v->env = 0.0f; v->full = 0; v->blk = -1;
    v->att = 1.0f / (att * GR_SR); v->rk = decay(0.05f);
    return v;
}
static float voice(voice_t *v, float speed)
{
    float a, b, c, d, f = v->fr, y;
    int32_t i = v->ip, s = v->rev ? -1 : 1, n;
    if (v->gate > 0 && --v->gate == 0) v->rel = 1;
    if (v->rel) { v->env *= v->rk; if (v->env < 0.0005f) { v->on = 0; return 0.0f; } }
    else if (v->env < 1.0f) { v->env += v->att; if (v->env > 1.0f) v->env = 1.0f; }
    if (!v->full) { for (n = 0; n < 4; n++) v->h[n] = smp(v, i + s * (n - 1)); v->full = 1; }
    a = v->h[0]; b = v->h[1]; c = v->h[2]; d = v->h[3];
    y = b + 0.5f * f * (c - a + f * (2.0f * a - 5.0f * b + 4.0f * c - d + f * (3.0f * (b - c) + d - a)));   /* Hermite */
    f += v->inc * speed;
    n = (int32_t)f;
    v->fr = f - (float)n;
    if (n > 3) { i += s * n; v->full = 0; }
    else for (; n > 0; n--) { i += s; v->h[0] = v->h[1]; v->h[1] = v->h[2]; v->h[2] = v->h[3]; v->h[3] = smp(v, i + 2 * s); }
    if (v->src < NREC) {
        int32_t len = src_len(v->src);
        if (v->pp) { if (i >= v->hi) { i = v->hi - 1; v->rev = 1; v->full = 0; } else if (i < v->lo) { i = v->lo; v->rev = 0; v->full = 0; } }
        else if (i >= len) i -= len;
        else if (i < 0) i += len;
    } else if (i >= src_len(v->src) || i < 0) { v->on = 0; }
    v->ip = i;
    return y * (1.0f / 32768.0f) * v->env * v->vel;
}

/* ------------------------------------------------------------- sequencer --- */
static volatile uint8_t want_play, want_export, want_panic, tape_stop;
static uint8_t playing;
static int32_t pos, len, nstep, nat, spp;                 /* samples into the loop; the next step and when; samples a step */
static volatile int32_t part = -1, shown_step = -1;
static int32_t gap;                      /* samples of silence left between the parts */
static volatile uint8_t mask = 0x1F;
static float lev[NLAY], speed = 1.0f, trans = 1.0f;       /* trans: the key held on the loop, as a ratio */
static struct { uint8_t key[8], n; int32_t t, in, per, k, up; } ar;            /* the keys held on the loop, and the arpeggio */
static struct { int32_t n, per, in, sl; float up; } rq;             /* a slot's repeats still to come */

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
static float flip(const loop_t *l, int step) { return step >> 4 & 1 ? (float)l->flip - 12.0f : 0.0f; }
static int32_t slice_at(const loop_t *l, int s) { return (int32_t)(REC[l->rec].len / NSLICE) * (s & 15); }
static float g_att(const loop_t *l) { return 0.003f + (float)(l->attack * l->attack) * 0.000025f; }
static float g_tail(const loop_t *l) { return 0.012f + (float)(l->release * l->release) * 0.00009f; }
static void cut_in(const loop_t *l, int sl, int rev, int32_t dur, float semi)   /* the main loop: one slice at a time */
{
    int32_t a = slice_at(l, sl), g = l->length >= 100 ? 0 : (int32_t)((float)dur * (0.08f + 0.0092f * (float)l->length));
    voice_t *v;
    hush(L_LOOP, g_tail(l));
    v = start(L_LOOP, l->rec, rev ? a + (int32_t)(REC[l->rec].len / NSLICE) - 1 : a, rev, g_inc(l) * fm_exp2f(semi / 12.0f), g, 0.92f, 0, 0, g_att(l));
    v->rk = decay(0.05f + g_tail(l));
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
/* the arpeggio: one clean note, of an instrument that goes with the record, up and down the record's own harmony, or the chord held. It is a
 * figure of one bar that comes round, the fourth time with another end; its seed says which, and where it breathes. */
static const uint8_t ARATE[NRATE] = {48, 24, 16, 12, 8, 6};                    /* twelfths of a step */
static int32_t ar_at(const loop_t *l, int32_t k)          /* when its note k comes: with the loop's swing */
{
    int r = l->arate % NRATE;
    float w = (float)spp * ((float)l->swing - 50.0f) / 50.0f;
    return spp * ARATE[r] * k / 12 + (k & 1 ? (r == 1 ? (int32_t)(w * 0.5f) : r == 3 ? (int32_t)w : 0) : r == 3 && (k & 2) ? (int32_t)(w * 0.5f) : 0);
}
static int arp_pick(const loop_t *l, const uint8_t *at, int32_t k, int step, int *slice, int *how)   /* its note k: semitones from REC's note; how: 0 silent, 1, 2 backwards, 3 a slice */
{
    const rec_t *r = &REC[l->rec];
    int per = 192 / ARATE[l->arate % NRATE], b = (int)(k % per), i, j, m, n = lim(ar.n, 0, 8), semi[8], g, base = INST[REC[l->rec].tone].note;
    uint32_t h = (l->aseed ^ (uint32_t)(b + (k / per % 4 == 3 && b * 4 >= per * 3 ? 97 : 0)) * 2654435761u) | 1u;
    *slice = at[step / 2 & ~3];
    *how = 1;
    gr_rand(&h); gr_rand(&h); gr_rand(&h);
    if (n > 1) {                                          /* the keys held, from the lowest; middle C is the record's root */
        g = ((int)r->root - base % 12 + 18) % 12 - 6;
        for (i = 0; i < n; i++) semi[i] = ar.key[i] - 60 + g;
        for (i = 1; i < n; i++) for (j = i; j && semi[j - 1] > semi[j]; j--) { m = semi[j]; semi[j] = semi[j - 1]; semi[j - 1] = m; }
    } else {                                              /* what the record has at this half bar, moved by a key */
        uint32_t pcs = r->pcs[*slice / 2 & 7];
        for (i = -4, m = 0; i < 8; i++) if (pcs >> ((base + i) % 12) & 1u && m < 4) semi[m++] = i + (n ? ar.key[0] - 60 : 0);
        n = m;
    }
    m = n * lim(l->arange, 1, 3);
    b += (int)(l->aseed >> 9 & 3u);                       /* where in the figure the bar begins */
    if (l->arp == AR_UP) i = b % m;
    else if (l->arp == AR_DOWN) i = m - 1 - b % m;
    else if (l->arp == AR_BOTH) { j = m > 1 ? 2 * m - 2 : 1; i = b % j; if (i >= m) i = j - i; }
    else i = (int)rn(&h, (uint32_t)m);
    g = semi[i % n] + 12 * (i / n) - (l->arange > 2 ? 12 : 0);
    if (k % per && rn(&h, 100) < l->arnd) {                     /* chance: it breathes, a slice of the record, backwards, an octave */
        i = (int)rn(&h, 10);
        if (i < 5) *how = 0;
        else if (i < 7) { *how = 3; *slice = r->stab[rn(&h, 4)]; g = n && ar.n ? ar.key[0] - 60 : 0; }
        else if (i < 8) *how = 2;
        else g += g > 5 ? -12 : 12;
    }
    return g;
}
static void arp_note(const pat_t *p, int32_t k, int32_t at)
{
    const loop_t *l = &p->l;
    const rec_t *r = &REC[l->rec];
    int step = (int)(at / spp) % p->steps, sl, how, g = arp_pick(l, p->at, k, step, &sl, &how), src = NREC + r->tone;
    int32_t per = spp * ARATE[l->arate % NRATE] / 12, gate = l->length >= 100 ? 0 : (int32_t)((float)per * (0.1f + 0.009f * (float)l->length));
    float inc = g_inc(l) * fm_exp2f(((float)g + flip(l, step)) / 12.0f), at_ = 0.002f + (float)(l->attack * l->attack) * 0.000006f;
    voice_t *v;
    if (!how) return;                                     /* the last note rings on through it */
    hush(L_LOOP, 0.07f + g_tail(l));
    if (how == 3) v = start(L_LOOP, l->rec, slice_at(l, sl), 0, inc, gate ? gate : 2 * spp, 0.85f, 0, 0, at_);
    else v = start(L_LOOP, src, how == 2 ? src_len(src) * 2 / 5 : 0, how == 2, inc, gate, k & 3 ? 0.75f : 0.92f, 0, 0, at_);
    v->rk = decay(0.07f + g_tail(l));
}
static void fire(const pat_t *p, int s)
{
    const loop_t *l = &p->l;
    const ev_t *e = &p->e[L_LOOP][s];
    float fl = flip(l, s), tr = (float)l->pitch - 12.0f + ((float)l->tune - 50.0f) / 100.0f + fl, up = fm_exp2f(fl / 12.0f);
    int moved = trans != 1.0f;
    shown_step = s;
    if (l->arp) {
        rq.n = 0;
    } else if (!(s & 1) && ((p->slot[s / 2] >> 4 & 3) != PL_ON || moved)) {    /* moved by a key: cut at every slot, to keep time */
        rq.n = 0;
        if (!(mask & 1u << L_LOOP) || (p->slot[s / 2] >> 4 & 3) == PL_OFF) {
            hush(L_LOOP, 0.02f + g_tail(l));
        } else {
            int r = p->slot[s / 2] >> 6, sl = p->slot[s / 2] & 15;
            int32_t d = until_next(p, s);
            if (r) { rq.per = spp * 2 >> r; rq.n = (1 << r) - 1; rq.in = rq.per; rq.sl = sl; rq.up = fl; d = rq.per; }
            cut_in(l, sl, (p->slot[s / 2] >> 4 & 3) == PL_REV, d, fl);
        }
    }
    e = &p->e[L_GHOST][s];
    if (e->on && mask >> L_GHOST & 1u) { hush(L_GHOST, l->timb[L_GHOST] == GH_FREEZE ? 0.7f : 0.03f); ghost(l, e, fl, e->len * spp, 0, 0, (float)e->vel / 127.0f); }
    e = &p->e[L_LEAD][s];
    if (e->on && mask >> L_LEAD & 1u) { hush(L_LEAD, 0.12f); lead(l, e->src, tr, e->len * spp, 0, (float)e->vel / 127.0f); }
    e = &p->e[L_STAB][s];
    if (e->on && mask >> L_STAB & 1u) { hush(L_STAB, 0.02f); start(L_STAB, l->rec, slice_at(l, e->src), 0, g_inc(l) * up, e->len * spp, 0.9f, 0, 0, 0.002f); }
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
    if (lay == L_LOOP) {                                  /* the keys held, in the order they were pressed */
        for (i = 0; i < ar.n && ar.key[i] != note; i++)
            ;
        if (i < ar.n) { for (ar.n--; i < ar.n; i++) ar.key[i] = ar.key[i + 1]; }
        if (vel && ar.n < 8) ar.key[ar.n++] = (uint8_t)note;
    }
    if (!vel) {
        for (i = 0; i < NV; i++)
            if (V[i].on && V[i].live && V[i].note == note && V[i].lay == lay) { V[i].rel = 1; V[i].live = 0; }
        return;
    }
    if (lay == L_PAD) {                                   /* a slice, over the loop */
        int32_t a = slice_at(l, note & 15), q = src_len(l->rec) / NSLICE;
        for (i = 0; i < NV; i++) if (V[i].on && V[i].lay == L_LOOP && V[i].live) { V[i].rel = 1; V[i].live = 0; V[i].rk = decay(0.015f); }
        start(L_LOOP, l->rec, note >> 4 & 1 ? a + 2 * q - 1 : a, note >> 4 & 1, g_inc(l), 2 * spp, g, 1, note, g_att(l));
    } else if (lay == L_LOOP) {                           /* the sample at the key's pitch; the running loop moves instead (gr_render) */
        if (l->arp) { if (ar.n == 1 && !playing) { ar.t = 0; ar.k = 0; ar.in = 0; } }
        else if (!playing) start(L_LOOP, l->rec, slice_at(l, l->start), 0, g_inc(l) * fm_exp2f((float)(note - 60) / 12.0f), 0, g, 1, note, g_att(l))->rk = decay(0.05f + g_tail(l));
    } else if (lay == L_GHOST) {
        int st = shown_step < 0 ? l->start : shown_step / 2, m = l->timb[L_GHOST];
        ev_t e = {1, shown_step < 0 ? l->start : p->at[st], m == GH_REVERSE ? PL_REV : PL_FWD, m == GH_OCTAVE ? 12 : 0, 0, 0};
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
    float elp, clp[8], m[2][2], hp[2], wph, fph, vph, cph, tph, hiss, crk, crk_lp, pop, drop, dph, act;
    float eq[2][2], comp, vlp[2], vc, vclp, vpop, dlp[2], dhp[2], tlp[2][2], thp[2], th, sag, sagto;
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

static volatile float mtr[3], mlay[NLAY];                 /* for the screen: the bands' and the layers' levels */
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
static void go(const pat_t *p, int pt) { hush(-1, 0.03f); rq.n = 0; playing = 1; pos = 0; part = pt; gap = 0; ar.in = 0; ar.k = 0; ar.t = 0; timing(p); }
static float eqg(int k) { return (float)(k * k) * 0.0004f; }                   /* a band of the mixer: 50 as it is, 100 +12 dB */

void gr_render(float *out, uint32_t n)
{
    const pat_t *p;
    const loop_t *l;
    uint32_t i, k;
    static const float TDIV[NDIV] = {8.0f, 4.0f, 2.0f, 4.0f / 3.0f, 1.0f}, ETIM[NTIME] = {1.0f, 4.0f / 3.0f, 2.0f, 3.0f};
    float pk[3] = {0.0f, 0.0f, 0.0f}, mk, hk, wd, fd, td, ti, elev, rlev, dl, wi, wid, eql, eqm, eqh, lk, hhk, vn, vk, dd, dg, dk, tp, tk, tg, thk, vw, cw, cf;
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
    trans = playing && !l->arp && ar.n && part < 0 ? fm_exp2f(((float)ar.key[ar.n - 1] - 60.0f) / 12.0f) : 1.0f;
    if (!(mask & 1u << L_LOOP)) { hush(L_LOOP, 0.05f); rq.n = 0; }
    if (!(mask & 1u << L_GHOST)) hush(L_GHOST, 0.05f);
    mk = coef(500.0f * fm_exp2f((float)l->cut * 0.053f));                  /* 500 Hz .. 19 kHz */
    hk = coef(20.0f * fm_exp2f((float)l->locut * 0.052f));                 /* 20 .. 730 Hz */
    lk = coef(320.0f); hhk = coef(2600.0f);
    eql = eqg(l->low); eqm = eqg(l->mid); eqh = eqg(l->high);
    wid = (float)l->width * 0.0045f;
    vn = (float)l->vinyl / 100.0f;                                        /* VINYL: squeezed, dusty, off its centre */
    vk = coef(16000.0f - 10500.0f * vn * vn);
    dd = (float)l->dist / 100.0f;                                         /* DISTORT: from warm to torn */
    dg = 1.0f + dd * dd * 26.0f + dd * 3.0f;
    dk = coef(17000.0f - 10500.0f * dd);
    tp = (float)l->tape / 100.0f;                                         /* CASSETTE: pressed, dull, hissing, unsteady */
    tk = coef(17000.0f * fm_exp2f(-2.2f * tp * tp));
    tg = 1.0f + 2.2f * tp;
    thk = coef(20.0f + 90.0f * tp);
    td = (float)l->trem * 0.0045f;
    ti = 1.0f / ((float)spp * TDIV[l->trate % NDIV]);
    elev = (float)l->echo / 100.0f;
    rlev = (float)l->room / 100.0f;
    F.el = lim((int32_t)((float)spp * ETIM[l->etime % NTIME]), 64, ECHO_N - 1);
    wi = len ? (float)(1 + len / 70000) / (float)len : 0.6f / GR_SR;      /* whole turns in a loop: its ends meet */
    wd = (float)l->wow * 1.45f;
    fd = (float)l->flutter * 0.065f;
    vw = vn * vn * 60.0f;                                                 /* the turn of the plate */
    cw = tp * tp * 62.0f;
    cf = tp * tp * 2.6f;
    dl = (float)l->level[L_DUST] / 100.0f;
    for (i = 0; i < n; i++) {
        float in[2], d = 0.0f, e, mono = 1e-12f, y, a, fr, w, x;      /* never quite nothing: filters that fade below what a float holds are slow */
        int32_t ri;
        if (playing) {
            if (gap > 0) {
                if (--gap == 0) { pos = 0; nstep = 0; nat = 0; ar.in = 0; ar.k = 0; }
            } else {
                while (nstep < p->steps && pos >= nat) {
                    fire(p, nstep++);
                    nat = nstep < p->steps ? step_at(p, nstep) : len;
                }
                if (rq.n && --rq.in <= 0) { rq.n--; rq.in = rq.per; cut_in(l, rq.sl, 0, rq.per, rq.up); }
                if (l->arp && --ar.in <= 0) {
                    int32_t per = spp * ARATE[l->arate % NRATE] / 12;
                    ar.k = (pos + per / 2) / per;         /* the nearest beat of its grid */
                    if (mask >> L_LOOP & 1u) arp_note(p, ar.k, pos);
                    ar.in = ar_at(l, ar.k + 1) - pos;
                    if (len - pos - ar.in < per / 2) ar.in = len;             /* the last one: the loop's start is next */
                }
                if (++pos >= len) {
                    pos = 0; nstep = 0; nat = 0; ar.in = 0;
                    if (part >= 0) {                      /* the export: the next part after a bar's silence */
                        if (++part > NLAY) { part = -1; playing = 0; shown_step = -1; }
                        gap = spp * 16;
                        hush(-1, 0.3f);
                        set_mask(l);
                    }
                }
            }
        } else if (l->arp && ar.n) {                      /* stopped: the keys alone drive it */
            if (--ar.in <= 0) { arp_note(p, ar.k, ar.t); ar.in = ar_at(l, ar.k + 1) - ar_at(l, ar.k); ar.k++; ar.t = (ar.t + ar.in) % (spp * p->steps); ar.up = 1; }
        } else if (ar.up) { ar.up = 0; hush(L_LOOP, 0.05f + g_tail(l)); }
        for (k = 0; k < NLAY; k++)                        /* levels glide: a turned knob does not click */
            lev[k] += ((float)l->level[k] / 100.0f - lev[k]) * 0.002f;
        if (tape_stop) { speed -= 1.0f / (0.7f * GR_SR); if (speed < 0.0f) speed = 0.0f; }
        else if (speed < 1.0f) { speed += 1.0f / (0.12f * GR_SR); if (speed > 1.0f) speed = 1.0f; }
        a = playing && gap <= 0 ? 1.0f : 0.0f;
        for (k = 0; k < NV; k++)
            if (V[k].on) { mono += voice(&V[k], V[k].live ? speed : speed * trans) * lev[V[k].lay]; a = 1.0f; }
        F.act += (a - F.act) * 0.0006f;                   /* the noises come and go with the music */
        if (F.act < 0.0001f) F.act = 0.0f;
        if (tape_stop || speed < 1.0f) mono *= speed < 0.2f ? speed * 5.0f : 1.0f;
        F.tph = wrap(F.tph + ti);
        mono *= 1.0f - td * (1.0f + sn(F.tph));
        a = fm_fabsf(mono);                               /* the vinyl's squeeze: quiet things come up */
        F.comp += (a > F.comp ? 0.004f : 0.00012f) * (a - F.comp);
        mono *= (1.0f + 1.5f * vn) / (1.0f + vn * F.comp * 7.0f);
        wid_b[F.ww] = mono;                               /* the sides: the same a little later, with opposite signs */
        a = wid_b[(F.ww - 487) & (WOW_N - 1)] - 0.6f * wid_b[(F.ww - 911) & (WOW_N - 1)];
        in[0] = mono + wid * a;
        in[1] = mono - wid * a;
        w = nz();
        if (vn > 0.0f && F.act > 0.0f) {                  /* and its dust */
            if ((noise >> 12 & 0x3FFFu) < 1u + (uint32_t)(vn * 5.0f)) F.vc = 0.15f + 0.6f * w * w;
            if ((noise >> 9 & 0x7FFFFu) < 1u + (uint32_t)(vn * 4.0f)) F.vpop = 0.9f;
            F.vc = F.vc * 0.88f + 1e-15f; F.vpop = F.vpop * 0.97f + 1e-15f;
            F.vclp += 0.45f * (F.vc * w + F.vpop * 0.5f * w + 0.03f * w - F.vclp);
            x = F.vclp * (0.10f * vn + 0.42f * vn * vn) * F.act;
        } else { x = 0.0f; }
        for (k = 0; k < 2; k++) {
            float lo, hi;
            y = in[k];
            F.hp[k] += hk * (y - F.hp[k]);
            y -= F.hp[k];
            F.eq[k][0] += lk * (y - F.eq[k][0]); lo = F.eq[k][0];      /* the mixer: three bands that add up to the whole */
            F.eq[k][1] += hhk * (y - F.eq[k][1]); hi = y - F.eq[k][1];
            if (!k && !(i & 7u)) { float mi = (F.eq[k][1] - lo) * eqm; if (lo * eql > pk[0]) pk[0] = lo * eql; if (mi > pk[1]) pk[1] = mi; if (hi * eqh > pk[2]) pk[2] = hi * eqh; }
            y = lo * eql + (F.eq[k][1] - lo) * eqm + hi * eqh;
            F.m[k][0] += mk * (y - F.m[k][0]);
            F.m[k][1] += mk * (F.m[k][0] - F.m[k][1]);
            y = F.m[k][1];
            F.vlp[k] += vk * (y - F.vlp[k]);
            y += (F.vlp[k] - y) * vn;
            y += x;
            if (dd > 0.0f) {                              /* lopsided, so even harmonics too; what it adds is taken off again */
                float g = y * dg + 0.25f * dd;
                g = g / (1.0f + fm_fabsf(g));
                F.dhp[k] += 0.002f * (g - F.dhp[k]);
                g -= F.dhp[k];
                F.dlp[k] += dk * (g - F.dlp[k]);
                a = dd * 4.0f; if (a > 1.0f) a = 1.0f;
                y += (F.dlp[k] * (0.60f - 0.20f * dd) - y) * a;
            }
            in[k] = y;
        }
        mono = 0.5f * (in[0] + in[1]);
        e = (float)echo_b[(F.ew - F.el) & (ECHO_N - 1)] / 32768.0f;
        F.elp += 0.3f * (e - F.elp) + 1e-15f;                      /* each repeat darker */
        echo_b[F.ew] = q15((mono + F.elp * 0.5f) * 0.7f);
        F.ew = (F.ew + 1) & (ECHO_N - 1);
        for (k = 0; k < 2; k++) {
            y = in[k] + F.elp * elev * 1.3f;
            y += room((int)k, (y * 0.5f + mono * 0.5f) * rlev) * 0.85f;
            in[k] = y;
        }
        /* the dust layer: vinyl (hiss, crackle, a pop now and then), tape (hiss that breathes) or rain */
        if (playing && gap <= 0 && dl > 0.0f && mask >> L_DUST & 1u) {
            int du = l->timb[L_DUST];
            F.hiss += (du == DU_TAPE ? 0.5f : 0.25f) * (w - F.hiss);
            if (du == DU_RAIN) {
                if ((noise >> 11 & 0x1FFu) == 0u) { F.drop = 0.12f + 0.3f * fm_fabsf(w) * fm_fabsf(w); F.dph = 0.02f + 0.05f * fm_fabsf(nz()); }
                F.drop = F.drop * 0.988f + 1e-15f; F.pop = wrap(F.pop + F.dph);
                d = (F.hiss * 0.05f + F.drop * sn(F.pop) * 0.35f) * dl;
            } else if (du == DU_TAPE) {
                d = F.hiss * 0.06f * (1.0f + 0.5f * sn(F.wph)) * dl;
            } else {
                if ((noise >> 12 & 0x3FFFu) == 0u) F.crk = 0.25f + 0.5f * fm_fabsf(w);
                if ((noise >> 10 & 0x3FFFFu) == 7u) F.pop = 0.8f;
                F.crk = F.crk * 0.90f + 1e-15f; F.pop = F.pop * 0.975f + 1e-15f;
                F.crk_lp += 0.4f * (F.crk * w + F.pop * 0.5f * w - F.crk_lp);
                d = (F.hiss * 0.04f + F.crk_lp * 1.1f) * dl;
            }
        }
        if (tp > 0.0f) {                                  /* the cassette: the whole of it recorded, hiss, a tape that sticks */
            F.th += 0.55f * (nz() - F.th);
            if ((noise >> 8 & 0x7FFFu) == 9u) F.sagto = fm_fabsf(w) * tp * 0.55f;
            F.sagto = F.sagto * 0.99992f + 1e-15f;
            F.sag += 0.0009f * (F.sagto - F.sag);
        }
        for (k = 0; k < 2; k++) {
            y = in[k] + d;
            if (tp > 0.0f) {
                x = soft(y * tg * 0.95f) * (1.0f - 0.36f * tp);
                F.thp[k] += thk * (x - F.thp[k]); x -= F.thp[k];
                x += F.th * (0.004f + 0.022f * tp) * tp * F.act;
                F.tlp[k][0] += tk * (1.0f - F.sag) * (x - F.tlp[k][0]);
                F.tlp[k][1] += tk * (F.tlp[k][0] - F.tlp[k][1]);
                a = tp * 5.0f; if (a > 1.0f) a = 1.0f;
                y += (F.tlp[k][1] * (1.0f - F.sag) - y) * a;
            }
            wow_b[F.ww][k] = soft(y * 1.08f);
        }
        F.wph = wrap(F.wph + wi);                         /* one unsteady motor for all the wows */
        F.fph = wrap(F.fph + wi * 17.0f);
        F.vph = wrap(F.vph + wi * 2.0f);
        F.cph = wrap(F.cph + wi * 29.0f);
        a = 4.0f + wd * (1.0f + sn(F.wph)) * 1.6f + fd * (1.0f + sn(F.fph)) * 1.3f + vw * (1.0f + sn(F.vph)) + cw * (1.0f + sn(wrap(F.wph + 0.3f)))
            + cf * (1.0f + sn(F.cph));
        if (a > (float)(WOW_N - 4)) a = (float)(WOW_N - 4);
        ri = (int32_t)a;
        fr = a - (float)ri;
        for (k = 0; k < 2; k++)
            out[2 * i + k] = fm_clampf(wow_b[(F.ww - ri) & (WOW_N - 1)][k] * (1.0f - fr)
                                       + wow_b[(F.ww - ri - 1) & (WOW_N - 1)][k] * fr, -0.98f, 0.98f);
        F.ww = (F.ww + 1) & (WOW_N - 1);
    }
    for (k = 0; k < 3; k++) mtr[k] = pk[k] > mtr[k] ? pk[k] : mtr[k] * 0.94f;
    for (k = 0; k < NLAY; k++) {
        float a = 0.0f;
        for (i = 0; i < NV; i++) if (V[i].on && V[i].lay == k && V[i].env * V[i].vel > a) a = V[i].env * V[i].vel;
        a *= lev[k];
        mlay[k] = a > mlay[k] ? a : mlay[k] * 0.93f;
    }
}

/* --------------------------------------------------------------- control --- */
void gr_panic(void)
{
    int i;
    for (i = 0; i < NV; i++) V[i].on = 0;
    playing = 0; part = -1; shown_step = -1; rq.n = 0; tape_stop = 0; speed = 1.0f; ar.n = 0; ar.up = 0;
}
void gr_init(void)
{
    int i;
    loop_t l;
    for (i = 0; i <= 1024; i++) g_sin[i] = fm_sinf((float)i * FM_TWO_PI / 1024.0f);
    crate_init();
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
void gr_load(uint32_t pct)               /* how busy the FM-1 is: near its limit, fewer sounds at once */
{
    static uint8_t calm;
    int i;
    if (pct > 84u) { calm = 0; if (nv > 5) { nv--; for (i = nv; i < NV; i++) if (V[i].on && !V[i].rel) { V[i].rk = decay(0.02f); V[i].rel = 1; } } }
    else if (pct < 65u && nv < NV && ++calm > 40) { calm = 0; nv++; }
}
float gr_meter(int k) { return k < 3 ? mtr[k] : mlay[k - 3]; }
int gr_arp_peek(const loop_t *l, int k, int *how)          /* the arpeggio's note k, in semitones, for the screen */
{
    int sl;
    return arp_pick(l, pat[cur].at, k, 0, &sl, how);
}
int gr_arp_at(void) { return playing || ar.up ? (int)ar.k : -1; }
int gr_moved(void) { return ar.n ? ar.key[ar.n - 1] - 60 : 0; }
