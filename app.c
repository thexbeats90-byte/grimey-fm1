/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1's panel and screen, on fm1-base (part of its unity build, after gfx.c and announce.c). See docs/MANUAL.md. */
#define GR_BIG PLAT_POOL
#include "engine.c"

#define SET_MAGIC 0x47524D31u            /* "GRM1" */
#define NSLOT 16
#define NHIST 16
typedef struct {
    uint32_t magic;
    int8_t octave;
    uint8_t lay, used[2];                /* the slots written: a bit each */
    loop_t now, slot[NSLOT];
} settings_t;
static settings_t set;

static const char *const LAY[NLAY] = {"DRUM", "BASS", "KEYS", "LEAD", "DUST"};
static const char *const STYLE[NSTYLE] = {"QUEENS", "BUFFALO", "LOOP", "BRUTAL"};
static const char *const KITS[NKIT] = {"DUSTY", "HARD", "TIGHT", "LOOSE"};
static const char *const BASSES[NBTIMB] = {"SUB", "ROUND", "DIRTY", "UPRIGHT"};
static const char *const TIMBS[NTIMB] = {"RHODES", "PIANO", "STRINGS", "ORGAN", "BELL", "FLUTE", "VIBES", "BRASS"};
static const char *const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const PARTS[NLAY + 1] = {"FULL", "DRUM", "BASS", "KEYS", "LEAD", "DUST"};

enum { PG_FX, PG_MIX, PG_SPACE, PG_GLOBAL };
static const char *const KN[4][4] = {{"CUT", "CRUSH", "DRIVE", "WOW"}, {"DRUM", "BASS", "KEYS", "LEAD"},
                                     {"ECHO", "ROOM", "DUST", ""}, {"BPM", "SWING", "KEY", "BARS"}};

static struct {
    char msg[2][24];
    uint32_t msg_until, keys, btn;
    uint8_t note[NKEYS], nlay[NKEYS];    /* what each held key started */
    uint8_t page, redraw, push, dirty;   /* push: 1 hand the loop to the engine, 2 from its start */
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
    int i;
    for (i = 0; i < NLAY; i++)
        if (l->level[i] > 100 || l->timb[i] >= NTIMB) return 0;
    return l->style < NSTYLE && (l->bars == 1 || l->bars == 2 || l->bars == 4) && l->bpm >= 60 && l->bpm <= 120
        && l->swing >= 50 && l->swing <= 66 && l->root < 12 && l->prog < NPROG && l->cut <= 100 && l->crush <= 100
        && l->drive <= 100 && l->wow <= 100 && l->echo <= 100 && l->room <= 100;
}

