/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.3: MUTATE (HOME > MUTATE), the sequencer's side (the audio ISR); mutate_ui.c makes the variations and has the
 * page. As with ANSWER, one being heard is not in the tracks: the sequencer reads its copy instead (play_steps). LEN is the
 * track's own, so a copy can be changed for another, or for the track's steps, at any moment: the next step comes from it.
 * Three copies: the one heard, the one before it, and the one being written, which is never the one that plays. */
static step_t mu_buf[3][NTRK][NSTEP] __attribute__((section(".pool")));
static struct {
    volatile uint8_t on;                     /* the tracks (bits) whose copy plays */
    volatile uint8_t play;                   /* the copy, 0..2 */
} mu;
static int mu_plays(const track_t *t) { return (mu.on >> (uint32_t)(t - trk) & 1u) && !chain.running; }
