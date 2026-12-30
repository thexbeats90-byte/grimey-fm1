/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1's panel and screen, on fm1-base (part of its unity build, after gfx.c and announce.c). See docs/MANUAL.md. */
#define GR_BIG PLAT_POOL
#include "engine.c"
#include "scene.c"
#include "views.c"

#define SET_MAGIC 0x47524D41u            /* "GRMA" */
#define NSLOT 32                         /* two banks of 16 */
#define NHIST 16
typedef struct {
    uint32_t magic;
    int8_t octave;
    uint8_t lay, used[NSLOT / 8];                /* the slots written: a bit each */
    loop_t now, slot[NSLOT];
} settings_t;
static settings_t set;

static const char *const LAY[NLAY] = {"LOOP", "GHOST", "LEAD", "STAB", "DUST"};
static const char *const STYLE[NSTYLE] = {"QUEENS", "BUFFALO", "LOOP", "BRUTAL"};
static const char *const GHOST[NGHOST] = {"REVERSE", "OCTAVE", "FREEZE", "ECHO"}, *const STAB[4] = {"STAB 1", "STAB 2", "STAB 3", "STAB 4"};
static const char *const DUST[NDUST] = {"VINYL", "TAPE", "RAIN"};
static const char *const PARTS[NLAY + 1] = {"FULL", "LOOP", "GHOST", "LEAD", "STAB", "DUST"};

static const char *const PAGE[NPAGE] = {"HOME", "FX", "FX 2", "MIXER", "LAYERS", "SHAPE", "LFO", "GLOBAL", "TAKE", "SEQ", "CHOP", "EDIT", "SAVE"};
static const char *const KN[NPAGE][4] = {{"PITCH", "CHOP", "CUT", "BPM"}, {"VINYL", "REVERB", "DISTORT", "CASSETTE"}, {"CUT", "LOW CUT", "ECHO", "TIME"},
    {"LOW", "MID", "HIGH", "WIDTH"}, {"LOOP", "GHOST", "LEAD", "STAB"}, {"ATTACK", "LENGTH", "RELEASE", "DUST"}, {"WOW", "FLUTTER", "TREMOLO", "RATE"},
    {"BPM", "SWING", "PITCH", "BARS"}, {"RECORD", "PATTERN", "KEYS", "SWING"}, {"STEP", "SLICE", "PLAY", "REPEAT"}, {"CHOP", "REPEAT", "REVERSE", "HOLES"},
    {"START", "TUNE", "FLIP", "LOCK"}, {"SLOT", "LOAD", "SAVE", "ERASE"}};

static struct {
    char msg[2][24];
    uint32_t msg_until, keys, btn;
    uint8_t note[NKEYS], nlay[NKEYS];    /* what each held key started */
    uint8_t page, redraw, push, dirty;   /* push: 1 hand the loop to the engine, 2 from its start */
    uint8_t step;                        /* the slot the SEQ page edits */
    uint8_t slot, erase;                 /* the place chosen on the SAVE page; how far its eraser is turned */
    uint8_t rec, wait, at;                   /* the TAKE page: recording; the slot last written */
    int8_t rkey;                         /* the key whose chop is being written, -1 none */
    uint32_t act;                        /* no loading or saving again before then: one turn is one */
    uint8_t combo;                       /* HOME or SAVE was used with another key: its release does nothing */
    loop_t hist[NHIST];
    uint32_t hn, hat;                    /* loops kept, and the one shown */
} ui;

static void cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void num(char *d, int32_t v)      /* appended, 0..999 */
{
    char t[4];
    int i = 0;
    while (*d) d++;
    v = clamp(v, 0, 999);
    if (v >= 100) t[i++] = (char)('0' + v / 100);
    if (v >= 10) t[i++] = (char)('0' + v / 10 % 10);
    t[i++] = (char)('0' + v % 10);
    t[i] = 0;
    cat(d, t);
}

void app_say(const char *a, const char *b)
{
    char t[48] = "";
    int i;
    for (i = 0; i < 23 && a[i]; i++) ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23 && b[i]; i++) ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1200u;
    ui.redraw = 1;
    if (ann_on()) {
        cat(t, ui.msg[0]);
        if (b[0]) { cat(t, " "); cat(t, ui.msg[1]); }
        ann_say(t, 0, ANN_NOW);
    }
}

/* ----------------------------------------------------------------- audio --- */
static void midi_in(void)                /* audio interrupt */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = pkt >> 8 & 0xF0u, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu;
        if (st == 0x90u && d2) gr_live_irq(set.lay, (int)d1, (int)d2);
        else if (st == 0x80u || st == 0x90u) gr_live_irq(set.lay, (int)d1, 0);
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float b[2u * APP_BLOCK], g;
    float want = (float)master_q12 / 4096.0f * 8300000.0f;
    uint32_t i;
    midi_in();
    gr_render(b, n);
    for (i = 0; i < n; i++) {
        g += (want - g) * 0.004f;
        lr[2 * i] = (int32_t)(b[2 * i] * g);
        lr[2 * i + 1] = (int32_t)(b[2 * i + 1] * g);
    }
}
void app_panic(void) { gr_panic(); }

