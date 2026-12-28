/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1's picture: an old tree before the moon, another for each record, and four crows on it, one a layer. A crow
 * caws when its layer plays, flies off when it is muted and has a red eye when it is locked. 120 x 71 fat pixels. */
#include "pixfont.h"
#define SW 120
#define SH 71
enum { K_SKY0, K_SKY1, K_SKY2, K_SKY3, K_FAR, K_NEAR, K_INK, K_WIN, K_MOON, K_MOON2, K_BARK, K_BARKLIT, K_CROW, K_RIM,
       K_EYE, K_SNOW, K_LEAF, NK,
       V_BG = NK, V_LINE, V_DARK, V_BODY, V_EDGE, V_PALE, V_ACC, V_DIM, V_RED, V_LAMP, NPAL };   /* the V_ are the pages' */
#define BONE RGB(232, 222, 190)
#define ASH RGB(132, 124, 116)
#define SOOT RGB(33, 27, 34)
#define PLATE RGB(60, 49, 58)
#define RUST RGB(206, 74, 40)
#define BLOOD RGB(196, 34, 30)
static const uint16_t SPAL[NSTYLE][NK] = {
    {RGB(38, 30, 74), RGB(92, 52, 100), RGB(178, 84, 92), RGB(244, 156, 92), RGB(104, 62, 92), RGB(58, 38, 64), RGB(34, 24, 42),
     RGB(255, 208, 110), RGB(255, 238, 196), RGB(230, 190, 146), RGB(52, 32, 38), RGB(158, 96, 74), RGB(20, 18, 28),
     RGB(140, 120, 168), RGB(238, 226, 190), RGB(232, 210, 196), RGB(226, 110, 52)},
    {RGB(38, 58, 84), RGB(80, 108, 126), RGB(148, 164, 152), RGB(232, 208, 146), RGB(88, 106, 112), RGB(52, 64, 76), RGB(32, 38, 48),
     RGB(255, 204, 104), RGB(255, 248, 216), RGB(214, 208, 168), RGB(54, 40, 38), RGB(148, 112, 84), RGB(20, 22, 30),
     RGB(118, 138, 164), RGB(238, 226, 190), RGB(238, 244, 240), RGB(214, 128, 50)},
    {RGB(74, 56, 48), RGB(142, 98, 58), RGB(212, 156, 74), RGB(250, 212, 122), RGB(140, 104, 62), RGB(78, 58, 42), RGB(44, 34, 28),
     RGB(255, 226, 130), RGB(255, 246, 206), RGB(238, 206, 142), RGB(58, 38, 26), RGB(164, 114, 66), RGB(26, 22, 22),
     RGB(150, 134, 108), RGB(238, 226, 190), RGB(244, 226, 180), RGB(200, 82, 40)},
    {RGB(62, 22, 34), RGB(126, 34, 44), RGB(196, 60, 48), RGB(246, 128, 68), RGB(122, 40, 46), RGB(68, 26, 34), RGB(38, 16, 24),
     RGB(255, 186, 88), RGB(255, 230, 198), RGB(230, 170, 140), RGB(48, 22, 24), RGB(162, 72, 54), RGB(22, 14, 20),
     RGB(168, 112, 118), RGB(238, 226, 190), RGB(236, 194, 180), RGB(240, 176, 60)}};
/* facing left: k crow, h wing, e eye, b beak, l leg */
#define CW 15
#define CH_ 10
static const char *const CROW[3][CH_] = {
    {"...kkkk........", "..kkekkk.......", "bbbkkkkk.......", "...kkkkkkk.....", "...kkkhhhkkk...", "....kkkhhhkkkk.",
     "....kkkkkkkkkkk", ".....kkkkk...kk", "......l.l......", "......l.l......"},
    {"b..kkkk........", ".bkkekkk.......", "..bkkkkk.......", "bb.kkkkkkk.....", "...kkkhhhkkk...", "....kkkhhhkkkk.",
     "....kkkkkkkkkkk", ".....kkkkk...kk", "......l.l......", "......l.l......"},
    {".........kkk...", "...kkkk.khhkk..", "..kkekkkkhhkk..", "bbbkkkkkkhhkk..", "...kkkkkkhhk...", "....kkkkkkkkkk.",
     "....kkkkkkkkkkk", ".....kkkkk...kk", "......l.l......", "......l.l......"}};

