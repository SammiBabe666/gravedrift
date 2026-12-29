/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.5: SEANCE (HOME > SEANCE), the sequencer's side (the audio ISR); seance_ui.c fits what was played to steps and
 * has the page. Everything played on the keys or over MIDI is remembered, recording or not, on every page: the last 512 notes
 * with when each began and how long it was held (with the ARP on, the notes the arp plays, as recording takes them). Nothing
 * is rounded here: the page fits a copy, so another speed starts from what was played. In RAM: it goes at power-off.
 * Two clocks: stopped, the time itself, in blocks of CTL samples (0.73 ms); while the sequencer runs its own place, in 1/256
 * of a 1/16 since PLAY, whatever the tempo does. PLAY, STOP or a pause (4 s with no key down; running, two bars too) begin a
 * new take. Listening never writes here: what the page plays does not come through input_on. */
#define SE_N 512u                                       /* notes: twice a pattern of 64 steps x 4 */
#define SE_TAKES 48u
#define SE_HELD 0xFFFFu                                 /* .len: the key is still down */
#define SE_LONG 65000u
#define SE_PAUSE (4u * FS / CTL)
#define SE_NOPEN 24u
typedef struct { uint32_t at; uint16_t len; uint8_t note, vel; } se_ev_t;   /* bit 7 of note, vel: the track's two bits */
typedef struct {
    uint32_t first;                                     /* its first note (se.w as it came) */
    int32_t org;                                        /* running: where the track's loop had begun */
    uint16_t loop;                                      /* .. and its length in 1/16 */
    uint8_t run;
} se_take_t;
_Static_assert(sizeof(se_ev_t) == 8u, "512 notes in 4 KB");
static struct {
    se_ev_t ev[SE_N];
    se_take_t take[SE_TAKES];
    struct { uint32_t id, blk; } open[SE_NOPEN];        /* the notes held: their number, when they began */
    volatile uint32_t w, tw;                            /* notes and takes so far: number i is at i % SE_N, % SE_TAKES */
    volatile uint32_t blk, endb;                        /* the time, and when the last key went down or up, in blocks */
    uint32_t rem, end, bar;                             /* .. on the take's clock; bars since PLAY */
    volatile uint8_t nopen;
    uint8_t run, brk;                                   /* the sequencer runs; the next note begins a take */
} se __attribute__((section(".pool")));
static uint32_t se_trk(const se_ev_t *e) { return (uint32_t)(e->note >> 7) | (uint32_t)(e->vel >> 7) << 1; }

static uint32_t se_now(int run)
{
    if (!run)
        return se.blk;
    return clk_pos == CLK_START ? 0u : (se.bar * 16u + clk_step) * 256u + clk_pos * 256u / div_samples(2);
}
static void se_close(uint32_t i)                        /* held note i ends now */
{
    uint32_t id = se.open[i].id, now = se_now(se.run);
    if (se.w - id <= SE_N) {
        se_ev_t *e = &se.ev[id % SE_N];
        uint32_t d = (int32_t)(now - e->at) > 0 ? now - e->at : 0u;
        e->len = (uint16_t)(d < SE_LONG ? d : SE_LONG);
    }
    se.end = now;
    se.endb = se.blk;
    se.open[i] = se.open[--se.nopen];
}
static __attribute__((noinline)) void se_break(void)    /* PLAY, STOP: what is held ends here, the next note is another take */
{
    while (se.nopen)
        se_close(0);
    se.brk = 1;
}
static __attribute__((noinline)) void se_quiet(uint32_t ti)     /* track ti was silenced: its notes ended */
{
    uint32_t i = 0;
    while (i < se.nopen)
        if (se.w - se.open[i].id <= SE_N && se_trk(&se.ev[se.open[i].id % SE_N]) != ti)
            i++;
        else
            se_close(i);
}
static __attribute__((noinline)) void se_off(uint32_t ti, uint32_t note)
{
    uint32_t i;
    for (i = 0; i < se.nopen; i++) {
        const se_ev_t *e = &se.ev[se.open[i].id % SE_N];
        if (se.w - se.open[i].id <= SE_N && (e->note & 127u) == note && se_trk(e) == ti) {
            se_close(i);
            return;
        }
    }
}
/* where track t is in its loop, in 1/256 of a 1/16 (own: its steps as they are, not what SEANCE plays of it) */
static uint32_t se_in_loop(const track_t *t, uint32_t idx, uint32_t pos)
{
    uint32_t p16 = div_samples(2), per = div_samples((uint32_t)t->p[P_SDIV]), n;
    if (pos >= 0x7FFFFFFFu)
        return 0;
    n = idx * per + pos + ((idx & 1u) ? swing_step_len(t, per, 0) - per : 0u);
    return n / p16 * 256u + n % p16 * 256u / p16;
}
static struct {                                         /* what the page plays */
    volatile uint8_t on;                                /* the tracks (bits) whose copy plays */
    volatile uint8_t play, len;                         /* the copy: mu_buf[], as MUTATE's; its steps */
    volatile uint8_t solo;                              /* stopped: it plays alone, round and round */
    volatile uint8_t straight, tight;                   /* no swing of the track's own; QUANTIZE ON */
    uint8_t idx[NTRK];                                  /* playing: where the track's own steps are meanwhile */
    uint32_t pos[NTRK];
} sh;
static int se_plays(const track_t *t) { return (sh.on >> (uint32_t)(t - trk) & 1u) && !chain.running; }

