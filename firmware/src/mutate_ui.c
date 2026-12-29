/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.3: HOME > MUTATE (after ANSWER), variations of the rhythm of what plays: ANSWER changes a melody, this what is
 * where. White key 1 NEW: another variation, always of the tracks' own steps; 2 BACK: the one before (again: this one);
 * 3 MINE: the own steps, to compare (again: the variation). KNOB 1 AMOUNT, KNOB 2 the selected track or ALL (those with
 * notes; never a drum track), KNOB 3 TO: HERE, or the next empty pattern (hold.c). OCT+ keeps the one heard; nothing is
 * written before. OCT-: the variation goes; again, once some were kept HERE: the steps as they were before the first of
 * them. SAVE held takes the last of these back (all the tracks at once: not undo_swap's single one).
 * A pitch is never changed: a note that is added is one of the note before it. LEN, the sounds, QUANTIZE, NUDGE and what
 * HAND does stay out of it. Up to AMOUNT 50 the first step and every ACC note stay as and where they are. */
static struct {
    uint8_t have;                                       /* a variation is there (heard, or MINE is) */
    uint8_t mask;                                       /* .. of these tracks */
    uint8_t cur, prev;                                  /* mu_buf[]: it, and the one before + 1 (0 none) */
    uint8_t mine;                                       /* the own steps are heard */
    uint8_t amt, all, bank;                             /* KNOB 1 (0: 35, at power-on), 2, 3 */
    uint8_t sel, swaps;                                 /* the track and pb.swaps as it was made */
    uint8_t kept, undo, undo_kept;                      /* mu_orig holds; mu_undo holds; `kept` before that */
} mw __attribute__((section(".pool")));
static chain_pattern_t mu_orig __attribute__((section(".pool")));   /* the steps and locks before the first keep */
static chain_pattern_t mu_undo __attribute__((section(".pool")));   /* .. before the last keep or restore */

static void mutate_undone(void) { mw.undo = 0; }         /* (mu_undo is something else now: hold.c) */
static int mutate_on(void) { return !ui.home && cur_page()->graph == GR_MUTATE; }
static int mutate_keys_on(void) { return mutate_on() && !ui.menu && !ui.confirm && !ui.layer; }
static uint32_t mutate_amt(void) { return mw.amt ? mw.amt : 35u; }
static int mu_note(const step_t *s) { return s->time == ST_NOTE && s->n; }
static int mu_free(const step_t *s) { return s->time == ST_REST || (s->time == ST_NOTE && !s->n && !s->hit); }
static uint32_t mu_len(const track_t *t) { return (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP); }
static uint32_t mu_count(const step_t *d, uint32_t len)
{
    uint32_t i, n = 0;
    for (i = 0; i < len; i++)
        n += mu_note(&d[i]) != 0;
    return n;
}
static uint32_t mu_held(const step_t *d, uint32_t i, uint32_t len)   /* the steps of the note at i, its ties too */
{
    uint32_t e = i + 1u;
    while (e < len && d[e].time == ST_TIE)
        e++;
    return e - i;
}
static uint32_t mu_pick(const step_t *d, uint32_t len, uint32_t n)   /* one of the n notes: its step */
{
    uint32_t i, k = an_rnd(n);
    for (i = 0; i + 1u < len; i++)
        if (mu_note(&d[i]) && !k--)
            break;
    return i;
}
/* a variation of track t's own steps: about one change for every 80 / a notes (a: AMOUNT) */
static void mutate_make(step_t *d, const track_t *t, uint32_t a)
{
    uint32_t len = mu_len(t), n0 = mu_count(t->step, len), m = 1u + n0 * a / 80u, i, j, k, L, r, n;
    memcpy(d, t->step, sizeof t->step);
    for (m = m > 24u ? 24u : m; m; m--) {
        n = mu_count(d, len);
        i = mu_pick(d, len, n);
        L = mu_held(d, i, len);
        r = an_rnd(16);
        if (a >= 40u && an_rnd(100) < (a - 40u) / 4u + 2u)
            r = 16;
        if ((r < 5u || r > 6u) && r != 16u && (!i || (d[i].flags & SF_ACCENT)) && an_rnd(100) >= (a > 50u ? (a - 50u) * 2u : 0u))
            continue;                                   /* (the ones that carry the rhythm) */
        if (r < 5u) {                                   /* a softer note in a gap, or on a held one: the note before it, */
            for (k = 0; k < 6u; k++) {                  /* on a free step, best next to another */
                j = an_rnd(len);
                if (j && (mu_free(&d[j]) ? k > 2u || !mu_free(&d[j - 1u]) || !mu_free(&d[(j + 1u) % len]) : a >= 30u && d[j].time == ST_TIE))
                    break;
            }
            if (k == 6u || n >= n0 + 1u + n0 * a / 100u)
                continue;
            for (k = j; !mu_note(&d[k]); k = (k + len - 1u) % len)
                ;
            L = d[k].note[an_rnd(d[k].n < 4u ? d[k].n : 4u)];
            step_clear(&d[j]);
            d[j].time = ST_NOTE;
            d[j].n = 1;
            d[j].note[0] = (uint8_t)L;
            d[j].vel = an_rnd(3) ? SOFT_VEL : 76u;
        } else if (r < 7u) {                            /* louder, softer: never the ACC away below 50 */
            if ((d[i].flags & SF_ACCENT) && a <= 50u)
                continue;
            k = step_soft(&d[i]) ? 0u : d[i].flags & SF_ACCENT ? 2u : 1u;
            k = (k + 1u + an_rnd(2)) % 3u;
            d[i].flags = (uint8_t)((d[i].flags & ~SF_ACCENT) | (k == 2u ? SF_ACCENT : 0u));
            d[i].vel = k ? 96u : SOFT_VEL;
        } else if (r < 9u) {                            /* a gap */
            if (n > 1u && n * 200u > n0 * (130u - a))
                an_drop(d, i, len);
        } else if (r < 12u) {                           /* the note, as long as it is, a step or two aside */
            static step_t c[NSTEP] __attribute__((section(".pool")));
            int32_t s = (int32_t)i + (an_rnd(2) ? 1 : -1) * (int32_t)(1u + (a >= 60u ? an_rnd(2) : 0u));
            if (s < 0 || s + (int32_t)L > (int32_t)len)
                continue;
            for (j = 0; j < L && ((uint32_t)s + j - i < L || mu_free(&d[(uint32_t)s + j])); j++)
                ;
            if (j < L)
                continue;
            memcpy(c, &d[i], L * sizeof *c);
            for (j = 0; j < L; j++)
                step_clear(&d[i + j]);
            memcpy(&d[s], c, L * sizeof *c);
        } else if (r < 14u) {                           /* held half as long, or into the gap after it */
            if (L > 1u && an_rnd(2))
                for (j = i + (L + 1u) / 2u; j < i + L; j++)
                    step_clear(&d[j]);
            else if (i + L < len && mu_free(&d[i + L])) {
                step_clear(&d[i + L]);
                d[i + L].time = ST_TIE;
            }
        } else if (r < 16u) {                           /* twice in its step (three times), or once again */
            if (L == 1u)
                step_set_ratchet(&d[i], step_ratchet(&d[i]) > 1u ? 1u : a >= 60u ? 2u + an_rnd(2) : 2u);
        } else {                                        /* a beat heard again where another was */
            uint32_t u = len >= 32u && an_rnd(2) ? 8u : 4u, b = len / u;
            if (b < 2u)
                continue;
            k = an_rnd(b);
            j = 1u + an_rnd(b - 1u);
            if (mu_count(&d[k * u], u))
                memcpy(&d[j * u], &d[k * u], u * sizeof *d);     /* (k == j: as it is) */
        }
    }
    for (i = 0; i < len; i++) {                         /* a tie with nothing before it to hold (step 1: the loop's end) */
        const step_t *w = &d[(i + len - 1u) % len];
        if (d[i].time == ST_TIE && !mu_note(w) && w->time != ST_TIE)
            step_clear(&d[i]);
    }
}

/* the variation goes: the tracks play their own steps */
static void mutate_end(void)
{
    mu.on = 0;
    mw.have = mw.mine = mw.prev = 0;
}
static void mutate_forget(void)                         /* other music: nothing to go back to */
{
    mutate_end();
    mw.kept = mw.undo = 0;
}
static void mutate_tick(void)
{
    if (pb.swaps != mw.swaps) {
        mw.swaps = pb.swaps;
        mutate_forget();
    }
    if (mw.have && (!mutate_on() || (!mw.all && song.sel != mw.sel) || chain_busy() || (song.rec && song.playing)))
        mutate_end();
}
static void mutate_play(void)                           /* what is heard now */
{
    mu.play = mw.cur;
    RING_PUBLISH();
    mu.on = mw.mine ? 0u : mw.mask;
}
static void mutate_new(void)
{
    uint32_t i, k, c, m = 0;
    ui.act = 4u;                                        /* (KEEP ready) */
    if (chain_busy() || (song.rec && song.playing)) {
        ui_message(chain_busy() ? "STOP THE SONG FIRST" : "STOP RECORDING FIRST");
        return;
    }
    if (!mw.all && drum_track(TSEL)) {
        ui_message("NOT FOR DRUMS");
        return;
    }
    for (i = 0; i < NTRK; i++)
        if ((mw.all || i == song.sel) && !drum_track(&trk[i]) && mu_count(trk[i].step, mu_len(&trk[i])))
            m |= 1u << i;
    if (!m) {
        ui_message("PUT IN NOTES FIRST");
        return;
    }
    if (!mw.kept)
        pb_capture(&mu_orig);
    if (m != mw.mask)
        mw.have = mw.prev = 0;
    for (c = 0; c < 2u && ((mw.have && c == mw.cur) || c + 1u == mw.prev || (mu.on && c == mu.play)); c++)
        ;
    for (i = 0; i < NTRK; i++) {
        uint32_t z = sizeof trk[i].step;
        if (!(m >> i & 1u)) {
            memcpy(mu_buf[c][i], trk[i].step, z);
            continue;
        }
        for (k = 0; k < 16u; k++) {                     /* another than the own steps, the last and the one before */
            mutate_make(mu_buf[c][i], &trk[i], k < 8u ? mutate_amt() : 100u);
            if (memcmp(mu_buf[c][i], trk[i].step, z) && !(mw.have && !memcmp(mu_buf[c][i], mu_buf[mw.cur][i], z)) &&
                !(mw.prev && !memcmp(mu_buf[c][i], mu_buf[mw.prev - 1u][i], z)))
                break;
        }
    }
    mw.prev = mw.have ? (uint8_t)(mw.cur + 1u) : 0u;
    mw.cur = (uint8_t)c;
    mw.mask = (uint8_t)m;
    mw.have = 1;
    mw.mine = 0;
    mw.sel = song.sel;
    kept_idea.undo = 0;
    mutate_play();
    if (!song.playing)
        ui_message("PLAY TO HEAR IT");
}
static void mutate_keys(uint32_t notes)
{
    uint32_t k;
    for (k = 0; k < 27u && !(notes >> k & 1u); k++)
        ;
    if (k == 27u || key_black(k) || key_place(k) > 2u)
        return;
    k = key_place(k);
    ui.force = 1;
    if (!k) {
        mutate_new();
        return;
    }
    if (!mw.have || (k == 1u && !mw.prev)) {
        ui_message(mw.have ? "NONE BEFORE IT" : "KEY 1 FIRST");
        return;
    }
    if (k == 1u) {
        uint32_t c = mw.cur;
        mw.cur = (uint8_t)(mw.prev - 1u);
        mw.prev = (uint8_t)(c + 1u);
        mw.mine = 0;
    } else {
        mw.mine ^= 1u;
    }
    mutate_play();
}
static uint32_t mutate_leds(uint32_t *glow)             /* lit: what is heard; glowing: the keys that do something */
{
    uint32_t k, m = 0;
    *glow = 0;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_black(k) ? 9u : key_place(k);
        if (p < 3u) {
            *glow |= (uint32_t)(!p || (mw.have && (p == 2u || mw.prev))) << k;
            m |= (uint32_t)(mw.have && p == (mw.mine ? 2u : 0u)) << k;
        }
    }
    return m;
}
/* the steps and the automation of q become the live ones (LEN, DIV, SWING, GATE and QUANTIZE stay) */
static void mutate_put(const chain_pattern_t *q)
{
    uint32_t i, f = motion_guard();
    if (kept_idea.had)                                  /* (mu_undo held what SEANCE replaced) */
        kept_idea.had = kept_idea.undo = 0;
    haunt_same();                                       /* (what it replaces leaves no ghosts) */
    for (i = 0; i < NTRK; i++) {
        motion_restore(&trk[i]);
        memcpy(trk[i].step, q->step[i], sizeof trk[i].step);
    }
    motion = q->motion;
    motion_unguard(f);
    seq_heard_forget();
    undo.trk = 0;                                       /* (SAVE held: this, until something else is done) */
    sync_reload = 1;
    ui.force = 1;
}
/* a step of the variation with no note any more keeps no lock */
static void mutate_unlock(chain_pattern_t *q)
{
    uint32_t i, n = 0;
    for (i = 0; i < q->motion.count; i++) {
        const motion_event_t *e = &q->motion.event[i];
        if ((e->param & MOTION_LOCK) && (mw.mask >> (e->place >> 6) & 1u) && q->step[e->place >> 6][e->place & 63u].time == ST_REST)
            continue;
        q->motion.event[n++] = *e;
    }
    memset(q->motion.event + n, 0, (MOTION_MAX - n) * sizeof q->motion.event[0]);
    q->motion.count = (uint8_t)n;
}
static void mutate_keep(void)                           /* OCT+ */
{
    chain_pattern_t *q = &kept_idea.next;
    uint32_t i;
    if (!mw.have || mw.mine) {
        ui_message(mw.have ? "THIS ONE IS YOURS" : "KEY 1 FIRST");
        return;
    }
    if (mw.bank && hold_room() >= PB_N) {
        ui_message("NO EMPTY PATTERN");
        return;
    }
    pb_capture(q);
    if (!mw.bank)
        mu_undo = *q;
    for (i = 0; i < NTRK; i++)
        if (mw.mask >> i & 1u)
            memcpy(q->step[i], mu_buf[mw.cur][i], sizeof q->step[i]);
    mutate_unlock(q);
    if (mw.bank) {
        hold_send();
        return;
    }
    mutate_put(q);
    mutate_end();
    mw.undo_kept = mw.kept;
    mw.undo = mw.kept = 1;
    kept_idea.undo = 0;
    ui_message("KEPT");
    str_cpy(ui.msg2, "[SAVE] HOLD TO UNDO", sizeof ui.msg2);
}
static void mutate_original(void)                       /* OCT- */
{
    if (mw.have) {
        mutate_end();
        ui_message(mw.kept ? "AS YOU KEPT IT" : "YOUR ORIGINAL");
        if (mw.kept)
            str_cpy(ui.msg2, "[OCT-] ORIGINAL", sizeof ui.msg2);
    } else if (mw.kept && !chain_busy()) {
        pb_capture(&mu_undo);
        mutate_put(&mu_orig);
        mw.undo_kept = 1;
        mw.undo = 1;
        mw.kept = 0;
        ui_message("YOUR ORIGINAL");
        str_cpy(ui.msg2, "[SAVE] HOLD TO UNDO", sizeof ui.msg2);
    } else {
        ui_message("THIS ONE IS YOURS");
    }
}
/* SAVE held, on any page, while the last thing done was a keep or a restore: it and what was before change places */
static int mutate_back(void)
{
    chain_pattern_t *q = &kept_idea.next;
    uint32_t k = mw.undo_kept;
    if (!mw.undo || undo.trk || ui.confirm)
        return 0;
    mutate_end();
    pb_capture(q);
    mutate_put(&mu_undo);
    mu_undo = *q;
    mw.undo_kept = mw.kept;
    mw.kept = (uint8_t)k;
    ui_message("UNDO/REDO");
    return 1;
}
static void mutate_knob(uint32_t slot, int32_t s)
{
    if (slot == 0u) {
        mw.amt = (uint8_t)clamp((int32_t)mutate_amt() + s, 1, 100);
    } else if (slot == 1u && mw.all != (s > 0)) {
        mw.all = s > 0;
        mutate_end();                                   /* (other tracks) */
    } else if (slot == 2u) {
        mw.bank = hold_turn(mw.bank, s);
    }
}