void app_init(void)
{
    int i;
    gr_init();
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC || set.lay >= NLAY
        || set.octave < -2 || set.octave > 2 || !loop_ok(&set.now)) {
        set.magic = SET_MAGIC;
        set.octave = 0;
        set.lay = L_KEYS;
        set.used[0] = set.used[1] = 0;
        gr_defaults(&set.now);
        gr_new(&set.now, 90210u, 1);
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
static uint8_t *knob(int page, int k, int *lo, int *hi)
{
    loop_t *l = &set.now;
    uint8_t *const P[4][4] = {{&l->cut, &l->crush, &l->drive, &l->wow},
                              {&l->level[L_DRUM], &l->level[L_BASS], &l->level[L_KEYS], &l->level[L_LEAD]},
                              {&l->echo, &l->room, &l->level[L_DUST], 0}, {&l->bpm, &l->swing, &l->root, &l->bars}};
    *lo = 0;
    *hi = 100;
    if (page == PG_GLOBAL) { *lo = k == 0 ? 60 : k == 1 ? 50 : 0; *hi = k == 0 ? 120 : k == 1 ? 66 : 11; }
    return P[page][k];
}
static const char *timb_name(int lay)
{
    int t = set.now.timb[lay];
    return lay == L_DRUM ? KITS[t % NKIT] : lay == L_BASS ? BASSES[t % NBTIMB] : lay == L_DUST ? "VINYL" : TIMBS[t % NTIMB];
}
static void knob_text(int page, int k, char *t)
{
    int lo, hi;
    const uint8_t *p = knob(page, k, &lo, &hi);
    t[0] = 0;
    if (!p) return;
    if (page == PG_GLOBAL && k == 2) { cat(t, NOTE[*p % 12]); cat(t, "m"); }
    else num(t, *p);
}
static void turn_knob(int k, int32_t e)
{
    int lo, hi;
    char t[8];
    uint8_t *p = knob(ui.page, k, &lo, &hi);
    if (!p) return;
    if (ui.page == PG_GLOBAL && k == 3) *p = (uint8_t)(e > 0 ? (*p == 1 ? 2 : 4) : (*p == 4 ? 2 : 1));
    else *p = (uint8_t)clamp(*p + (ui.page == PG_GLOBAL ? e : e * 2), lo, hi);
    ui.dirty = 1;
    push(0);
    knob_text(ui.page, k, t);
    app_say(KN[ui.page][k], t);
}

static void slot_key(int w, int store)   /* white key w with SAVE (store) or HOME (load) held */
{
    char t[4] = "";
    num(t, w + 1);
    ui.combo = 1;
    if (store) {
        set.slot[w] = set.now;
        set.used[w / 8] |= (uint8_t)(1u << w % 8);
        save("SAVED", t);
    } else if (set.used[w / 8] >> w % 8 & 1u) {
        ui.hist[ui.hat] = set.now;
        set.now = set.slot[w];
        hist_add();
        push(1);
        app_say("SLOT", t);
    } else {
        app_say("EMPTY", t);
    }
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
    case B_SEL: set.now.mute ^= bit; ui.dirty = 1; push(0); app_say(LAY[set.lay], set.now.mute & bit ? "MUTED" : "ON"); break;
    case B_EDIT: set.now.lock ^= bit; ui.dirty = 1; push(0); app_say(LAY[set.lay], set.now.lock & bit ? "LOCKED" : "FREE"); break;
    case B_ARP:
        ui.hist[ui.hat] = set.now;
        gr_new_layer(&set.now, set.lay, entropy());
        hist_add();
        ui.dirty = 1;
        push(0);
        app_say("NEW", LAY[set.lay]);
        break;
    case B_SEQ: set.now.bars = set.now.bars == 1 ? 2 : set.now.bars == 2 ? 4 : 1; ui.dirty = 1; push(0);
        app_say("BARS", set.now.bars == 1 ? "1" : set.now.bars == 2 ? "2" : "4"); break;
    case B_FX: ui.page = PG_FX; app_say("PAGE", "SAMPLER"); break;
    case B_ENV: ui.page = PG_MIX; app_say("PAGE", "MIX"); break;
    case B_LFO: ui.page = PG_SPACE; app_say("PAGE", "SPACE"); break;
    case B_GLO: ui.page = PG_GLOBAL; app_say("PAGE", "GLOBAL"); break;
    case B_OCTDN: case B_OCTUP: {
        int d = k == B_OCTUP ? 1 : -1;
        if (held >> B_HOME & 1u) { ui.combo = 1; hist_go(d); break; }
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
                for (w = 0; w < NSLOT; w++)
                    if (WK[w] == k) slot_key((int)w, (int)(btn >> B_SAVE & 1u));
            } else {
                int n = set.lay == L_DRUM || set.lay == L_DUST ? (int)k + 60 : 53 + (int)k + 12 * set.octave - (set.lay == L_BASS ? 24 : 0);
                ui.note[k] = (uint8_t)n;
                ui.nlay[k] = set.lay;
                gr_live(set.lay, n, touch_vel(k));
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
            if (k == B_HOME) new_loop();
            if (k == B_SAVE) save("SAVED", "");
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
            int n = set.lay == L_DRUM ? NKIT : set.lay == L_BASS ? NBTIMB : NTIMB;
            if (set.lay == L_DUST) continue;
            set.now.timb[set.lay] = (uint8_t)((set.now.timb[set.lay] % n + (e > 0 ? 1 : n - 1)) % n);
            ui.dirty = 1;
            push(0);
            app_say(LAY[set.lay], timb_name(set.lay));
        } else {
            turn_knob((int)k - EN_K1, e);
        }
    }
    ui.keys = keys;
    ui.btn = btn;
    if (ui.push && gr_set(&set.now, ui.push == 2)) ui.push = 0;
    {   /* lights: what is on; the slots while HOME or SAVE is held */
        uint32_t on = btn, kl = keys;
        if (gr_playing()) on |= 1u << B_PLAY;
        if (gr_export_part() >= 0) on |= 1u << B_REC;
        if (ui.dirty) on |= 1u << B_SAVE;
        if (set.now.mute >> set.lay & 1u) on |= 1u << B_SEL;
        if (set.now.lock >> set.lay & 1u) on |= 1u << B_EDIT;
        on |= 1u << (ui.page == PG_FX ? B_FX : ui.page == PG_MIX ? B_ENV : ui.page == PG_SPACE ? B_LFO : B_GLO);
        if (mod)
            for (w = 0; w < NSLOT; w++)
                if (set.used[w / 8] >> w % 8 & 1u) kl |= 1u << WK[w];
        plat_glow(1);
        plat_leds(on, kl);
    }
}
void app_input_only(void) { input(); }

