/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 3.3: ANSWER (HOME > ANSWER, where GHOULBOX's DREAM was), the sequencer's side (the audio ISR); answer_ui.c makes
 * the answers and has the page. An answer being heard is not in the track: it is a copy of the track's steps with the
 * answer after the phrase (an_buf), which the sequencer plays instead (play_steps, play_len). The track's own steps, LEN,
 * a project, a pattern, the editor and the screens never see it.
 * While playing, a new one is taken over only as a step of the phrase begins (the phrase is the same in every copy), so the
 * answer is never changed halfway and no tie loses its note. Stopped, the answer alone plays once (solo). */
static step_t an_buf[2][NSTEP] __attribute__((section(".pool")));
static struct {
    volatile uint8_t live;                   /* the track + 1 whose copy plays, 0 none */
    volatile uint8_t req;                    /* the track + 1: the other copy is ready, take it over */
    volatile uint8_t sreq, solo;             /* the track + 1 to play the answer of alone; playing it */
    uint8_t play;                            /* the copy the ISR reads */
    uint8_t p, len;                          /* the phrase's steps; the copy's length */
} an;

static int an_plays(const track_t *t) { return an.live == (uint32_t)(t - trk) + 1u && !chain.running; }
static const step_t *play_steps(const track_t *t) { return an_plays(t) ? an_buf[an.play] : mu_plays(t) ? mu_buf[mu.play][t - trk] : se_plays(t) ? mu_buf[sh.play][t - trk] : seq_steps(t); }
static int play_tight(const track_t *t) { return se_plays(t) ? sh.tight : t->p[P_SQNT]; }   /* (4.5) */
static uint32_t play_len(const track_t *t)
{
    return an_plays(t) ? an.len : se_plays(t) ? sh.len : t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u;
}
/* nothing of an answer plays any more; its own sound ends (the main loop with the interrupts off; the ISR) */
static __attribute__((noinline)) void an_quiet(void)
{
    uint32_t s = an.solo;
    an.live = an.req = an.sreq = an.solo = 0;
    if (s)
        seq_release(&trk[(s - 1u) % NTRK]);
}
/* events_block, stopped: an answer asked for: from its first step */
static __attribute__((noinline)) void an_begin(void)
{
    uint32_t ti = (an.sreq - 1u) % NTRK;
    track_t *t = &trk[ti];
    an.sreq = 0;
    if (song.playing || cin_left || an.live != ti + 1u)
        return;
    seq_release(t);
    t->seq_idx = (uint16_t)(an.p - 1u);
    t->seq_pos = 0x7FFFFFFFu;
    t->rat_left = t->rskip_n = t->rh_n = 0;
    t->nd_late = t->nd_early = ND_NONE;
    t->nd_fired = 0;
    pb.carry = 0;
    an.solo = (uint8_t)(ti + 1u);
}
/* seq_tick, before track ti goes on from step seq_idx: 1 = the answer alone is over */
static __attribute__((noinline)) int an_turn(track_t *t, uint32_t ti)
{
    if (an.req == ti + 1u && t->seq_idx < an.p) {
        an.play ^= 1u;
        an.live = (uint8_t)(ti + 1u);
        an.req = 0;
    }
    if (an.solo == ti + 1u && !song.playing && t->seq_idx + 1u >= 2u * an.p && t->seq_pos < 0x7FFFFFFFu) {
        seq_release(t);
        t->seq_pos = 0;
        an.solo = 0;
        return 1;
    }
    return 0;
}