#define NSEG 400
#define NWIN 48
typedef struct { uint8_t x0, y0, x1, y1, th; } seg_t;
PLAT_POOL static uint8_t bg[SH][SW], px[SH][SW];
static struct {
    seg_t seg[NSEG];
    int nseg, grown;
    uint8_t win[NWIN][2], nwin;
    uint8_t perch[NTRK][2], fly[NTRK], caw[NTRK], flap[NTRK];   /* fly: 0 on its branch .. 30 gone */
    uint32_t seed, t;
    int style;
} sc;

static inline void dot(uint8_t (*b)[SW], int x, int y, int c) { if ((uint32_t)x < SW && (uint32_t)y < SH) b[y][x] = (uint8_t)c; }
static void box(int x, int y, int w, int h, int c)
{
    int i, j;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++) dot(bg, i, j, c);
}
static void window(int x, int y)
{
    if (sc.nwin < NWIN && x >= 0 && x < SW && y < SH) { sc.win[sc.nwin][0] = (uint8_t)x; sc.win[sc.nwin++][1] = (uint8_t)y; }
}

static void sky(int st)                  /* what does not move: sky, moon, the town, the ground */
{
    static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    uint32_t r = 77u + (uint32_t)st * 991u;
    int x, y, i;
    for (y = 0; y < SH; y++)
        for (x = 0; x < SW; x++) {
            int v = y * 48 / 58, k = v / 16;
            if (v % 16 > BAYER[y & 3][x & 3]) k++;
            bg[y][x] = (uint8_t)(k > 3 ? 3 : k);
        }
    for (i = 0; i < 14; i++) dot(bg, (int)rn(&r, SW), (int)rn(&r, 18), K_MOON2);
    for (y = -18; y <= 18; y++)
        for (x = -18; x <= 18; x++) {
            int d = x * x + y * y, crater = (x + 6) * (x + 6) + (y + 5) * (y + 5) < 17 || (x - 6) * (x - 6) + (y - 3) * (y - 3) < 26
                || (x + 4) * (x + 4) + (y - 9) * (y - 9) < 9;
            if (d < 17 * 17)
                dot(bg, 61 + x, 27 + y, crater || (x + y > 13 && ((x ^ y) & 1)) || x + y > 19 ? K_MOON2 : K_MOON);
            else if (d < 19 * 19 && ((x ^ y) & 1))
                dot(bg, 61 + x, 27 + y, K_SKY3);
        }
    sc.nwin = 0;
    for (x = -3; x < SW;) {                               /* the far row, then the near one */
        int w = 6 + (int)rn(&r, 9), h = 6 + (int)rn(&r, st == ST_LOOP ? 5 : 15);
        box(x, 60 - h, w, h + 11, K_FAR);
        x += w + (int)rn(&r, 3);
    }
    for (x = -2; x < SW;) {
        int w = 11 + (int)rn(&r, 11), h = 3 + (int)rn(&r, st == ST_LOOP ? 5 : 13), a, b, top = 62 - h;
        box(x, top, w, h + 9, K_NEAR);
        if (st == ST_BUFFALO && w > 15) {                 /* grain silos, and a stack */
            for (a = 0; a < 3; a++) { box(x + 1 + a * 5, top - 6, 4, 7, K_NEAR); dot(bg, x + 2 + a * 5, top - 7, K_NEAR); dot(bg, x + 3 + a * 5, top - 7, K_NEAR); }
        } else if (st == ST_QUEENS && w > 15) {           /* a water tower */
            box(x + 4, top - 8, 7, 5, K_NEAR); box(x + 6, top - 10, 3, 2, K_NEAR); box(x + 4, top - 3, 1, 3, K_NEAR); box(x + 10, top - 3, 1, 3, K_NEAR);
        } else if (st == ST_BRUTAL && w > 15) {           /* a crane */
            box(x + 5, top - 13, 2, 13, K_NEAR); box(x - 3, top - 13, 19, 1, K_NEAR); box(x + 14, top - 12, 1, 5, K_NEAR);
        } else if (st == ST_LOOP) {                       /* a telegraph pole */
            box(x + 6, top - 13, 1, 13, K_NEAR); box(x + 3, top - 11, 7, 1, K_NEAR);
        }
        for (b = top + 2; b < 63; b += 3)
            for (a = x + 2; a < x + w - 2; a += 3)
                if (rn(&r, 100) < 42) window(a, b);
        x += w + 1 + (int)rn(&r, 3);
    }
    box(0, 65, SW, 1, K_FAR);                             /* the roof's edge, the street lights, their wires */
    box(0, 66, SW, SH - 66, K_INK);
    for (x = 3; x < SW; x += 7) dot(bg, x, 68, K_NEAR);
    for (i = 0; i < 2; i++) {
        int X = i ? 106 : 12, d = i ? -1 : 1;
        box(X, 45, 1, 21, K_INK); box(X - 1, 63, 3, 3, K_INK);
        box(i ? X - 5 : X, 44, 6, 1, K_INK); box(i ? X - 6 : X + 4, 45, 3, 1, K_WIN);
        for (y = 47; y < 65; y++)                         /* the light it throws */
            for (x = -(y - 44) / 3; x <= (y - 44) / 3; x++)
                if (!(x & 1) && ((y + (x >> 1)) & 1)) dot(bg, X + d * 5 + x, y, K_WIN);
    }
    for (x = 0; x < SW; x++) {
        int u = (x + 48) % 94, w = u * (94 - u) / 370;
        dot(bg, x, 44 - 3 + w, K_INK);
    }
}