static uint32_t se_step_len(const track_t *t, uint32_t period, uint32_t idx)    /* (step_samples) */
{
    int32_t sw = sh.straight ? song.g[G_SWING] : track_swing(t);
    sw = (sw < 0 ? 0 : sw > SWING_MAX ? SWING_MAX : sw) * (int32_t)period / 250;
    return period + (uint32_t)((idx & 1u) ? -sw : sw);
}

static __attribute__((noinline)) void se_on(track_t *t, uint32_t note, uint32_t vel)
{
    uint32_t ti = trk_index(t), now = se_now(se.run), i = 0;
    se_ev_t *e;
    se_off(ti, note);
    while (i < se.nopen)                                /* (a note-off that never came) */
        if (se.blk - se.open[i].blk > SE_LONG)
            se_close(i);
        else
            i++;
    if (se.nopen == SE_NOPEN)
        se_close(0);
    if (!se.w || (!se.nopen && (se.brk || (se.blk - se.endb > SE_PAUSE && (!se.run || now - se.end > 32u * 256u))))) {
        se_take_t *k = &se.take[se.tw % SE_TAKES];
        k->first = se.w;
        k->run = se.run;
        if (se.run) {
            uint32_t loop = (uint32_t)t->p[P_SLEN] * div_samples((uint32_t)t->p[P_SDIV]), p16 = div_samples(2);
            int own = !se_plays(t);
            k->org = (int32_t)(now - se_in_loop(t, own ? t->seq_idx : sh.idx[ti], own ? t->seq_pos : sh.pos[ti]) + 128u) & ~255;
            loop = (loop + p16 / 2u) / p16;
            k->loop = (uint16_t)(loop && loop <= NSTEP ? loop : 16u);
        }
        RING_PUBLISH();
        se.tw++;
    }
    se.brk = 0;
    e = &se.ev[se.w % SE_N];
    e->at = now;
    e->len = SE_HELD;
    e->note = (uint8_t)(note | (ti & 1u) << 7);
    e->vel = (uint8_t)((vel < 127u ? vel : 127u) | (ti >> 1) << 7);
    se.open[se.nopen].id = se.w;
    se.open[se.nopen].blk = se.blk;
    RING_PUBLISH();
    se.w++;
    se.nopen++;
    se.end = now;
    se.endb = se.blk;
}
/* events_block, before the keys: the time goes on */
static void se_block(uint32_t n)
{
    se.rem += n;
    se.blk += se.rem / CTL;
    se.rem %= CTL;
    if (se.run != song.playing) {
        se_break();
        se.run = song.playing;
    }
}

/* what the page plays ends (the ISR; the main loop with the interrupts off): the sequencer goes on where it would be */
static __attribute__((noinline)) void sh_stop(void)
{
    uint32_t i;
    if (!(sh.on | sh.solo))
        return;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        if (!sh.solo && !(sh.on >> i & 1u))
            continue;
        seq_release(t);
        t->nd_late = t->nd_early = 0;
        t->rat_left = t->nd_fired = 0;
        if (!sh.solo) {
            t->seq_idx = sh.idx[i];
            t->seq_pos = sh.pos[i];
        }
    }
    sh.on = sh.solo = 0;
    solo_beat = 0;
}
/* the copy sh.play plays for the tracks of mask (main loop, the interrupts off): in time with the others while the music
 * plays; stopped, alone, from its first step (solo) */
static void sh_start(uint32_t mask, int solo)
{
    uint32_t i;
    sh_stop();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        if (!solo && !(mask >> i & 1u))
            continue;
        seq_release(t);
        motion_restore(t);
        t->nd_late = t->nd_early = 0;
        t->rat_left = t->rskip_n = t->rh_n = t->nd_fired = 0;
        sh.idx[i] = (uint8_t)t->seq_idx;
        sh.pos[i] = t->seq_pos;
        if (solo) {
            t->seq_idx = (uint16_t)(((mask >> i & 1u) ? sh.len : (uint32_t)t->p[P_SLEN]) - 1u);
            t->seq_pos = 0x7FFFFFFFu;
        } else if (t->p[P_SDIV] == 2) {
            t->seq_idx = (uint16_t)(t->seq_idx % sh.len);
        } else {                                        /* (its steps are not 1/16, the copy's are) */
            uint32_t n = se_in_loop(t, t->seq_idx, t->seq_pos);
            t->seq_idx = (uint16_t)(n / 256u % sh.len);
            t->seq_pos = clk_pos == CLK_START ? 0u : clk_pos;
        }
    }
    pb.carry = 0;
    sh.solo = (uint8_t)(solo != 0);
    RING_PUBLISH();
    sh.on = (uint8_t)mask;
}
/* seq_tick, while its copy plays: the track's own steps go by */
static __attribute__((noinline)) void sh_own(const track_t *t, uint32_t ti, uint32_t n)
{
    uint32_t per = div_samples((uint32_t)t->p[P_SDIV]), l;
    if (sh.solo)
        return;
    if (sh.pos[ti] >= 0x7FFFFFFFu)
        sh.pos[ti] = 0;
    sh.pos[ti] += n;
    while (sh.pos[ti] >= (l = swing_step_len(t, per, sh.idx[ti]))) {
        sh.pos[ti] -= l;
        sh.idx[ti] = (uint8_t)((sh.idx[ti] + 1u) % (uint32_t)(t->p[P_SLEN] > 0 ? t->p[P_SLEN] : 1));
    }
}
