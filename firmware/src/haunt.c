/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 3.2: HAUNT (HOME > HAUNT). A note deleted from a step leaves a ghost. With HAUNT up, a ghost now and then
 * sounds again where it was: late, very quiet, short. This file is the ghosts and how they sound (the audio ISR, seq.c);
 * haunt_ui.c finds the deleted notes and has the page.
 * A delete stays a delete. The ghosts live in gh[] alone: nothing here ever writes a step, so no ghost is in a pattern, a
 * project, a backup, the automation or on MIDI OUT. HAUNT is 0 at every power-on, and at 0 nothing below plays or draws
 * a random number: every sample is as without this file.
 * A ghost gives way to everything: it takes no voice from a note, does not play a note that sounds already, nor on a
 * MONO / LEGATO / UNISON track while a note is held, and a real note on its track sends it off (haunt_real). */
typedef struct { uint8_t note[4], n, hit; } gh_step_t;
static gh_step_t gh[NTRK][NSTEP] __attribute__((section(".pool")));     /* the ghosts: a step's notes, its drum hits */
static struct {
    volatile uint8_t amt;                    /* HAUNT 0..100: how often, and a little how loud */
    uint8_t busy;                            /* haunt_play is starting notes (haunt_real lets them) */
    uint16_t vox[NTRK];                      /* the voices a ghost sounds on (voice.c: an engine with its own envelopes) */
    struct {
        uint8_t wait[5], nw;                 /* the notes to come, .. */
        uint8_t snd[5], ns;                  /* .. and those sounding */
        uint8_t vel;
        uint32_t in, off;                    /* samples until they start; until they end */
        uint32_t gate;
    } t[NTRK];
} hn;

static void trk_note_on(track_t *t, uint32_t note, uint32_t vel);
static void trk_note_off(track_t *t, uint32_t note);
static uint32_t trk_nvoice(const track_t *t);
static uint32_t trk_vmode(const track_t *t);
static uint32_t voices_busy(void);

/* the step plays nothing: a ghost may (a tie is a note held on) */
static int gh_empty(const step_t *s) { return s->time == ST_REST || (s->time == ST_NOTE && !s->n); }

/* the ghosts of track ti go quiet (their release; what was still to come does not) */
static __attribute__((noinline)) void haunt_hush(uint32_t ti)
{
    uint32_t i, n = hn.t[ti].ns;
    hn.t[ti].ns = hn.t[ti].nw = 0;
    for (i = 0; i < n; i++)
        trk_note_off(&trk[ti], hn.t[ti].snd[i]);
}
/* voice.c trk_note_on: a real note comes on track ti. A track with one voice: the ghost off first (it must not win the
 * note priority, nor be glided from). Else: the same note is the real one's now, its end too */
static __attribute__((noinline)) void haunt_real(uint32_t ti, uint32_t note)
{
    uint32_t i, k = 0;
    if (hn.busy)
        return;
    if (trk_vmode(&trk[ti]) != V_POLY) {
        haunt_hush(ti);
        return;
    }
    for (i = 0; i < hn.t[ti].ns; i++)
        if (hn.t[ti].snd[i] != note)
            hn.t[ti].snd[k++] = hn.t[ti].snd[i];
    hn.t[ti].ns = (uint8_t)k;
}
/* the notes waiting start now, those that disturb nothing */
static __attribute__((noinline)) void haunt_play(uint32_t ti)
{
    track_t *t = &trk[ti];
    uint32_t i, j, nw = hn.t[ti].nw, np = trk_nvoice(t), mono = trk_vmode(t) != V_POLY;
    hn.t[ti].nw = 0;
    haunt_hush(ti);
    if (t->p[P_MUTE] || t->xf_on || t->eng_req != t->engine)
        return;
    for (i = 0; i < nw && i < 5u; i++) {
        uint32_t note = hn.t[ti].wait[i], nfree = 0, held = 0, was = 0;
        for (j = 0; j < NVOICE; j++) {
            const voice_t *v = &t->v[j];
            nfree += j < np && !v->active;
            held |= v->gate;
            if (v->active && ENGINES[t->engine] == &ENG_DRUM)               /* (a drum still ringing is not cut, nor a hat) */
                was |= drum_lane(v->note) == drum_lane(note) || (drum_lane(note) - 3u < 2u && drum_lane(v->note) - 3u < 2u);
            else
                was |= v->active && v->note == note && !((hn.vox[ti] >> j) & 1u);
        }
        if (was || !nfree || voices_busy() >= NVOICE || (mono && (held || t->nmono)))
            continue;
        hn.busy = 1;                                    /* (bloom.c too: the room does not lean back for a ghost) */
        trk_note_on(t, note, hn.t[ti].vel);
        hn.busy = 0;
        hn.t[ti].snd[hn.t[ti].ns++] = (uint8_t)note;
        for (j = 0; j < NVOICE; j++)
            if (t->v[j].active && t->v[j].gate && t->v[j].note == note)
                hn.vox[ti] |= (uint16_t)(1u << j);
    }
    hn.t[ti].off = hn.t[ti].gate;
}
/* seq.c seq_tick, every block: n samples on */
static __attribute__((noinline)) void haunt_run(uint32_t ti, uint32_t n)
{
    if (hn.t[ti].ns) {
        if (hn.t[ti].off <= n)
            haunt_hush(ti);
        else
            hn.t[ti].off -= n;
    }
    if (hn.t[ti].nw) {
        if (hn.t[ti].in <= n)
            haunt_play(ti);
        else
            hn.t[ti].in -= n;
    }
}
/* seq.c seq_tick: step idx of track t begins (its notes have been played). HAUNT is over 0 and no song runs */
static __attribute__((noinline)) void haunt_step(track_t *t, uint32_t ti, uint32_t idx, uint32_t period)
{
    const gh_step_t *g = &gh[ti][idx & (NSTEP - 1u)];
    const step_t *s = &t->step[idx & (NSTEP - 1u)];
    uint32_t i, n = 0, hit = ENGINES[t->engine] == &ENG_DRUM ? g->hit & (uint8_t)~s->hit : 0u, amt = hn.amt, r;
    if (!g->n && !hit)
        return;
    r = rng();
    if (r % 100u >= amt)                       /* (HAUNT 100: every time round) */
        return;
    if (gh_empty(s))
        for (i = 0; i < g->n && i < 4u; i++)
            hn.t[ti].wait[n++] = g->note[i];
    if (hit) {                                 /* (one lane of them) */
        for (i = (r >> 8) % NLANE; !((hit >> i) & 1u); i = (i + 1u) % NLANE)
            ;
        hn.t[ti].wait[n++] = DRUM_LANE_NOTE[i];
    }
    hn.t[ti].nw = (uint8_t)n;
    hn.t[ti].in = period * (6u + (r >> 12) % 40u) / 128u;               /* late: 5 .. 35 % of a step */
    hn.t[ti].gate = period * (40u + (r >> 18) % 50u) / 128u;
    hn.t[ti].vel = (uint8_t)(10u + amt / 6u + (r >> 25) % 6u);          /* 10 .. 31 (a step's: 96) */
}