static void seg(float x0, float y0, float x1, float y1, float th)
{
    seg_t *g = &sc.seg[sc.nseg];
    if (sc.nseg >= NSEG) return;
    g->x0 = (uint8_t)fm_clampf(x0, 1, SW - 2); g->y0 = (uint8_t)fm_clampf(y0, 1, SH - 1);
    g->x1 = (uint8_t)fm_clampf(x1, 1, SW - 2); g->y1 = (uint8_t)fm_clampf(y1, 1, SH - 1);
    g->th = (uint8_t)fm_clampf(th, 1, 9);
    sc.nseg++;
}
static float jit(uint32_t *s, float a) { return ((float)rn(s, 201) / 100.0f - 1.0f) * a; }
static void twig(uint32_t *s, float x, float y, float ang, float len, int depth)
{
    int i;
    for (i = 0; i < 2 && len > 2.0f; i++) {
        float nx, ny;
        ang += jit(s, 0.09f);
        nx = x + sn(ang + 1.25f) * len;                   /* cosine; angles in turns */
        ny = y - sn(ang + 1.0f) * len;
        seg(x, y, nx, ny, 1);
        if (!depth && pct(s, 60)) seg(nx, ny, nx + 1.0f, ny, 9);                 /* a leaf that held on */
        if (depth && pct(s, 75)) twig(s, nx, ny, ang + (pct(s, 50) ? 0.11f : -0.11f), len * 0.7f, depth - 1);
        x = nx; y = ny; len *= 0.8f;
    }
}
static void tree(uint32_t seed)
{
    static const uint8_t PX[NTRK] = {22, 43, 79, 99}, PY[NTRK] = {34, 17, 19, 36}, FY[NTRK] = {53, 45, 43, 50};
    uint32_t s = seed ^ 0xA5A5F00Du;
    float x = 60.0f, y = 70.0f, tx[8], lean = jit(&s, 5.0f);
    int i, k;
    sc.nseg = sc.grown = 0;
    for (i = 0; i < 7; i++) {                             /* the trunk, seven crooked pieces up to y 42 */
        float nx = 60.0f + lean * (float)(i + 1) / 7.0f + jit(&s, 1.6f), ny = y - 4.0f;
        tx[i] = x;
        seg(x, y, nx, ny, 6.6f - (float)i * 0.6f);
        x = nx; y = ny;
    }
    tx[7] = x;
    for (k = 0; k < 4; k++) {                             /* roots */
        float d = k & 1 ? 1.0f : -1.0f, l = 4.0f + (float)rn(&s, 6);
        seg(60.0f + d, 66.0f, 60.0f + d * l, 69.0f + (float)(k / 2), 2);
    }
    for (k = 0; k < NTRK; k++) {                          /* a bough to each perch */
        float ex = (float)PX[k] + jit(&s, 4.0f), ey = (float)PY[k] + jit(&s, 4.0f);
        float sy = (float)FY[k], sx = tx[(int)((70.0f - sy) / 4.0f)], mx, my, lx = sx, ly = sy;
        mx = (sx + ex) * 0.5f + jit(&s, 5.0f);
        my = (sy + ey) * 0.5f + 4.0f + jit(&s, 5.0f);
        for (i = 1; i <= 6; i++) {
            float t = (float)i / 6.0f, u = 1.0f - t;
            float nx = u * u * sx + 2.0f * u * t * mx + t * t * ex + (i < 6 ? jit(&s, 1.3f) : 0.0f);
            float ny = u * u * sy + 2.0f * u * t * my + t * t * ey + (i < 6 ? jit(&s, 1.3f) : 0.0f);
            seg(lx, ly, nx, ny, 3.9f - (float)i * 0.5f);
            if (i > 1 && i < 6)
                twig(&s, nx, ny, (ex < 60.0f ? 0.38f : 0.12f) + jit(&s, 0.16f), 5.0f + (float)rn(&s, 4), 1);
            lx = nx; ly = ny;
        }
        seg(ex - 4.0f, ey, ex + 4.0f, ey, 1);
        twig(&s, ex + (ex < 60.0f ? -4.0f : 4.0f), ey, ex < 60.0f ? 0.46f : 0.04f, 5.0f, 1);
        sc.perch[k][0] = (uint8_t)ex;
        sc.perch[k][1] = (uint8_t)ey;
    }
    for (k = 0; k < 3; k++)                               /* the broken crown */
        twig(&s, tx[7], 42.0f, 0.25f + (float)(k - 1) * 0.07f, 6.0f + (float)rn(&s, 4), 1);
}
static void grow(int n)                  /* the next pieces of the tree, into bg */
{
    for (; n > 0 && sc.grown < sc.nseg; n--) {
        const seg_t *g = &sc.seg[sc.grown++];
        int dx = g->x1 - g->x0, dy = g->y1 - g->y0, m = dx < 0 ? -dx : dx, i, j;
        if ((dy < 0 ? -dy : dy) > m) m = dy < 0 ? -dy : dy;
        if (g->th == 9) { dot(bg, g->x0, g->y0, K_LEAF); dot(bg, g->x1, g->y1 + 1, K_LEAF); continue; }
        for (i = 0; i <= m; i++) {
            int x = g->x0 + (m ? (dx * i + (dx > 0 ? m / 2 : -m / 2)) / m : 0), y = g->y0 + (m ? (dy * i + (dy > 0 ? m / 2 : -m / 2)) / m : 0);
            int flat = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy);
            for (j = 0; j < g->th; j++) {                 /* lit on the side the moon is */
                int o = j - g->th / 2;
                dot(bg, flat ? x : x + o, flat ? y + o : y, g->th > 2 && j == 0 && ((x + y) % 5) ? K_BARKLIT : K_BARK);
            }
        }
    }
}