/* ---------------------------------------------------------------- screen --- */
#define RED RGB(214, 60, 44)
#define BONE RGB(232, 218, 190)
static void draw(void)
{
    char t[24];
    int i, s, step = gr_step(), bar = step < 0 ? 0 : step / 16, part = gr_export_part();
    cv_begin(240, 34, C_BLACK);
    if (ui.msg_until) {
        int32_t x = cv_text(8, 7, &FONT_B, ui.msg[0], BONE);
        cv_text(x + 8, 7, &FONT_B, ui.msg[1], RED);
    } else if (part >= 0) {
        int32_t x = cv_text(8, 7, &FONT_B, "SP", RED);
        cv_text(x + 8, 7, &FONT_B, PARTS[part], BONE);
    } else {
        cv_text(8, 7, &FONT_B, STYLE[set.now.style], BONE);
        t[0] = 0;
        num(t, set.now.bpm);
        cat(t, " ");
        cat(t, NOTE[set.now.root]);
        cat(t, "m");
        cv_text(232 - text_w(&FONT_B, t), 7, &FONT_B, t, RED);
    }
    cv_blit(0, 0);
    /* a row a layer: its name, 16 steps of the bar that plays, muted and locked */
    cv_begin(240, 135, C_BLACK);
    for (i = 0; i < NLAY; i++) {
        int y = i * 27, off = part > 0 ? part - 1 != i : set.now.mute >> i & 1, sel = i == set.lay;
        if (sel) cv_rect(0, y, 3, 24, RED);
        cv_text(8, y + 1, &FONT_XS, LAY[i], sel ? BONE : C_GRAY);
        cv_text(8, y + 13, &FONT_XS, off ? "MUTE" : set.now.lock >> i & 1 ? "LOCK" : "", RED);
        for (s = 0; s < 16; s++) {
            int x = 54 + s * 11 + s / 4 * 2, at = bar * 16 + s, now = step >= 0 && step % 16 == s;
            uint16_t c = off ? C_DIM : now ? C_WHITE : BONE;
            cv_rect(x, y + 22, 9, 1, now ? RED : C_LINE);
            if (i == L_DRUM) {
                if (gr_drum_at(D_KICK, at)) cv_rect(x, y + 15, 9, 6, c);
                if (gr_drum_at(D_SNARE, at) > 60 || gr_drum_at(D_RIM, at)) cv_rect(x, y + 8, 9, 6, off ? C_DIM : RED);
                if (gr_drum_at(D_HAT, at) || gr_drum_at(D_OPEN, at)) cv_rect(x, y + 3, 9, 3, off ? C_DIM : C_GRAY);
            } else if (i == L_DUST) {
                cv_rect(x + (s * 5) % 7, y + 6 + (s * 7) % 11, 2, 2, off ? C_LINE : C_GRAY);
            } else {
                int n = gr_note_at(i, at);
                if (n) cv_rect(x, y + 17 - (n - (i == L_BASS ? 28 : i == L_KEYS ? 48 : 62)) % 34 / 2, 9, 4, c);
            }
        }
    }
    cv_blit(0, 38);
    cv_begin(240, 62, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    for (i = 0; i < 4; i++) {
        int lo, hi, x = 8 + i * 58;
        const uint8_t *p = knob(ui.page, i, &lo, &hi);
        if (!p) continue;
        cv_text(x, 7, &FONT_XS, KN[ui.page][i], C_GRAY);
        knob_text(ui.page, i, t);
        cv_text(x, 20, &FONT_B, t, BONE);
        cv_rect(x, 46, 50, 3, C_LINE);
        if (ui.page == PG_GLOBAL && i == 3) { lo = 0; hi = 4; }
        cv_rect(x, 46, 50 * (*p - lo) / (hi - lo), 3, RED);
    }
    cv_blit(0, 178);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = 1;
}
void app_frame(void)
{
    static int last = -2, last_part = -2;
    int s = gr_step(), p = gr_export_part();
    input();
    if (ann_on() && ann_where()) {
        char t[64] = APP_NAME ". ";
        cat(t, STYLE[set.now.style]); cat(t, ". "); cat(t, LAY[set.lay]);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
    if (ui.msg_until && plat_ms() >= ui.msg_until) { ui.msg_until = 0; ui.redraw = 1; }
    if (s != last || p != last_part) { last = s; last_part = p; ui.redraw = 1; }
    if (ui.redraw) { ui.redraw = 0; draw(); }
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
    else if (!strcmp(what, "seed")) *got = (int)(set.now.seed[L_DRUM] & 0xFFFFFFu);
    else if (!strcmp(what, "dirty")) *got = ui.dirty;
    else return 0;
    return 1;
}
#endif
