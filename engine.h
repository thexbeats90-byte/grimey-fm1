/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1: the generator and the sound. No platform calls: the same code runs on the FM-1 and in tests/render.c. */
#pragma once
#include <stdint.h>

#ifndef GR_BIG
#define GR_BIG                           /* where the big buffers go (the FM-1: PLAT_POOL) */
#endif
#define GR_SR 44100
#define GR_STEPS 64                      /* 4 bars of 16 */
enum { L_KEYS, L_PAD, L_LEAD, L_HIT, L_DUST, NLAY };
#define NTRK 4                           /* the layers with notes: all but the dust */
enum { ST_QUEENS, ST_BUFFALO, ST_LOOP, ST_BRUTAL, NSTYLE };
#define NTIMB 8
#define NPROG 10

/* everything that makes a loop: small, so it is what a slot saves */
typedef struct {
    uint32_t gseed, seed[NLAY];          /* harmony, then each layer */
    uint8_t style, bars, bpm, swing;     /* swing 50..66 % */
    uint8_t root, prog;                  /* 0..11, 0..NPROG-1 */
    uint8_t timb[NLAY], level[NLAY];     /* level 0..100 */
    uint8_t mute, lock;                  /* bit per layer */
    uint8_t cut, crush, drive, wow, echo, room, chop;   /* 0..100 */
    uint8_t rsv;
} loop_t;

void gr_init(void);
void gr_defaults(loop_t *l);
uint32_t gr_rand(uint32_t *s);
void gr_new(loop_t *l, uint32_t seed, int new_style_sound);   /* every layer that is not locked */
void gr_new_layer(loop_t *l, int lay, uint32_t seed);
int gr_set(const loop_t *l, int restart);   /* main loop: hand a loop over; 0 = the last one is not taken yet */
void gr_play(int on);
void gr_export(void);                    /* the full loop, then each layer alone, a bar of silence between */
int gr_playing(void);
int gr_export_part(void);                /* -1 none, 0 full, 1.. layer + 1 */
int gr_step(void);                       /* 0..63, -1 stopped */
int gr_note_at(int lay, int step);       /* for the screen: the lowest note that starts there, 0 none */
int gr_cut_at(int step);                 /* 1: a chop starts there */
void gr_live(int lay, int note, int vel);   /* the keys, main loop: vel 0 = off */
void gr_live_irq(int lay, int note, int vel);   /* the same from the audio interrupt (MIDI) */
void gr_panic(void);
void gr_render(float *lr, uint32_t n);   /* stereo, within -1..1 */