static void crow(int x, int y, int pose, int right, int eye, int legs)   /* its feet at x, y */
{
    int i, j;
    for (j = 0; j < CH_; j++)
        for (i = 0; i < CW; i++) {
            char c = CROW[pose][j][i];
            int k, at = right ? x + 7 - i : x - 7 + i;
            if (c == '.' || (c == 'l' && !legs)) continue;
            k = c == 'e' ? eye : c == 'b' ? K_WIN : c == 'h' ? K_RIM : c == 'l' ? K_BARKLIT
                : j == 0 || CROW[pose][j - 1][i] == '.' ? K_RIM : K_CROW;
            dot(px, at, y - CH_ + j, k);
        }
}

static void scene_event(int lay) { if (lay < NTRK) sc.flap[lay] = 8; }
static void scene_step(int step)         /* a step began: the crows whose layers play */
{
    int t;
    for (t = 0; t < NTRK; t++)
        if (gr_note_at(t, step)) { sc.caw[t] = 4; if (t == L_STAB) sc.flap[t] = 4; }
}

static uint16_t pal16[NPAL];
static void px_show(void)                /* the fat pixels, into the canvas (240 x 142) */
{
    int x, y;
    cv_begin(240, 142, C_BLACK);
    for (y = 0; y < SH; y++) {
        uint16_t *d = cv_px + (uint32_t)y * 480u;
        for (x = 0; x < SW; x++) d[2 * x] = d[2 * x + 1] = d[2 * x + 240] = d[2 * x + 241] = pal16[px[y][x] < NPAL ? px[y][x] : 0];
    }
}
/* the frame, into the canvas (240 x 142) */
static void scene_draw(const loop_t *l, int sel, int step, int part)
{
    uint32_t i, r, n;
    int y, x, k;
    if (sc.seed != l->gseed || sc.style != l->style || !sc.nseg) {
        sc.seed = l->gseed;
        sc.style = l->style;
        sky(sc.style);
        tree(sc.seed);
    }
    sc.t++;
    grow(sc.nseg / 12 + 1);
    for (i = 0; i < NK; i++) pal16[i] = swap16(SPAL[sc.style][i]);
    pal16[V_RED] = swap16(RGB(255, 40, 30));
    if (part >= 0) { pal16[K_MOON] = swap16(BLOOD); pal16[K_MOON2] = swap16(RGB(130, 18, 22)); }   /* the SP mode: a blood moon */
    memcpy(px, bg, sizeof px);
    for (i = 0; i < sc.nwin; i++) {                       /* windows, some change with the bar */
        r = i * 2654435761u + (i % 5u == 0 && step >= 0 ? (uint32_t)(step / 8) * 40503u : 0u);
        r ^= r >> 13;
        if (r % 5u < 3u && bg[sc.win[i][1]][sc.win[i][0]] == K_NEAR) dot(px, sc.win[i][0], sc.win[i][1], K_WIN);
    }
    for (k = 0; k < NTRK; k++) {
        int off = part > 0 ? part - 1 != k : l->mute >> k & 1, right = k < 2, px_ = sc.perch[k][0], py = sc.perch[k][1];
        if (sc.grown < sc.nseg && sc.fly[k] < 14) sc.fly[k] = 14;                 /* a new tree: they come back to it */
        else if (off && sc.fly[k] < 30) sc.fly[k]++;
        else if (!off && sc.fly[k]) sc.fly[k]--;
        if (sc.fly[k] < 30) {
            int f = sc.fly[k], pose = f ? (sc.t >> 1 & 1u ? 2 : 0) : sc.flap[k] ? 2 : sc.caw[k] ? 1 : 0;
            crow(px_ + (right ? -f : f) * 2, py - f * 3 / 2, pose, f ? !right : right,
                 l->lock >> k & 1 ? V_RED : K_EYE, !f);
        }
        if (sc.caw[k] && !sc.fly[k])                      /* the caw, three marks before the beak */
            for (x = 0; x < 3; x++) dot(px, px_ + (right ? 1 : -1) * (10 + (4 - sc.caw[k])), py - 10 + x * 2 - (x == 1 ? 0 : 0), K_WIN);
        if (k == sel) {                                   /* the chosen one */
            y = py - 16 - (int)(sc.t >> 2 & 1u);
            for (x = -2; x <= 2; x++) dot(px, px_ + x, y, K_SNOW);
            for (x = -1; x <= 1; x++) dot(px, px_ + x, y + 1, K_SNOW);
            dot(px, px_, y + 2, K_SNOW);
        }
        if (sc.caw[k]) sc.caw[k]--;
        if (sc.flap[k]) sc.flap[k]--;
    }
    n = (part > 0 && part - 1 != L_DUST) || l->mute >> L_DUST & 1 ? 0u : (uint32_t)l->level[L_DUST] * 60u / 100u;
    for (i = 0; i < n; i++) {                             /* ash or snow, as much as DUST */
        r = i * 2246822519u;
        r ^= r >> 15;
        y = (int)((r % SH + sc.t * (1u + (i & 1u)) / 2u) % SH);
        x = (int)((r / 97u % SW + sc.t / (3u + (i & 3u)) + (sc.t + i * 7u) / 16u % 2u) % SW);
        dot(px, x, y, K_SNOW);
    }
    px_show();
}

