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

enum { AR_OFF, AR_UP, AR_DOWN, AR_BOTH, AR_RANDOM, NARP };
#define NRATE 6                          /* the arpeggio's: 1/4 1/8 1/8T 1/16 1/16T 1/32 */
#define NDIV 5                           /* the tremolo's: 1/2 1/4 1/8 1/8T 1/16 */
#define NTIME 4                          /* the echo's: 1/16 1/8T 1/8 1/8 dotted */
#define L_PAD NLAY                       /* gr_live: a slice as it is */

/* everything that makes a loop: small, so it is what a memory saves */
typedef struct {
    uint32_t gseed, seed[NLAY], aseed;
    uint8_t style, bars, bpm, swing;     /* swing 50..66 % */
    uint8_t rec, pitch;                  /* the record; 0..24, 12 = as pressed */
    uint8_t timb[NLAY], level[NLAY], mute, lock;
    /* the knobs, 0..100, in a row from cut to arnd (GR_NKNOB of them) */
    uint8_t cut, vinyl, room, dist, tape, echo, locut, trem, wow, flutter, low, mid, high, width, attack, length, release;
    uint8_t chop, repeat, reverse, holes, tune, arnd;
    uint8_t start, flip;                 /* the first slice; every other bar at another pitch, 0..24, 12 = not */
    uint8_t etime, trate, arp, arate, arange;
    uint8_t ed[NSLOTS];                  /* the player's own slots: slice | PL_x << 4 | repeats (0 1, 1 2, 2 4) << 6; 0xFF = made by the seed */
} loop_t;
#define GR_NKNOB 23

void gr_init(void);
void gr_defaults(loop_t *l);
uint32_t gr_rand(uint32_t *s);
int gr_ntimb(int lay);
int gr_natural_bpm(const loop_t *l);     /* the tempo the record has at this pitch */
void gr_new(loop_t *l, uint32_t seed, int new_style_sound);   /* every layer that is not locked */
void gr_new_layer(loop_t *l, int lay, uint32_t seed);
void gr_new_arp(loop_t *l, uint32_t seed);    /* another arpeggio, and on */
uint8_t gr_slot(const loop_t *l, int slot);   /* a slot as it plays, coded as ed */
int gr_set(const loop_t *l, int restart);   /* main loop: hand a loop over; 0 = the last one is not taken yet */
void gr_play(int on);
void gr_export(void);                    /* the full loop, then each layer alone, a bar of silence between */
int gr_playing(void);
int gr_export_part(void);                /* -1 none, 0 full, 1.. layer + 1 */
int gr_step(void);                       /* 0..63, -1 stopped */
int gr_note_at(int lay, int step);       /* 1: the layer starts something there */
/* the keys: a MIDI note, 60 = the sample as it is. On L_LOOP with the loop running they move all of it while held.
 * L_PAD: slice | backwards << 4; L_DUST stops the tape */
void gr_live(int lay, int note, int vel);
void gr_live_irq(int lay, int note, int vel);
void gr_load(uint32_t pct);              /* main loop, now and then: the audio's share of the time */
float gr_meter(int k);                   /* 0..2 the low, mid and high bands, 3.. the layers: 0..1 or so */
int gr_arp_peek(const loop_t *l, int k, int *how);
int gr_arp_at(void);                     /* the note it is at, -1 none */
int gr_moved(void);                      /* semitones, the key held on the loop */
void gr_panic(void);
void gr_render(float *lr, uint32_t n);   /* stereo, within -1..1 */