/* ----------------------------------------------------------------- state --- */
static void push(int restart) { if (ui.push < 1 + restart) ui.push = (uint8_t)(1 + restart); ui.redraw = 1; }

static void hist_add(void)
{
    uint32_t i;
    if (ui.hn && ui.hat + 1u < ui.hn) ui.hn = ui.hat + 1u;      /* gone back, then on: the ones ahead are dropped */
    if (ui.hn == NHIST) {
        for (i = 1; i < NHIST; i++) ui.hist[i - 1] = ui.hist[i];
        ui.hn--;
    }
    ui.hist[ui.hn] = set.now;
    ui.hat = ui.hn++;
}
static void hist_go(int d)
{
    if ((d < 0 && !ui.hat) || (d > 0 && ui.hat + 1u >= ui.hn)) { app_say("NO MORE", ""); return; }
    if (d < 0) ui.hist[ui.hat] = set.now;                       /* with the knobs as they are */
    ui.hat = (uint32_t)((int32_t)ui.hat + d);
    set.now = ui.hist[ui.hat];
    push(1);
    app_say(d < 0 ? "BACK" : "FORWARD", "");
}

static int loop_ok(const loop_t *l)
{
    const uint8_t *k;
    int i;
    for (i = 0; i < NLAY; i++)
        if (l->level[i] > 100 || l->timb[i] >= gr_ntimb(i)) return 0;
    for (k = &l->cut; k < &l->cut + GR_NKNOB; k++)                /* the knobs, in a row */
        if (*k > 100) return 0;
    return l->style < NSTYLE && (l->bars == 1 || l->bars == 2 || l->bars == 4) && l->bpm >= 50 && l->bpm <= 120
        && l->swing >= 50 && l->swing <= 66 && l->rec < NREC && l->pitch <= 24 && l->start < NSLICE && l->flip <= 24
        && l->etime < NTIME && l->trate < NDIV && l->shot <= 1;
}

void app_init(void)
{
    int i;
    gr_init();
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC || set.lay >= NLAY
        || set.octave < -2 || set.octave > 2 || !loop_ok(&set.now)) {
        set.magic = SET_MAGIC;
        set.octave = 0;
        set.lay = L_LOOP;
        for (i = 0; i < NSLOT / 8; i++) set.used[i] = 0;
        gr_defaults(&set.now);
        set.now.style = ST_BUFFALO;
        for (i = 1; i == 1 || (set.now.rec != R_FIRST && i < 500); i++) gr_new(&set.now, (uint32_t)i, 1);
        set.slot[0] = set.now;
        set.used[0] = 1;
    }
    for (i = 0; i < NSLOT; i++)
        if (!loop_ok(&set.slot[i])) set.used[i / 8] &= (uint8_t)~(1u << i % 8);
    ui.hn = ui.hat = 0;
    ui.dirty = 0;
    hist_add();
    ui.push = 0;
    gr_set(&set.now, 1);
}

static void save(const char *what, const char *b)
{
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) { ui.dirty = 0; app_say(what, b); }
    else app_say("SAVE", "FAILED");
}

static uint32_t entropy(void)            /* when the player pressed, to the millisecond, stirred */
{
    static uint32_t s = 0x6D2B79F5u;
    s ^= plat_ms() * 2654435761u;
    return gr_rand(&s);
}

static void new_loop(void)
{
    ui.hist[ui.hat] = set.now;
    gr_new(&set.now, entropy(), 0);
    hist_add();
    ui.dirty = 1;
    push(1);
    if (gr_export_part() >= 0 || !gr_playing()) gr_play(1);
    app_say("NEW", STYLE[set.now.style]);
}

