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

/* everything that makes a loop: small, so it is what a memory saves */
typedef struct {
    uint32_t gseed, seed[NLAY];
    uint8_t style, bars, bpm, swing;     /* swing 50..66 % */
    uint8_t rec, pitch;                  /* the record; 0..24, 12 = as pressed */
    uint8_t timb[NLAY], level[NLAY], mute, lock;
    uint8_t cut, drive, echo, room, attack, length, width, wow, flutter, trem, chop, repeat, reverse, holes, start, tune, locut;
    uint8_t ed[NSLOTS];                  /* the player's own slots: slice | PL_x << 4 | repeats (0 1, 1 2, 2 4) << 6; 0xFF = made by the seed */
} loop_t;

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
/* the keys. note: L_LOOP slice | backwards << 4 | (octave + 2) << 5; others a MIDI note; L_DUST stops the tape */
void gr_live(int lay, int note, int vel);
void gr_live_irq(int lay, int note, int vel);
void gr_panic(void);
void gr_render(float *lr, uint32_t n);   /* stereo, within -1..1 */
