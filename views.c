/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1's other pictures: each page has its own, drawn over a brick wall in the same fat pixels, and what a knob
 * does shows right above it: four columns of 30, a knob each. */
enum { PG_HOME, PG_FX, PG_FX2, PG_ENV, PG_MIX, PG_AMP, PG_LFO, PG_GLO, PG_TAKE, PG_SEQ, PG_CHOP, PG_EDIT, PG_SAVE, NPAGE };
static const uint16_t ACC[NPAGE] = {RGB(224, 92, 48), RGB(224, 92, 48), RGB(224, 92, 48), RGB(88, 178, 152), RGB(88, 178, 152), RGB(88, 178, 152),
    RGB(170, 128, 214), RGB(238, 178, 72), RGB(142, 188, 92), RGB(228, 120, 60), RGB(228, 120, 60), RGB(98, 164, 214), RGB(222, 116, 128)};
static const uint16_t WALL[NPAGE][2] = {{0, 0}, {RGB(92, 58, 56), RGB(70, 44, 46)}, {RGB(92, 58, 56), RGB(70, 44, 46)}, {RGB(56, 76, 76), RGB(42, 58, 62)},
    {RGB(56, 76, 76), RGB(42, 58, 62)}, {RGB(56, 76, 76), RGB(42, 58, 62)}, {RGB(72, 60, 92), RGB(56, 46, 74)}, {RGB(98, 76, 50), RGB(76, 58, 42)},
    {RGB(64, 80, 60), RGB(48, 62, 48)}, {RGB(94, 66, 54), RGB(72, 50, 44)}, {RGB(94, 66, 54), RGB(72, 50, 44)}, {RGB(56, 70, 92), RGB(44, 54, 74)}, {RGB(90, 60, 70), RGB(70, 46, 56)}};

static void pb(int x, int y, int w, int h, int c)
{
    int i, j;
    for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) dot(px, i, j, c);
}
static void disc(int cx, int cy, int r0, int r1, int c)   /* r0 <= distance < r1 */
{
    int i, j;
    for (j = -r1; j <= r1; j++) for (i = -r1; i <= r1; i++) { int d = i * i + j * j; if (d >= r0 * r0 && d < r1 * r1) dot(px, cx + i, cy + j, c); }
}
static void ray(float x, float y, float turn, float r0, float r1, int c)
{
    float s = sn(turn + 1.0f), k = sn(turn + 1.25f);
    for (; r0 <= r1; r0 += 0.7f) dot(px, (int)(x + k * r0 + 0.5f), (int)(y + s * r0 + 0.5f), c);
}
static void ln(int x0, int y0, int x1, int y1, int c)
{
    int dx = x1 - x0, dy = y1 - y0, m = dx < 0 ? -dx : dx, i;
    if ((dy < 0 ? -dy : dy) > m) m = dy < 0 ? -dy : dy;
    for (i = 0; i <= m; i++) dot(px, x0 + (m ? dx * i / m : 0), y0 + (m ? dy * i / m : 0), c);
}
static float turnof(uint32_t period) { return (float)(sc.t % period) / (float)period; }   /* 15 frames a second */

static void wall(int page)               /* bricks, a shelf, a lamp over it */
{
    static const uint16_t V[] = {0, 0, RGB(26, 21, 27), RGB(112, 94, 92), RGB(44, 36, 42), RGB(240, 230, 200), 0, RGB(150, 132, 122), RGB(255, 56, 40), RGB(255, 226, 150)};
    int x, y;
    for (x = 0; x < NPAL - NK; x++) pal16[NK + x] = swap16(V[x]);
    pal16[V_BG] = swap16(WALL[page][0]); pal16[V_LINE] = swap16(WALL[page][1]); pal16[V_ACC] = swap16(ACC[page]);
    for (y = 0; y < SH; y++)
        for (x = 0; x < SW; x++) px[y][x] = (uint8_t)(y % 6 == 5 || (x + (y / 6 % 2) * 6) % 12 == 0 ? V_LINE : V_BG);
    pb(0, 61, SW, 2, V_BODY); pb(0, 63, SW, SH - 63, V_EDGE);
}