/* ----------------------------------------------------------------- input --- */
static uint8_t *knob(int page, int k, int *lo, int *hi)   /* what a knob holds; 0: the page has its own way */
{
    loop_t *l = &set.now;
    uint8_t *const P[NPAGE][4] = {{&l->pitch, &l->chop, &l->cut, &l->bpm}, {&l->vinyl, &l->room, &l->dist, &l->tape}, {&l->cut, &l->locut, &l->echo, &l->etime},
        {&l->low, &l->mid, &l->high, &l->width}, {&l->level[L_LOOP], &l->level[L_GHOST], &l->level[L_LEAD], &l->level[L_STAB]},
        {&l->attack, &l->length, &l->release, &l->level[L_DUST]}, {&l->wow, &l->flutter, &l->trem, &l->trate}, {&l->bpm, &l->swing, &l->pitch, &l->bars},
        {0, 0, &l->shot, &l->swing}, {0, 0, 0, 0}, {&l->chop, &l->repeat, &l->reverse, &l->holes}, {&l->start, &l->tune, &l->flip, 0}, {0, 0, 0, 0}};
    uint8_t *p = P[page][k];
    *lo = 0;
    *hi = 100;
    if (p == &l->bpm) { *lo = 50; *hi = 120; }
    else if (p == &l->swing) { *lo = 50; *hi = 66; }
    else if (p == &l->pitch || p == &l->flip) *hi = 24;
    else if (p == &l->bars) { *lo = 1; *hi = 4; }
    else if (p == &l->start) *hi = NSLICE - 1;
    else if (p == &l->etime) *hi = NTIME - 1;
    else if (p == &l->trate) *hi = NDIV - 1;
    else if (p == &l->shot) *hi = 1;
    return p;
}
static int slot_used(int s) { return set.used[s / 8] >> s % 8 & 1; }
static const char *timb_name(int lay)
{
    int t = set.now.timb[lay];
    return lay == L_LOOP ? REC[t % NREC].name : lay == L_GHOST ? GHOST[t % NGHOST] : lay == L_LEAD ? INST[t % NINST].name
        : lay == L_STAB ? STAB[t & 3] : DUST[t % NDUST];
}
static void sgn(char *t, int v) { cat(t, v < 0 ? "-" : v ? "+" : ""); num(t, v < 0 ? -v : v); }
static int pattern_is(const loop_t *l)   /* 0 made by the seed, 1 empty, 2 with something of the player's */
{
    int i, n = l->bars * 8, own = 0, off = 0;
    for (i = 0; i < n; i++) { own += l->ed[i] != 0xFF; off += l->ed[i] != 0xFF && (l->ed[i] >> 4 & 3) == PL_OFF; }
    return !own ? 0 : off == n ? 1 : 2;
}
static int knob_text(int page, int k, char *t)            /* its value in words, and how full its bar is, 0..12 */
{
    static const char *const PLAY[4] = {"FWD", "REV", "OFF", "HOLD"}, *const REP[4] = {"1", "2", "4", "LATE"};
    static const char *const DIV[NDIV] = {"1/2", "1/4", "1/8", "1/8T", "1/16"}, *const TIME[NTIME] = {"1/16", "1/8T", "1/8", "1/8."};
    const loop_t *l = &set.now;
    int lo, hi, n = l->bars * 8;
    const uint8_t *p = knob(page, k, &lo, &hi);
    t[0] = 0;
    if (page == PG_SEQ) {
        int c = gr_slot(l, ui.step);
        if (k == 0) { num(t, ui.step + 1); return 12 * (ui.step + 1) / n; }
        if (k == 1) { num(t, (c & 15) + 1); return 12 * ((c & 15) + 1) / 16; }
        if (k == 2) { cat(t, PLAY[c >> 4 & 3]); return 3 * ((c >> 4 & 3) + 1); }
        cat(t, REP[c >> 6]); return 3 * ((c >> 6) + 1);
    }
    if (page == PG_SAVE) {
        if (k == 0) { cat(t, ui.slot > 15 ? "B" : "A"); num(t, (ui.slot & 15) + 1); return 12 * (ui.slot + 1) / NSLOT; }
        if (k == 1) { cat(t, slot_used(ui.slot) ? "TURN>" : "-"); return 0; }
        if (k == 2) { cat(t, "TURN>"); return 0; }
        cat(t, slot_used(ui.slot) ? "TURN>" : "-"); return ui.erase * 4;
    }
    if (page == PG_TAKE && k == 0) { cat(t, ui.rec ? "ON" : "OFF"); return ui.rec ? 12 : 0; }
    if (page == PG_TAKE && k == 1) { int m = pattern_is(l); cat(t, m == 2 ? "YOURS" : m ? "EMPTY" : "MADE"); return m == 2 ? 12 : m ? 0 : 6; }
    if (page == PG_EDIT && k == 3) { int on = l->lock >> set.lay & 1; cat(t, on ? "ON" : "OFF"); return on ? 12 : 0; }
    if (p == &l->pitch || p == &l->flip) { if (p == &l->flip && *p == 12) cat(t, "OFF"); else sgn(t, *p - 12); }
    else if (p == &l->tune || p == &l->low || p == &l->mid || p == &l->high) sgn(t, *p - 50);
    else if (p == &l->shot) cat(t, *p ? "ONE SHOT" : "HOLD");
    else if (p == &l->trate) cat(t, DIV[*p % NDIV]);
    else if (p == &l->etime) cat(t, TIME[*p % NTIME]);
    else num(t, *p + (p == &l->start));
    return 12 * (*p - lo) / (hi - lo);
}
static void seq_put(int c) { set.now.ed[ui.step] = (uint8_t)c; ui.dirty = 1; push(0); }
static void seq_knob(int k, int d)
{
    int c = gr_slot(&set.now, ui.step), n = set.now.bars * 8;
    if (k == 0) { ui.step = (uint8_t)((ui.step + n + d) % n); ui.redraw = 1; }
    if (k == 1) seq_put((c & 0xF0) | ((c + d) & 15));
    if (k == 2) seq_put((c & 0xCF) | clamp((c >> 4 & 3) + d, 0, 3) << 4);
    if (k == 3) seq_put((c & 0x3F) | clamp((c >> 6) + d, 0, 3) << 6);
}
/* TAKE: what the keys play goes into the loop, each chop on the nearest sixteenth, one a slot, till the key is let go */
static void rec_set(int on)
{
    if (on && !ui.rec) {                                  /* the loop as it was is a step back (HOME + OCT-) */
        ui.hist[ui.hat] = set.now;
        hist_add();
        if (gr_export_part() < 0 && !gr_playing()) gr_play(1);
    }
    ui.rec = (uint8_t)on; ui.wait = (uint8_t)(on && !gr_playing()); ui.rkey = -1; ui.redraw = 1;
    gr_click(on);
}
static void rec_key(int k, int slice)    /* slice with 16 for backwards */
{
    int late, s = gr_near(&late);
    if (s < 0) return;
    set.now.ed[s] = (uint8_t)((slice & 15) | (slice >> 4 ? PL_REV : PL_FWD) << 4 | (late ? 3 : 0) << 6);
    ui.rkey = (int8_t)k; ui.at = (uint8_t)s; ui.dirty = 1;
    push(0);
}
static void rec_tick(uint32_t keys)      /* a key still down keeps the slots that follow; let go, silence */
{
    int s = gr_step(), n = set.now.bars * 8, held;
    if (!ui.rec || ui.rkey < 0 || s < 0) return;
    s /= 2;
    held = (int)(keys >> ui.rkey & 1u) && !set.now.shot;
    if (s != ui.at && (s - ui.at + n) % n < n / 2) {
        if (held || (gr_slot(&set.now, s) >> 4 & 3) == PL_ON)         /* (what already starts there stays) */
            set.now.ed[s] = (uint8_t)((set.now.ed[ui.at] & 15) | (held ? PL_ON : PL_OFF) << 4);
        ui.at = (uint8_t)s; push(0);
        if (!held) ui.rkey = -1;
    }
}
static void pattern_set(int d)           /* right: empty, to record from nothing; left: as the seed made it */
{
    int i;
    ui.hist[ui.hat] = set.now;
    hist_add();
    for (i = 0; i < NSLOTS; i++) set.now.ed[i] = d > 0 ? PL_OFF << 4 : 0xFF;
    ui.rkey = -1; ui.dirty = 1;
    push(0);
}
static void set_lock(int on)
{
    uint8_t bit = (uint8_t)(1u << set.lay);
    set.now.lock = (uint8_t)(on ? set.now.lock | bit : set.now.lock & ~bit);
    ui.dirty = 1;
    ui.redraw = 1;
    app_say(LAY[set.lay], on ? "LOCKED" : "FREE");
}
static void slot_name(char *t, int s) { t[0] = 0; cat(t, s > 15 ? "B" : "A"); num(t, (s & 15) + 1); }
static void slot_load(int s)
{
    char t[24];
    slot_name(t, s);
    if (!slot_used(s)) { app_say("EMPTY", t); return; }
    ui.hist[ui.hat] = set.now;
    set.now = set.slot[s];
    hist_add();
    ui.dirty = 0;
    push(1);
    app_say(t, REC[set.now.rec].name);
}
static void slot_store(int s)
{
    char t[24];
    slot_name(t, s);
    set.slot[s] = set.now;
    set.used[s / 8] |= (uint8_t)(1u << s % 8);
    save("SAVED", t);
}
static void save_knob(int k, int d)
{
    char t[24];
    if (k == 0) { ui.slot = (uint8_t)((ui.slot + NSLOT + d) % NSLOT); ui.erase = 0; slot_name(t, ui.slot); app_say(t, slot_used(ui.slot) ? REC[set.slot[ui.slot].rec].name : "EMPTY"); return; }
    if ((int32_t)(plat_ms() - ui.act) < 0) { if (k != 3) ui.act = plat_ms() + 400u; return; }
    if (k != 3) ui.erase = 0;
    if (d < 0) { ui.erase = 0; ui.redraw = 1; return; }
    if (k == 1) { slot_load(ui.slot); ui.act = plat_ms() + 400u; }
    if (k == 2) { slot_store(ui.slot); ui.act = plat_ms() + 400u; }
    if (k == 3 && slot_used(ui.slot)) {                   /* three clicks, so that nobody does it by accident */
        slot_name(t, ui.slot);
        if (++ui.erase < 3) { app_say("ERASE", t); return; }
        ui.erase = 0;
        set.used[ui.slot / 8] &= (uint8_t)~(1u << ui.slot % 8);
        save("ERASED", t);
        ui.act = plat_ms() + 400u;
    }
}
static void turn_knob(int k, int32_t e)
{
    int lo, hi, d = e > 0 ? 1 : -1;
    char t[12];
    loop_t *l = &set.now;
    uint8_t *p = knob(ui.page, k, &lo, &hi);
    if (ui.page == PG_SAVE) { save_knob(k, d); return; }
    if (ui.page == PG_SEQ) seq_knob(k, d);
    else if (ui.page == PG_TAKE && k == 0) rec_set(d > 0);
    else if (ui.page == PG_TAKE && k == 1) { if (pattern_is(l) != (d > 0)) pattern_set(d); }
    else if (!p) { set_lock(d > 0); return; }
    else if (p == &l->bars) *p = (uint8_t)(e > 0 ? (*p == 1 ? 2 : 4) : (*p == 4 ? 2 : 1));
    else {
        int follow = p == &l->pitch && l->bpm == gr_natural_bpm(l);
        *p = (uint8_t)clamp(*p + (hi - lo <= 24 ? d : p == &l->bpm ? e : e * 2), lo, hi);
        if (follow) l->bpm = (uint8_t)gr_natural_bpm(l);  /* like a record: slower is lower */
    }
    if (ui.step >= l->bars * 8) ui.step = 0;
    ui.dirty = 1;
    push(0);
    knob_text(ui.page, k, t);
    app_say(KN[ui.page][k], t);
}
static void page(int p) { ui.page = (uint8_t)p; ui.erase = 0; app_say("PAGE", PAGE[p]); }
static void lap(int first, int last)     /* a page button: its pages in turn, then the tree again */
{
    page(ui.page >= first && ui.page < last ? ui.page + 1 : ui.page == last ? PG_HOME : first);
}
static void slot_key(int w, int store)   /* white key w with SAVE (store) or HOME (load) held */
{
    ui.combo = 1;
    ui.slot = (uint8_t)((ui.slot & 16) | w);
    if (store) slot_store(ui.slot); else slot_load(ui.slot);
}

