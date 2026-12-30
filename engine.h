/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1: the sampler and its bus. No platform calls: the same code runs on the FM-1 and in tests/render.c. */
#pragma once
#include <stdint.h>
#ifndef GR_BIG
#define GR_BIG                           /* where the big buffers go (the FM-1: PLAT_POOL) */
#endif
#define GR_SR 44100
#define NSLICE 16                        /* a record is two bars: sixteen slices of half a beat */
#define NSLOTS 32                        /* and a loop up to four bars of such slots, two steps each */
enum { L_LOOP, L_GHOST, L_LEAD, L_STAB, L_DUST, NLAY };
#define NTRK 4                           /* all but the dust */
enum { ST_QUEENS, ST_BUFFALO, ST_LOOP, ST_BRUTAL, NSTYLE };
enum { GH_REVERSE, GH_OCTAVE, GH_FREEZE, GH_ECHO, NGHOST };
enum { DU_VINYL, DU_TAPE, DU_RAIN, NDUST };
enum { PL_FWD, PL_REV, PL_OFF, PL_ON };  /* a slot: a slice, it backwards, silence, or the slice before goes on */

#define NDIV 5                           /* the tremolo's: 1/2 1/4 1/8 1/8T 1/16 */
#define NTIME 4                          /* the echo's: 1/16 1/8T 1/8 1/8 dotted */
#define R_FIRST R_LATE_SHOW              /* the record it starts with, the very first time */
#define PAD(slice, rev, oct) (((oct) + 1) << 5 | (rev) << 4 | (slice))         /* gr_live: a chop, backwards or not, its octave 0..4, 2 = as it is */

/* everything that makes a loop: small, so it is what a memory saves */
typedef struct {
    uint32_t gseed, seed[NLAY];
    uint8_t style, bars, bpm, swing;     /* swing 50..66 % */
    uint8_t rec, pitch;                  /* the record; 0..24, 12 = as pressed */
    uint8_t timb[NLAY], level[NLAY], mute, lock;
    /* the knobs, 0..100, in a row from cut to tune (GR_NKNOB of them) */
    uint8_t cut, vinyl, room, dist, tape, echo, locut, trem, wow, flutter, low, mid, high, width, attack, length, release;
    uint8_t chop, repeat, reverse, holes, tune;
    uint8_t start, flip;                 /* the first slice; every other bar at another pitch, 0..24, 12 = not */
    uint8_t etime, trate, shot;   /* shot: a key plays its chop to the end, held or not */
    uint8_t ed[NSLOTS];                  /* the player's own slots: slice | PL_x << 4 | repeats (0 1, 1 2, 2 4; 3 = once, a sixteenth late) << 6; 0xFF = made by the seed */
} loop_t;
#define GR_NKNOB 22

void gr_init(void);
void gr_defaults(loop_t *l);
uint32_t gr_rand(uint32_t *s);
int gr_ntimb(int lay);
int gr_natural_bpm(const loop_t *l);     /* the tempo the record has at this pitch */
void gr_new(loop_t *l, uint32_t seed, int new_style_sound);   /* every layer that is not locked */
void gr_new_layer(loop_t *l, int lay, uint32_t seed);
uint8_t gr_slot(const loop_t *l, int slot);   /* a slot as it plays, coded as ed */
int gr_set(const loop_t *l, int restart);   /* main loop: hand a loop over; 0 = the last one is not taken yet */
void gr_play(int on);
void gr_export(void);                    /* the full loop, then each layer alone, a bar of silence between */
int gr_playing(void);
int gr_export_part(void);                /* -1 none, 0 full, 1.. layer + 1 */
int gr_step(void);                       /* 0..63, -1 stopped */
int gr_note_at(int lay, int step);       /* 1: the layer starts something there */
/* the keys: L_LOOP, L_GHOST and L_STAB take a PAD, and while a chop of L_LOOP is held the loop is silent behind it; L_LEAD
 * a MIDI note; L_DUST stops the tape */
void gr_live(int lay, int note, int vel);
void gr_live_irq(int lay, int note, int vel);
void gr_load(uint32_t pct);              /* main loop, now and then: the audio's share of the time */
float gr_meter(int k);                   /* 0..2 the low, mid and high bands, 3.. the layers: 0..1 or so */
int gr_near(int *late);                  /* the slot nearest to now, and whether its second sixteenth is; -1 stopped */
void gr_click(int on);                   /* a tick at every beat, to play in time with */
int gr_pad(void);                        /* the chop held last, with its 16 for backwards; -1 none */
void gr_panic(void);
void gr_render(float *lr, uint32_t n);   /* stereo, within -1..1 */