/* ------------------------------------------------------------------ text --- */
static int32_t ptext(int32_t x, int32_t y, int big, int k, const char *s, uint16_t c)   /* k: each pixel k x k */
{
    int i, j, w = big ? 8 : 6, h = big ? 16 : 12;
    for (; *s; s++, x += w * k) {
        int g = *s >= 'a' && *s <= 'z' ? *s - 32 : *s;
        const uint8_t *b = g < 32 || g > 95 ? 0 : big ? PF_B[g - 32] : PF_S[g - 32];
        for (j = 0; b && j < h; j++)
            for (i = 0; i < w; i++)
                if (b[j] << i & 0x80) cv_rect(x + i * k, y + j * k, k, k, c);
    }
    return x;
}
static int32_t pwidth(int big, int k, const char *s) { int32_t n = 0; while (*s++) n++; return n * (big ? 8 : 6) * k; }
static void pshadow(int32_t x, int32_t y, int big, int k, const char *s, uint16_t c)
{
    ptext(x + k, y + k, big, k, s, C_BLACK);
    ptext(x - k, y, big, k, s, C_BLACK);
    ptext(x, y, big, k, s, c);
}

/* the start: the crow before the moon, the name dripping */
void app_splash(void)
{
    static const uint8_t G[6][7] = {{14, 17, 16, 23, 17, 17, 14}, {30, 17, 17, 30, 20, 18, 17}, {31, 4, 4, 4, 4, 4, 31},
                                    {17, 27, 21, 21, 17, 17, 17}, {31, 16, 16, 30, 16, 16, 31}, {17, 17, 10, 4, 4, 4, 4}};
    static const uint8_t DRIP[30] = {0, 3, 1, 0, 5, 2, 0, 0, 1, 4, 1, 0, 6, 0, 2, 3, 0, 0, 0, 2, 4, 1, 0, 0, 2, 0, 0, 5, 0, 0};
    int i, j, k;
    lcd_fill(0, 0, 240, 240, SOOT);
    cv_begin(240, 130, SOOT);
    for (j = -10; j <= 10; j++)
        for (i = -10; i <= 10; i++)
            if (i * i + j * j < 104) cv_rect(117 + i * 6, 63 + j * 6, 6, 6, i + j > 8 || (i + 4) * (i + 4) + (j + 4) * (j + 4) < 6 ? RGB(176, 160, 120) : BONE);
    for (j = 0; j < CH_; j++)
        for (i = 0; i < CW; i++) {
            char c = CROW[0][j][i];
            if (c != '.') cv_rect(75 + i * 6, 58 + j * 6, 6, 6, c == 'e' ? BLOOD : c == 'b' ? RUST : c == 'h' ? RGB(62, 58, 74) : RGB(10, 9, 12));
        }
    cv_blit(0, 8);
    cv_begin(240, 90, SOOT);
    for (k = 0; k < 6; k++)
        for (j = 0; j < 7; j++)
            for (i = 0; i < 5; i++)
                if (G[k][j] >> (4 - i) & 1) {
                    cv_rect(12 + (k * 6 + i) * 6, 4 + j * 6, 6, 6, j > 4 ? BLOOD : RUST);
                    if (j == 6) cv_rect(14 + (k * 6 + i) * 6, 46, 2, DRIP[k * 5 + i] * 4, BLOOD);
                }
    ptext(120 - pwidth(0, 1, "LOOPS FOR THE SAMPLER") / 2, 74, 0, 1, "LOOPS FOR THE SAMPLER", ASH);
    cv_blit(0, 146);
}