static void button(uint32_t k, uint32_t held)
{
    uint8_t bit = (uint8_t)(1u << set.lay);
    switch (k) {
    case B_PLAY: gr_play(!gr_playing()); break;
    case B_REC:
        if (gr_export_part() >= 0) { gr_play(0); app_say("SP MODE", "OFF"); }
        else { gr_export(); app_say("SP MODE", "REC NOW"); }
        break;
    case B_SEL:                                           /* with HOME: the lock */
        if (held >> B_HOME & 1u) { ui.combo = 1; set_lock(!(set.now.lock & bit)); break; }
        set.now.mute ^= bit; ui.dirty = 1; push(0); app_say(LAY[set.lay], set.now.mute & bit ? "MUTED" : "ON");
        break;
    case B_ARP:                                           /* TAKE: its page; there, recording on and off. With HOME: only the chosen layer anew */
        if (!(held >> B_HOME & 1u)) {
            if (ui.page != PG_TAKE) { page(PG_TAKE); break; }
            rec_set(!ui.rec);
            app_say("RECORD", ui.rec ? "ON" : "OFF");
            break;
        }
        ui.combo = 1;
        ui.hist[ui.hat] = set.now;
        gr_new_layer(&set.now, set.lay, entropy());
        hist_add();
        ui.dirty = 1;
        push(0);
        scene_event(set.lay);
        app_say("NEW", LAY[set.lay]);
        break;
    case B_FX: lap(PG_FX, PG_FX2); break;
    case B_ENV: lap(PG_ENV, PG_AMP); break;
    case B_LFO: lap(PG_LFO, PG_LFO); break;
    case B_GLO: lap(PG_GLO, PG_GLO); break;
    case B_SEQ: lap(PG_SEQ, PG_CHOP); break;
    case B_EDIT: lap(PG_EDIT, PG_EDIT); break;
    case B_OCTDN: case B_OCTUP: {
        int d = k == B_OCTUP ? 1 : -1;
        if (held >> B_HOME & 1u) { ui.combo = 1; hist_go(d); break; }
        if (ui.page == PG_SAVE || held >> B_SAVE & 1u) {  /* the other bank */
            if (held >> B_SAVE & 1u) ui.combo = 1;
            ui.slot = (uint8_t)((ui.slot & 15) | (d > 0 ? 16 : 0)); app_say("BANK", d > 0 ? "B" : "A"); break;
        }
        set.octave = (int8_t)clamp(set.octave + d, -2, 2);
        app_say("OCTAVE", set.octave == -2 ? "-2" : set.octave == -1 ? "-1" : set.octave == 0 ? "0" : set.octave == 1 ? "+1" : "+2");
        break; }
    default: break;
    }
}