static void v_fx(const loop_t *l, int on)                 /* a deck, a hall, a fuzz box, a cassette */
{
    int i, j, v = l->vinyl, r;
    uint32_t h;
    pb(2, 30, 27, 31, V_BODY); pb(2, 30, 27, 1, V_DIM); pb(3, 58, 25, 2, V_EDGE);                  /* the deck */
    disc(14, 44, 0, 12, V_DARK); disc(14, 44, 7, 8, V_EDGE); disc(14, 44, 10, 11, V_EDGE); disc(14, 44, 0, 4, V_ACC); dot(px, 14, 44, V_PALE);
    for (i = 0; i < 2; i++) ray(14, 44, (on ? turnof(27) : 0.1f) + 0.5f * (float)i, 5, 11, V_DIM);
    ln(26, 33, 26, 40, V_PALE); ln(26, 40, 21, 47, V_PALE); pb(25, 32, 3, 2, V_PALE);
    for (i = 0; i < v / 3; i++) { h = ((uint32_t)i * 2654435761u) ^ (on ? sc.t / 2u * 40503u : 0u); h ^= h >> 15; h *= 2246822519u; dot(px, 2 + (int)(h >> 9) % 27, 8 + (int)(h >> 17) % 48, V_PALE); }
    /* the hall: as many arches lit as it is deep */
    for (i = 0; i <= 6; i++) {
        int w = 26 - i * 4, hh = 46 - i * 6, lit = i * 100 < l->room * 7 + 1;
        pb(45 - w / 2, 58 - hh + i, w, hh - i + 3, i & 1 ? V_BODY : V_DARK);
        pb(45 - w / 2, 58 - hh + i, w, 1, lit ? V_ACC : V_EDGE); pb(45 - w / 2, 58 - hh + i, 1, hh - i + 3, lit ? V_ACC : V_EDGE); pb(44 + w / 2, 58 - hh + i, 1, hh - i + 3, lit ? V_ACC : V_EDGE);
    }
    pb(64, 26, 22, 35, V_ACC); pb(64, 26, 22, 1, V_PALE); pb(64, 59, 22, 2, V_DARK); pb(66, 28, 18, 13, V_DARK);   /* the box */
    disc(75, 34, 0, 5, V_BODY); ray(75, 34, 0.62f + 0.0076f * (float)l->dist, 1, 5, V_PALE);
    disc(75, 51, 0, 5, V_DIM); disc(75, 51, 0, 3, V_PALE);
    disc(75, 44, 0, 2, l->dist ? V_RED : V_DARK);
    for (i = 0; i < l->dist / 12; i++) {                  /* sparks */
        h = (uint32_t)(i + 3) * 2246822519u + sc.t / 2u * 7919u; h ^= h >> 13;
        r = 60 + (int)(h % 30u); j = 6 + (int)(h / 31u % 17u); dot(px, r, j, V_LAMP); dot(px, r + 1, j + 1, V_LAMP); dot(px, r, j + 2, V_LAMP); dot(px, r + 1, j + 3, V_RED);
    }
    pb(91, 30, 28, 20, V_DARK); pb(92, 31, 26, 18, V_BODY); pb(94, 33, 22, 5, V_PALE); pb(94, 35, 22, 1, V_ACC);   /* the cassette */
    pb(97, 39, 16, 7, V_DARK);
    for (i = 0; i < 2; i++) {
        int X = i ? 110 : 100, R = i ? 2 + l->tape / 40 : 4 - l->tape / 40;
        disc(X, 42, 0, R + 1, V_EDGE); disc(X, 42, 0, 2, V_PALE);
        dot(px, X + (int)(2.4f * sn(turnof(on ? 20 : 1) + 1.25f)), 42 + (int)(2.4f * sn(turnof(on ? 20 : 1) + 1.0f)), V_PALE);
    }
    pb(98, 47, 14, 2, V_EDGE);
    for (i = 0; i < 28; i++) dot(px, 91 + i, 54 + (int)(sn((float)i * 0.09f + turnof(30)) * (float)l->tape * 0.045f), V_ACC);   /* the tape, unsteady */
}
static void v_fx2(const loop_t *l, int on)                /* what the filters leave, and the echo */
{
    int i, j, c = l->cut * 28 / 100, h = l->locut * 28 / 100;
    for (i = 0; i < 28; i++) {
        int a = i <= c ? 40 : 40 - (i - c) * 7, b = i >= h ? 40 : 40 - (h - i) * 7;
        if (a < 2) a = 2;
        if (b < 2) b = 2;
        pb(1 + i, 60 - a, 1, a, i & 1 ? V_BODY : V_EDGE); pb(1 + i, 60 - a, 1, 2, V_ACC);
        pb(31 + i, 60 - b, 1, b, i & 1 ? V_BODY : V_EDGE); pb(31 + i, 60 - b, 1, 2, V_ACC);
    }
    for (i = 4; i >= 0; i--) {                            /* a crow, and the crows it leaves behind */
        int x = 70 + i * 4, y = 52 - i * 9;
        if (i && l->echo < i * 18 - 10) continue;
        for (j = 0; j < CH_; j++) { int k; for (k = 0; k < CW; k++) if (CROW[on && !i && (sc.t >> 2 & 1u) ? 1 : 0][j][k] != '.') dot(px, x - 7 + k, y - CH_ + j + 8, i ? (i & 1 ? V_BODY : V_EDGE) : CROW[0][j][k] == 'b' ? V_LAMP : CROW[0][j][k] == 'e' ? V_PALE : V_DARK); }
    }
    disc(105, 40, 0, 13, V_PALE); disc(105, 40, 12, 14, V_DARK);                                   /* and how long after */
    for (i = 0; i < 12; i++) ray(105, 40, (float)i / 12.0f, 10, 11, V_BODY);
    { static const uint8_t P[NTIME] = {4, 5, 8, 12}; ray(105, 40, on ? 0.75f + turnof(P[l->etime & 3] * 2u) : 0.75f, 0, 9, V_RED); }
    ray(105, 40, 0.92f, 0, 6, V_DARK); disc(105, 40, 0, 2, V_DARK);
}
static void fader(int col, int v, int lv, int c)          /* a slot, its cap, and a ladder of lights beside it */
{
    int X = col * 30, i, y = 54 - v * 34 / 100;
    pb(X + 1, 12, 28, 47, V_BODY); pb(X + 1, 12, 28, 1, V_DIM); pb(X + 1, 58, 28, 1, V_DARK);
    pb(X + 11, 17, 2, 39, V_DARK);
    for (i = 0; i < 6; i++) pb(X + 6, 19 + i * 7, 3, 1, V_DIM);
    pb(X + 7, y - 2, 10, 5, V_DARK); pb(X + 7, y - 2, 10, 4, V_PALE); pb(X + 7, y, 10, 1, c);
    for (i = 0; i < 12; i++) pb(X + 21, 53 - i * 3, 5, 2, i < lv ? (i > 9 ? V_RED : i > 7 ? V_LAMP : V_ACC) : V_DARK);
}
static int lights(float a) { int n = (int)(a * 16.0f); return n > 12 ? 12 : n; }
static void v_mix(const loop_t *l, int page)
{
    int i;
    pb(0, 8, SW, 53, V_EDGE); pb(0, 8, SW, 1, V_ACC);
    if (page == PG_ENV) { fader(0, l->low, lights(gr_meter(0) * 1.9f), V_ACC); fader(1, l->mid, lights(gr_meter(1) * 1.9f), V_ACC); fader(2, l->high, lights(gr_meter(2) * 3.5f), V_ACC);
                          fader(3, l->width, lights((float)l->width * 0.01f * gr_meter(1) * 3.0f), V_ACC); }
    else for (i = 0; i < 4; i++) fader(i, l->level[i], l->mute >> i & 1 ? 0 : lights(gr_meter(3 + i)), l->mute >> i & 1 ? V_RED : V_ACC);
}
static void v_amp(const loop_t *l)                        /* the shape a cut has, and the dust over it */
{
    int a = 2 + l->attack * 24 / 100, b = 32 + l->length * 24 / 100, r = b + 2 + l->release * 28 / 100, i;
    uint32_t h;
    pb(1, 14, 88, 46, V_EDGE); pb(1, 14, 88, 1, V_ACC);
    for (i = 0; i < 84; i++) {
        int y = i < a ? 38 * i / a : i < b ? 38 : i < r ? 38 * (r - i) * (r - i) / ((r - b) * (r - b)) : 0, w = (int)((float)y * 0.4f * fm_fabsf(sn((float)i * 0.045f + turnof(46))));
        if (y > 0) { pb(3 + i, 59 - y, 1, y, V_BODY); dot(px, 3 + i, 59 - y, V_PALE); pb(3 + i, 59 - y / 2 - w, 1, 2 * w + 1, V_ACC); }
    }
    ln(3 + a, 16, 3 + a, 59, V_ACC); ln(3 + b, 16, 3 + b, 59, V_ACC);
    pb(95, 22, 19, 39, V_DIM); pb(96, 23, 17, 37, V_DARK); pb(98, 17, 13, 5, V_ACC);                /* a jar of it */
    pb(96, 60 - l->level[L_DUST] * 36 / 100, 17, l->level[L_DUST] * 36 / 100, V_BODY);
    for (i = 0; i < l->level[L_DUST] / 2; i++) { h = (uint32_t)i * 2654435761u; h ^= h >> 14; dot(px, 96 + (int)(h % 17u), 24 + (int)((h / 19u + sc.t / (1u + (h >> 28 & 1u))) % 36u), V_PALE); }
}
static void v_lfo(const loop_t *l, int on)                /* four scopes */
{
    static const uint8_t P[NDIV] = {60, 30, 15, 10, 8};
    const int v[3] = {l->wow, l->flutter, l->trem};
    int i, k;
    float t = on ? (float)sc.t / 40.0f : 0.0f;
    t -= (float)(int)t;
    for (k = 0; k < 4; k++) {
        pb(k * 30 + 1, 14, 28, 36, V_BODY); pb(k * 30 + 2, 15, 26, 34, V_DARK); pb(k * 30 + 2, 32, 26, 1, V_EDGE); pb(k * 30 + 12, 52, 6, 9, V_BODY); pb(k * 30 + 6, 50, 18, 2, V_EDGE);
        for (i = 0; k < 3 && i < 26; i++) {
            float w = k == 0 ? sn((float)i / 26.0f + t) : k == 1 ? sn((float)i / 5.0f + t * 4.0f) : 0.0f;
            float a = (float)v[k] * 0.155f;
            if (k == 2) { int hh = (int)(13.0f * (1.0f - (float)v[k] * 0.005f * (1.0f + sn((float)i / 13.0f + t * 2.0f)))); pb(k * 30 + 2 + i, 32 - hh, 1, 2 * hh + 1, i & 1 ? V_ACC : V_BODY); continue; }
            dot(px, k * 30 + 2 + i, 32 + (int)(w * a), V_ACC);
        }
    }
    disc(105, 32, 0, 12, V_EDGE);                         /* and a lamp that beats with the tremolo */
    { float a = on ? turnof(P[l->trate % NDIV]) : 0.0f; disc(105, 32, 0, 3 + (int)(8.0f * (0.5f + 0.5f * sn(a + 0.25f))), V_LAMP); }
    for (i = 0; i < 1 << (l->trate > 3 ? 3 : l->trate); i++) pb(95 + i * 3, 46, 2, 2, V_ACC);
}
static void v_glo(const loop_t *l, int step)              /* a metronome, a lamp that swings, a lift, the bars */
{
    float a = step < 0 ? 0.0f : 0.055f * sn((float)(step % 8) / 8.0f + (float)(sc.t & 1u) * 0.03f);
    int i, y;
    for (i = 0; i < 38; i++) pb(15 - 4 - i / 5, 23 + i, 9 + i / 5 * 2, 1, i < 28 ? V_BODY : V_EDGE);
    ray(15, 56, 0.75f + a, 0, 38, V_PALE); y = 56 - 34 + (120 - l->bpm) * 24 / 70;
    { float r = (float)(56 - y); int X = (int)(15.0f + sn(0.75f + a + 1.25f) * r + 0.5f), Y = (int)(56.0f + sn(0.75f + a + 1.0f) * r + 0.5f); pb(X - 2, Y - 1, 5, 3, V_ACC); }
    a = step < 0 ? 0.0f : 0.0035f * (float)(l->swing - 50 + 2) * ((step & 1) ? 1.0f : -1.0f);
    ray(45, 6, 0.25f + a, 0, 30, V_DARK);
    { int X = (int)(45.0f + sn(0.25f + a + 1.25f) * 31.0f), Y = (int)(6.0f + sn(0.25f + a + 1.0f) * 31.0f); for (i = 0; i < 6; i++) pb(X - i, Y + i, 2 * i + 1, 1, V_ACC); pb(X - 2, Y + 6, 5, 2, V_LAMP);
      for (i = 0; i < 14; i++) for (y = -i / 2 - 3; y <= i / 2 + 3; y++) if ((i + y + 64) % 2 == 0) dot(px, X + y, Y + 9 + i, V_LAMP); }
    pb(64, 6, 23, 55, V_BODY); pb(66, 8, 19, 51, V_DARK);                                           /* the lift: the pitch */
    for (i = 0; i < 5; i++) pb(66, 10 + i * 12, 3, 1, i == 2 ? V_PALE : V_DIM);
    y = 52 - l->pitch * 2; if (y < 8) y = 8; if (y > 52) y = 52;
    ln(75, 8, 75, y, V_DIM); pb(70, y, 12, 8, V_ACC); pb(72, y + 2, 3, 5, V_LAMP); pb(77, y + 2, 3, 5, V_LAMP);
    for (i = 0; i < 4; i++) { int f = i < l->bars, w = step >= 0 && step / 16 == i; pb(94, 50 - i * 13, 22, 11, f ? (w ? V_PALE : V_ACC) : V_BODY); pb(94, 60 - i * 13, 22, 1, V_DARK); }
}
static int wave_of(int rec, int i) { i = (i % 112 + 112) % 112; return REC[rec].wave[i / 2] >> (i & 1) * 4 & 15; }
static void v_seq(const loop_t *l, int step, int cur_, int edit)      /* every slot with the piece of the record it plays */
{
    int i, j, n = l->bars * 8, base = n > 16 && ((edit ? cur_ : step < 0 ? 0 : step / 2) & 16) ? 16 : 0;
    for (i = 0; i < 16; i++) {
        int x = 1 + i % 8 * 15, y = 9 + i / 8 * 27, s = base + i, c, m, now = step >= 0 && step / 2 == s;
        if (s >= n) { pb(x, y, 14, 24, V_LINE); continue; }
        c = gr_slot(l, s); m = c >> 4 & 3;
        pb(x, y, 14, 24, m == PL_OFF ? V_EDGE : V_DARK);
        if (now) { pb(x, y, 14, 1, V_PALE); pb(x, y + 23, 14, 1, V_PALE); }
        if (m == PL_OFF) { pb(x + 5, y + 11, 4, 1, V_DIM); }
        else for (j = 0; j < 14; j++) {
            int r = c >> 6 > 1 ? 4 : (c >> 6) + 1, u = j * r % 14, h = wave_of(l->rec, (c & 15) * 7 + (m == PL_REV ? 13 - u : u) / 2) * 9 / 15;
            pb(x + j, y + 12 - h, 1, 2 * h + 1, m == PL_REV ? V_RED : now ? V_PALE : m == PL_ON ? V_DIM : V_ACC);
        }
        if (edit && s == cur_) { pb(x - 1, y - 2, 16, 1, V_LAMP); pb(x - 1, y + 25, 16, 1, V_LAMP); pb(x - 1, y - 2, 1, 28, V_LAMP); pb(x + 14, y - 2, 1, 28, V_LAMP); }
    }
}
static void v_take(const loop_t *l, int step)            /* sixteen pads, each with its chop; the tape of the take runs under them */
{
    int i, j, n = l->bars * 8, now = step < 0 ? -1 : step / 2, c = now < 0 ? PL_OFF << 4 : gr_slot(l, now), p = gr_pad();
    if (p < 0 && (c >> 4 & 3) != PL_OFF) p = (c & 15) | ((c >> 4 & 3) == PL_REV) << 4;
    pb(1, 3, 118, 48, V_EDGE); pb(1, 3, 118, 1, V_DIM);
    for (i = 0; i < 16; i++) {
        int x = 4 + i % 8 * 14 + (i % 8 > 3 ? 2 : 0), y = 7 + i / 8 * 22, on = (p & 15) == i && p >= 0;
        pb(x, y, 12, 19, V_DARK); pb(x, y, 12, 17, on ? (p >> 4 ? V_RED : V_ACC) : V_BODY); pb(x, y, 12, 1, on ? V_PALE : V_DIM);
        for (j = 0; j < 10; j++) { int h = wave_of(l->rec, i * 7 + j * 7 / 10) * 6 / 15; pb(x + 1 + j, y + 9 - h, 1, 2 * h + 1, on ? V_PALE : V_DARK); }
    }
    for (i = 0; i < n; i++) {                             /* the take */
        int w = n > 16 ? 3 : n > 8 ? 6 : 12, x = 8 + i * (w + (n > 16 ? 0 : 1)), k = gr_slot(l, i), m = k >> 4 & 3;
        pb(x, 54, n > 16 ? 2 : w, 6, i == now ? V_PALE : m == PL_OFF ? V_EDGE : m == PL_ON ? V_DIM : m == PL_REV ? V_RED : V_ACC);
    }
}
static void v_edit(const loop_t *l, int step)             /* the whole record, where it starts, where the needle is */
{
    int i, at = step >= 0 ? gr_slot(l, step / 2) & 15 : -1;
    pb(2, 12, 116, 47, V_EDGE); pb(4, 14, 112, 43, V_DARK);
    for (i = 0; i < 112; i++) {
        int h = wave_of(l->rec, i) * 19 / 15, s = i / 7;
        pb(4 + i, 35 - h, 1, 2 * h + 1, s == at ? V_PALE : s < l->start ? V_BODY : V_ACC);
        if (i % 7 == 0) { dot(px, 4 + i, 14, V_DIM); dot(px, 4 + i, 56, V_DIM); if (i % 28 == 0) ln(4 + i, 15, 4 + i, 17, V_DIM); }
    }
    for (i = 0; i < 4; i++) { int x = 7 + REC[l->rec].stab[i] * 7; pb(x - 1, 53, 3, 1, V_LAMP); dot(px, x, 52, V_LAMP); }          /* its strong places */
    i = 4 + l->start * 7; ln(i, 12, i, 58, V_RED); pb(i, 12, 5, 3, V_RED); dot(px, i + 5, 13, V_RED);
    if (l->flip != 12) for (i = 0; i < 4; i++) pb(92 + i * 6, 62 + ((i & 1) ? (12 - l->flip) / 4 : 0) + 2, 5, 2, i & 1 ? V_LAMP : V_ACC);
}
static void v_save(const loop_t *slots, const uint8_t *used, int sel)  /* a crate: a sleeve for each place */
{
    static const uint8_t COL[8] = {V_ACC, V_LAMP, V_PALE, V_DIM, V_RED, V_ACC, V_BODY, V_PALE};
    int i;
    pb(1, 7, 118, 55, V_DARK); pb(1, 7, 118, 1, V_DIM);
    for (i = 0; i < 32; i++) {
        int x = 5 + i % 8 * 14 + (i % 8 > 3 ? 1 : 0), y = 10 + i / 8 * 13, f = used[i / 8] >> i % 8 & 1, r = slots[i].rec;
        pb(x, y, 11, 10, f ? COL[r % 8] : V_EDGE);
        if (f) { int c = COL[(r / 8 + r + 3) % 8]; if (c == COL[r % 8]) c = V_DARK;
                 if (r % 3 == 0) disc(x + 5, y + 5, 0, 4, c); else if (r % 3 == 1) { pb(x + 2, y + 2, 7, 2, c); pb(x + 2, y + 6, 5, 2, c); } else { int j; for (j = 0; j < 9; j++) pb(x + j, y + 9 - j, 3, 1, c); } }
        if (i == sel) { pb(x - 1, y - 1, 13, 1, V_PALE); pb(x - 1, y + 10, 13, 1, V_PALE); pb(x - 1, y - 1, 1, 12, V_PALE); pb(x + 11, y - 1, 1, 12, V_PALE); if (sc.t >> 2 & 1u) pb(x + 4, y - 3, 3, 1, V_LAMP); }
    }
}
static void view_draw(int page, const loop_t *l, int step, int cur_, const loop_t *slots, const uint8_t *used, int sel)
{
    int on = step >= 0;
    sc.t++;
    wall(page);
    switch (page) {
    case PG_FX: v_fx(l, on); break;
    case PG_FX2: v_fx2(l, on); break;
    case PG_ENV: case PG_MIX: v_mix(l, page); break;
    case PG_AMP: v_amp(l); break;
    case PG_LFO: v_lfo(l, on); break;
    case PG_GLO: v_glo(l, step); break;
    case PG_TAKE: v_take(l, step); break;
    case PG_SEQ: v_seq(l, step, cur_, 1); break;
    case PG_CHOP: v_seq(l, step, cur_, 0); break;
    case PG_EDIT: v_edit(l, step); break;
    default: v_save(slots, used, sel); break;
    }
    px_show();
}
