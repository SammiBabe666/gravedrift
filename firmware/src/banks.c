/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* PATTERN BANKS: 4 banks (A..D) of 16 patterns, switched while the music plays. A pattern is what a song takes from a
 * project (song_chain.c chain_pattern_t): the four tracks' steps, LEN DIV SWING GATE, QUANTIZE and the automation;
 * never the sounds. This file is the sequencer's side (the audio ISR); the flash is bank_store.c, the page bank_ui.c.
 *
 * The main loop decodes a pattern into chain.source[0] (free while no song runs) and arms it; the ISR swaps it in at
 * the end of the loop (pb.clk: the track with the longest loop), every track from its step 1 together. Work that was
 * never saved goes to chain.source[PB_KEEP] first, so SAVE held on the page brings it back (bank_ui.c). A song's PLAY
 * takes the four buffers (chain_prepare): what waits and what was kept is dropped.
 *
 * MIDI: program change 0..63 on the pattern channel (MENU > MIDI > PATTERN CH, any of the 16, apart from MIDI IN's
 * block) = A01..D16, the numbers the Roland P-6 uses for its 64 patterns. */
#define PB_BANKS 4u
#define PB_PATS 16u
#define PB_N (PB_BANKS * PB_PATS)
#define PB_NONE 0xFFu
#define PB_KEEP 3u                       /* chain.source[] of the unsaved work kept */
enum { PB_IDLE, PB_AT_END, PB_AT_STEP, PB_LATE };   /* pb.armed: at the loop's end, at the next step, now (a program change
                                                     * that came just after the loop began: in time with it) */
#define PB_LATE_MS 180u                  /* how far into the loop PB_LATE still counts */

/* the live sequences as a pattern (main loop, stopped; the ISR when it swaps) */
static void pb_capture(chain_pattern_t *q)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        memcpy(q->step[i], trk[i].step, sizeof q->step[i]);
        memcpy(q->timing[i], &trk[i].p[P_SLEN], sizeof q->timing[i]);
        q->qnt[i] = (uint8_t)(trk[i].p[P_SQNT] != 0);
    }
    q->motion = motion;
}
/* chain.source[0] becomes the live sequences: every track starts it from step 1, `carry` samples in */
static __attribute__((noinline)) void pb_swap(uint32_t carry)
{
    const chain_pattern_t *q = &chain.source[0];
    uint32_t i;
    an_quiet();                                        /* (GRAVEDRIFT 3.3: other music: the answer is over) */
    mu.on = 0;                                         /* (4.3: the variation too) */
    sh_stop();                                         /* (4.5: and what SEANCE plays) */
    for (i = 0; i < NTRK; i++) {
        seq_release(&trk[i]);
        motion_restore(&trk[i]);
    }
    if (pb.dirty) {
        pb_capture(&chain.source[PB_KEEP]);
        pb.kept = 1;
        pb.kept_id = pb.cur;
    }
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        memcpy(t->step, q->step[i], sizeof t->step);
        memcpy(&t->p[P_SLEN], q->timing[i], sizeof q->timing[i]);
        t->p[P_SQNT] = q->qnt[i];
        t->seq_idx = (uint16_t)(t->p[P_SLEN] - 1);
        t->seq_pos = 0x7FFFFFFFu;
        t->rat_left = t->rskip_n = t->rh_n = 0;
        t->nd_late = t->nd_early = ND_NONE;
        t->nd_fired = 0;
    }
    motion = q->motion;
    seq_heard_forget();
    pb.carry = carry;
    pb.cur = pb.next;
    pb.next = PB_NONE;
    pb.armed = PB_IDLE;
    pb.swaps++;
}
/* events_block, before the tracks' seq_tick (as chain_tick) */
static void pb_tick(uint32_t n)
{
    const track_t *t = &trk[pb.clk % NTRK];
    uint32_t length;
    if (!pb.armed || !song.playing || chain.running)
        return;
    if (t->seq_pos >= 0x7FFFFFFFu) {                   /* (PLAY in this very block: nothing has sounded yet) */
        pb_swap(0);
        return;
    }
    if (pb.armed == PB_LATE) {
        if (t->seq_idx == 0u && t->seq_pos < FS * PB_LATE_MS / 1000u) {
            pb_swap(t->seq_pos + n);
            return;
        }
        pb.armed = PB_AT_END;
    }
    if (pb.armed == PB_AT_END && t->seq_idx + 1u < (uint32_t)t->p[P_SLEN])
        return;
    length = step_samples(t, div_samples((uint32_t)t->p[P_SDIV]), t->seq_idx);
    if (t->seq_pos + n >= length)
        pb_swap(t->seq_pos + n - length);
}