static void input(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS;
    uint32_t btn = plat_buttons(), keys, k, w, mod;
    int32_t e;
    touch_poll();
    keys = touch_keys();
    mod = btn & (1u << B_HOME | 1u << B_SAVE);
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit)) {
            ui.note[k] = 0;
            if (mod) {
                for (w = 0; w < 16; w++)
                    if (WK[w] == k) slot_key((int)w, (int)(btn >> B_SAVE & 1u));
            } else if (ui.page == PG_SAVE) {              /* a white key is a place: chosen, and loaded if it holds something */
                for (w = 0; w < 16; w++)
                    if (WK[w] == k) { ui.slot = (uint8_t)((ui.slot & 16) | w); ui.erase = 0; slot_load(ui.slot); }
            } else {
                int lay = ui.page == PG_SEQ || ui.page == PG_TAKE ? L_LOOP : set.lay, n = 53 + (int)k + 12 * set.octave;
                if (lay != L_LEAD) {                      /* the white keys are the sixteen chops, the black ones the one on their left backwards */
                    char t[12] = "";
                    for (w = 0; w + 1 < 16 && WK[w + 1] <= k; w++)
                        ;
                    n = PAD((int)w, WK[w] != k, set.octave + 2);
                    if (ui.page == PG_SEQ) {              /* played in, a step at a time */
                        seq_put(n & 31);
                        ui.step = (uint8_t)((ui.step + 1) % (set.now.bars * 8));
                    } else if (ui.rec && lay == L_LOOP) rec_key((int)k, n & 31);
                    if (lay != L_DUST && ui.page != PG_TAKE) { num(t, (int32_t)w + 1); if (WK[w] != k) cat(t, " REV"); app_say("CHOP", t); }
                }
                ui.note[k] = (uint8_t)n;
                ui.nlay[k] = (uint8_t)lay;
                gr_live(lay, n, touch_vel(k));
            }
        } else if (!(keys & bit) && (ui.keys & bit) && ui.note[k]) {
            gr_live(ui.nlay[k], ui.note[k], 0);
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if ((btn & bit) && !(ui.btn & bit)) {
            if (k == B_HOME || k == B_SAVE) ui.combo = 0;
            else button(k, btn);
        } else if (!(btn & bit) && (ui.btn & bit) && !ui.combo) {   /* let go on their own */
            if (k == B_HOME) { ui.page = PG_HOME; new_loop(); }
            if (k == B_SAVE) { if (ui.page == PG_SAVE) slot_store(ui.slot); else page(PG_SAVE); }     /* the page; there, into the place chosen */
        }
    }
    for (k = 0; k < NE; k++) {
        if ((e = plat_enc((int)k)) == 0) continue;
        if (k == EN_SELECT) {
            set.lay = (uint8_t)clamp(set.lay + (e > 0 ? 1 : -1), 0, NLAY - 1);
            app_say(LAY[set.lay], timb_name(set.lay));
        } else if (k == EN_ALGO) {                        /* the style: a new loop in it (locked layers stay) */
            set.now.style = (uint8_t)((set.now.style + (e > 0 ? 1 : NSTYLE - 1)) % NSTYLE);
            gr_new(&set.now, entropy(), 1);
            hist_add();
            ui.dirty = 1;
            push(1);
            app_say("STYLE", STYLE[set.now.style]);
        } else if (k == EN_PRESET) {
            int n = gr_ntimb(set.lay), t = (set.now.timb[set.lay] + (e > 0 ? 1 : n - 1)) % n;
            set.now.timb[set.lay] = (uint8_t)t;
            if (set.lay == L_LOOP) {                      /* another record, at its own tempo; and its tree */
                set.now.rec = (uint8_t)t;
                set.now.bpm = (uint8_t)gr_natural_bpm(&set.now);
                set.now.gseed = set.now.gseed * 1664525u + 1013904223u;
            }
            ui.dirty = 1;
            push(0);
            app_say(LAY[set.lay], timb_name(set.lay));
        } else {
            turn_knob((int)k - EN_K1, e);
        }
    }
    if (ui.rec && (ui.page != PG_TAKE || !gr_playing() || gr_export_part() >= 0) && !ui.wait) rec_set(0);
    if (gr_playing()) ui.wait = 0;
    rec_tick(keys);
    ui.keys = keys;
    ui.btn = btn;
    if (ui.push && gr_set(&set.now, ui.push == 2)) ui.push = 0;
    {   /* lights: what is on; the slots while HOME or SAVE is held */
        uint32_t on = btn, kl = keys;
        if (gr_playing()) on |= 1u << B_PLAY;
        if (gr_export_part() >= 0) on |= 1u << B_REC;
        if (ui.dirty) on |= 1u << B_SAVE;
        if (set.now.mute >> set.lay & 1u) on |= 1u << B_SEL;
        {
            static const uint8_t PB[NPAGE] = {B_HOME, B_FX, B_FX, B_ENV, B_ENV, B_ENV, B_LFO, B_GLO, B_ARP, B_SEQ, B_SEQ, B_EDIT, B_SAVE};
            if (ui.page != PG_HOME) on |= 1u << PB[ui.page];
            if (ui.rec && (plat_ms() >> 8 & 1u)) on &= ~(1u << B_ARP);          /* it blinks while it records */
        }
        if (set.lay == L_LOOP && ui.page != PG_SAVE && gr_step() >= 0 && !mod && (gr_slot(&set.now, gr_step() / 2) >> 4 & 3) != PL_OFF)     /* the chop that plays */
            kl |= 1u << WK[gr_slot(&set.now, gr_step() / 2) & 15];
        if (mod || ui.page == PG_SAVE)
            for (w = 0; w < 16; w++)
                if (slot_used((int)((ui.slot & 16u) | w)) || (ui.page == PG_SAVE && (ui.slot & 15u) == w && (plat_ms() >> 8 & 1u))) kl |= 1u << WK[w];
        plat_glow(1);
        plat_leds(on, kl);
    }
}
void app_input_only(void) { input(); }

/* ---------------------------------------------------------------- screen --- */
static void draw_scene(void)
{
    int part = gr_export_part();
    if (ui.page == PG_HOME || part >= 0) scene_draw(&set.now, set.lay, gr_step(), part);
    else view_draw(ui.page, &set.now, gr_step(), ui.step, set.slot, set.used, ui.slot);
    if (ui.msg_until) {
        int k = ui.msg[1][0] ? 1 : 2;
        pshadow(6, 3, 1, k, ui.msg[0], k == 1 ? BONE : RGB(255, 190, 90));
        pshadow(6, 18, 1, 2, ui.msg[1], RGB(255, 190, 90));
    } else if (part >= 0) {
        pshadow(6, 3, 1, 1, "SP-404", BONE);
        pshadow(6, 18, 1, 2, PARTS[part], RGB(255, 90, 60));
    }
    cv_blit(0, 17);
}

static void draw(void)                   /* the bar above the picture, the layers and the knobs below it */
{
    static const uint8_t LOCK[8] = {0x38, 0x44, 0x44, 0xFE, 0xFE, 0xEE, 0xFE, 0xFE};
    char t[24] = "";
    int i, j, k, step = gr_step(), part = gr_export_part();
    int32_t x;
    cv_begin(240, 17, SOOT);
    if (step >= 0) for (i = 0; i < 5; i++) cv_rect(5 + i, 4 + i, 1, 9 - 2 * i, part >= 0 ? BLOOD : RUST);
    else cv_rect(5, 5, 7, 7, ASH);
    ptext(16, 0, 1, 1, REC[set.now.rec].name, BONE);
    num(t, set.now.bpm);
    x = 236 - pwidth(1, 1, t);
    ptext(x, 0, 1, 1, t, BONE);
    ptext(x - 10 - pwidth(1, 1, PAGE[ui.page]), 0, 1, 1, PAGE[ui.page], ACC[ui.page]);
    cv_blit(0, 0);
    cv_begin(240, 81, SOOT);
    for (i = 0; i < NLAY; i++) {                          /* the layers: a plate each, the chosen one pale */
        int off = part > 0 ? part - 1 != i : set.now.mute >> i & 1, sel = i == set.lay, X = 2 + i * 48;
        cv_rect(X, 2, 44, 24, sel ? BONE : PLATE);
        cv_rect(X, 2, 2, 2, SOOT); cv_rect(X + 42, 2, 2, 2, SOOT); cv_rect(X, 24, 2, 2, SOOT); cv_rect(X + 42, 24, 2, 2, SOOT);
        ptext(X + 5, 4, 0, 1, LAY[i], sel ? C_BLACK : off ? RGB(84, 72, 72) : BONE);
        if (off) cv_rect(X + 4, 10, pwidth(0, 1, LAY[i]) + 2, 2, BLOOD);
        if (set.now.lock >> i & 1)
            for (j = 0; j < 8; j++)
                for (k = 0; k < 7; k++)
                    if (LOCK[j] << k & 0x80) cv_rect(X + 34 + k, 6 + j, 1, 1, BLOOD);
        for (j = 0; j < 9; j++)                           /* its level */
            cv_rect(X + 5 + j * 4, 19, 3, 3, j * 100 < set.now.level[i] * 9 ? (off ? RGB(84, 72, 72) : RUST) : sel ? RGB(196, 184, 150) : SOOT);
    }
    {                                                     /* two bars: where the record is cut, how it plays, where it is */
        int now = step < 0 ? -1 : step / 2, base = ui.page == PG_SEQ ? ui.step & 16 : now < 0 ? 0 : now & 16;
        for (i = 0; i < 16; i++) {
            int at = base + i, c, y;
            uint16_t col;
            if (at >= set.now.bars * 8) break;
            c = gr_slot(&set.now, at) >> 4 & 3;
            y = c == PL_ON ? 30 : 28;
            col = c == PL_FWD ? ACC[ui.page] : c == PL_REV ? BLOOD : c == PL_OFF ? PLATE : ASH;
            cv_rect(3 + i * 15, y, c == PL_ON ? 15 : 13, 34 - y, at == now ? BONE : col);
            if (c != PL_ON) cv_rect(2 + i * 15, 28, 1, 6, SOOT);
            if (ui.page == PG_SEQ && at == ui.step) cv_rect(3 + i * 15, 26, 13, 2, BONE);
        }
    }
    for (i = 0; i < 4; i++) {
        const char *kn = KN[ui.page][i];
        int X = 2 + i * 60, w = knob_text(ui.page, i, t);
        cv_rect(X, 37, 56, 42, PLATE);
        cv_rect(X, 37, 2, 2, SOOT); cv_rect(X + 54, 37, 2, 2, SOOT); cv_rect(X, 77, 2, 2, SOOT); cv_rect(X + 54, 77, 2, 2, SOOT);
        ptext(X + 28 - pwidth(0, 1, kn) / 2, 39, 0, 1, kn, ASH);
        ptext(X + 28 - pwidth(1, 1, t) / 2, 52, 1, 1, t, BONE);
        for (j = 0; j < 12; j++) cv_rect(X + 4 + j * 4, 71, 3, 4, j < w ? ACC[ui.page] : SOOT);
    }
    cv_blit(0, 159);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, SOOT);
    ui.redraw = 1;
}
void app_frame(void)
{
    static int last = -2, last_part = -2;
    static uint32_t next;                /* the picture moves 15 times a second */
    static uint32_t busy;
    int s = gr_step(), p = gr_export_part();
    input();
    if ((int32_t)(plat_ms() - busy) >= 0) { busy = plat_ms() + 25u; gr_load(plat_cpu_pct()); }
    if (ann_on() && ann_where()) {
        char t[64] = APP_NAME ". ";
        cat(t, STYLE[set.now.style]); cat(t, ". "); cat(t, LAY[set.lay]);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
    if (ui.msg_until && plat_ms() >= ui.msg_until) { ui.msg_until = 0; ui.redraw = 1; }
    if (s != last || p != last_part) { if (s >= 0 && s != last) scene_step(s); last = s; last_part = p; ui.redraw = 1; }
    if (ui.redraw) { ui.redraw = 0; draw(); }
    if ((int32_t)(plat_ms() - next) >= 0) { next = plat_ms() + 66u; draw_scene(); }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "playing")) *got = gr_playing();
    else if (!strcmp(what, "part")) *got = gr_export_part();
    else if (!strcmp(what, "layer")) *got = set.lay;
    else if (!strcmp(what, "style")) *got = set.now.style;
    else if (!strcmp(what, "bars")) *got = set.now.bars;
    else if (!strcmp(what, "bpm")) *got = set.now.bpm;
    else if (!strcmp(what, "mute")) *got = set.now.mute;
    else if (!strcmp(what, "lock")) *got = set.now.lock;
    else if (!strcmp(what, "seed")) *got = (int)(set.now.seed[L_LOOP] & 0xFFFFFFu);
    else if (!strcmp(what, "rec")) *got = set.now.rec;
    else if (!strcmp(what, "page")) *got = ui.page;
    else if (!strcmp(what, "slot")) *got = gr_slot(&set.now, 0);
    else if (!strcmp(what, "dirty")) *got = ui.dirty;
    else if (!strcmp(what, "rec_on")) *got = ui.rec;
    else if (!strcmp(what, "pattern")) *got = pattern_is(&set.now);
    else if (!strcmp(what, "pad")) *got = gr_pad();
    else if (!strcmp(what, "pitch")) *got = set.now.pitch;
    else if (!strcmp(what, "place")) *got = ui.slot;
    else if (!strcmp(what, "used")) *got = slot_used(ui.slot);
    else if (!strcmp(what, "vinyl")) *got = set.now.vinyl;
    else if (!strcmp(what, "reverb")) *got = set.now.room;
    else if (!strcmp(what, "distort")) *got = set.now.dist;
    else if (!strcmp(what, "cassette")) *got = set.now.tape;
    else return 0;
    return 1;
}
#endif
