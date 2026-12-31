/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* SEQ > BANKS (PATTERN BANKS, banks.c): the first four black keys pick the bank A..D shown, the 16 white keys its
 * patterns. A key loads its pattern: stopped at once, playing at the end of the loop, pressed again while it waits at the
 * next step. 4.4.1: an empty one too, blank, to write in; stopped with steps not saved, it asks first (CF_BANK_LEAVE).
 * KNOB 2 only picks (KNOB 4 SAVE is picked when the page opens: OCT+ saves the live steps there, a copy).
 * KNOB 1 BANK, KNOB 2 (PRESETS) PAT, KNOB 3 ERASE, KNOB 4 SAVE; saves and erases while stopped.
 * SAVE held here: back to the last steps that were never saved. The keys never sound here (seq.c: song.grid 6).
 * MENU > MIDI > PATTERN CH: the channel its program changes come on (any page). */
#define ui_pch (favorites.factory[15][9])     /* 0 = the default (9), 1..16, 17 OFF; anything else: the default */
#define PCH_DEF 9u                            /* (not the P-6's own channels 4 11 15 16, nor 1..8, the tracks') */
#define PCH_N 17u
static uint32_t pch_get(void) { return ui_pch == 17u ? 0u : ui_pch >= 1u && ui_pch <= 16u ? ui_pch : PCH_DEF; }   /* 0 OFF */
static void pch_put(uint32_t v) { ui_pch = (uint8_t)(!v ? 17u : v == PCH_DEF ? 0u : v); }
static int bank_used(uint32_t id);
static uint32_t bank_fetch(uint32_t id, chain_pattern_t *q);
static uint32_t bank_write(uint32_t id, const chain_pattern_t *q);

static uint8_t bk_sel;                        /* the pattern picked, 0..63 */
static uint32_t bk_sig;                       /* the live sequences as they were loaded or saved (bank_sig), 0 never */
static uint8_t bk_edited;                     /* the live steps differ from their pattern (looked at twice a second) */
static uint8_t bk_swaps, bk_from_keep;        /* pb.swaps last seen; what waits is the unsaved work coming back */

static uint8_t bk_to, bk_had;                 /* CF_BANK_LEAVE: the pattern asked for; the one to save in held something */

static int bank_keys_on(void)
{
    return GB_BANKS && !ui.home && !ui.menu && !ui.confirm && !ui.layer && cur_page()->graph == GR_BANKS;
}
static uint32_t bank_sig(void)
{
    uint32_t i, h = 2166136261u;
    for (i = 0; i < NTRK; i++) {
        int16_t q = trk[i].p[P_SQNT];
        h = fnv(fnv(fnv(h, trk[i].step, sizeof trk[i].step), &trk[i].p[P_SLEN], 4u * sizeof q), &q, sizeof q);
    }
    h = fnv(h, motion.event, motion.count * sizeof motion.event[0]);
    return (h ^ motion.on) | 1u;
}
static int bank_blank(void)                   /* no notes on any track: nothing to lose */
{
    uint32_t i;
    for (i = 0; i < NTRK && seq_is_empty(&trk[i]); i++)
        ;
    return i == NTRK;
}
static int bank_dirty(void) { return !bank_blank() && bank_sig() != bk_sig; }   /* notes that are not saved */
/* the question was about other music (a project, a program change): it goes, unanswered */
static void bank_unask(void)
{
    if (ui.confirm == CF_BANK_LEAVE) {
        ui.confirm = 0;
        ui.force = 1;
    }
}
/* the live sequences are something else now (a project, a scene, DREAM): no pattern's, not saved in one */
static void mutate_forget(void);                       /* (mutate_ui.c) */
static void seance_forget(void);                       /* (seance_ui.c) */
static void bank_forget(void)
{
    bank_unask();
    mutate_forget();
    seance_forget();
    haunt_forget();                                /* GRAVEDRIFT 3.2: other music, no ghosts of the old */
    pb.armed = PB_IDLE;
    pb.cur = pb.next = PB_NONE;
    bk_sig = 0;
}
/* the start-up piece plays: that is pattern A01, while nothing is saved there (bank_store.c gives it: bank_stored) */
static int bank_stored(uint32_t id);
static void bank_name(char *b, uint32_t id)            /* "A01" */
{
    b[0] = (char)('A' + id / PB_PATS);
    b[1] = (char)('0' + (id % PB_PATS + 1u) / 10u);
    b[2] = (char)('0' + (id % PB_PATS + 1u) % 10u);
    b[3] = 0;
}
static void bank_say(uint32_t id, const char *what)
{
    char b[24];
    bank_name(b, id);
    str_cpy(b + 3, what, sizeof b - 3u);
    ui_say(b, "");
}
/* the track the switch waits for: the longest loop of those with notes; `step`: the shortest step */
static uint32_t bank_clock(int step)
{
    uint32_t i, best = 0, bv = 0;
    for (i = 0; i < NTRK; i++) {
        uint32_t d = div_samples((uint32_t)trk[i].p[P_SDIV]) / 16u, v = step ? 0xFFFFFFFFu - d : d * (uint32_t)trk[i].p[P_SLEN];
        if (!seq_is_empty(&trk[i]) && v > bv) {
            bv = v;
            best = i;
        }
    }
    return best;
}
/* chain.source[0] holds pattern id: in at `when` (stopped: now) */
static void bank_arm(uint32_t id, uint32_t when)
{
    uint32_t f;
    pb.dirty = (uint8_t)bank_dirty();
    pb.next = (uint8_t)id;
    pb.clk = (uint8_t)bank_clock(when == PB_AT_STEP);
    RING_PUBLISH();
    if (transport_busy()) {
        pb.armed = (uint8_t)when;
        return;
    }
    f = motion_guard();
    pb_swap(0);
    motion_unguard(f);
}
/* .. and an empty one as it opens (4.4.1): no notes, no automation, the tracks' lengths and timing as they are */
static void bank_new(chain_pattern_t *q)
{
    uint32_t i, j;
    pb_capture(q);
    for (i = 0; i < NTRK; i++)
        for (j = 0; j < NSTEP; j++)
            step_clear(&q->step[i][j]);
    q->motion.count = 0;
    memset(q->motion.event, 0, sizeof q->motion.event);
}
/* what a swap leaves for the main loop to do (every pass, and before anything here looks at the live steps) */
static void bank_sync(void)
{
    if (bk_swaps != pb.swaps) {
        bk_swaps = pb.swaps;
        bank_unask();
        bk_sig = bk_from_keep ? 0u : bank_sig();      /* (unsaved work is unsaved again) */
        bk_edited = !bk_sig;
        bk_from_keep = 0;
        seq_heard_forget();
        undo.trk = 0;                                 /* (the undo copy is another pattern's) */
        if (pb.cur < PB_N) {
            uint32_t i;
            bk_sel = pb.cur;
            for (i = 0; i < NTRK; i++)
                pat_sig[i] = ~steps_sig(&trk[i]);     /* (the user's steps: PHRASES asks before it replaces them) */
        }
        ui.entry_open = 0;
        sync_reload = 1;
        ui.force = 1;
    }
}
static void bank_load(uint32_t id, uint32_t when, int fresh)   /* fresh: an empty one opens blank */
{
    uint32_t rc;
    bank_sync();
    if (chain_busy()) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
    if (pb.armed && pb.next == id && !bk_from_keep) {    /* it waits already: at the next step now */
        if (when == PB_AT_END) {
            pb.clk = (uint8_t)bank_clock(1);
            pb.armed = PB_AT_STEP;
        }
        return;
    }
    pb.armed = PB_IDLE;                                  /* (the ISR leaves source[0] alone from here) */
    pb.next = PB_NONE;
    RING_PUBLISH();
    bk_from_keep = 0;
    if (fresh && !bank_used(id)) {
        bank_new(&chain.source[0]);
        bank_say(id, " EMPTY");
    } else if ((rc = bank_fetch(id, &chain.source[0])) != 0) {
        bank_say(id, rc == 1u ? " EMPTY" : " DAMAGED");
        return;
    }
    bank_arm(id, when);
}
static void bank_go(uint32_t id, uint32_t when) { bank_load(id, when, 0); }   /* (a program change: an empty one is nothing) */
/* SAVE held on the page: the unsaved work a switch replaced comes back (what plays now, if unsaved, is kept instead) */
static void bank_back(void)
{
    bank_sync();
    if (chain_busy()) {
        ui_message("STOP TO UNDO");
        return;
    }
    if (!pb.kept || pb.armed) {
        ui_message(pb.armed ? "WAIT FOR THE SWITCH" : "NOTHING UNSAVED");
        return;
    }
    chain.source[0] = chain.source[PB_KEEP];
    pb.kept = 0;
    bk_from_keep = 1;
    bank_arm(pb.kept_id, PB_AT_END);
    ui_message("UNSAVED STEPS BACK");
}

/* the live steps are no pattern's as far as is known (after a power-off, a project): one saved with the very same steps? */
static int bank_same(const chain_pattern_t *q)
{
    uint32_t t, i, j;
    for (t = 0; t < NTRK; t++) {
        if (memcmp(q->timing[t], &trk[t].p[P_SLEN], sizeof q->timing[t]) || q->qnt[t] != (trk[t].p[P_SQNT] != 0))
            return 0;
        for (i = 0; i < NSTEP; i++) {
            const step_t *a = &trk[t].step[i], *b = &q->step[t][i];
            if (a->n != b->n || a->time != b->time || a->flags != b->flags || a->hit != b->hit || a->probability != b->probability ||
                ((a->n || a->hit) && (a->vel != b->vel || a->acc != b->acc)))
                return 0;
            for (j = 0; j < a->n && j < 4u; j++)
                if (a->note[j] != b->note[j])
                    return 0;
        }
    }
    return q->motion.on == motion.on && q->motion.count == motion.count &&
           !memcmp(q->motion.event, motion.event, motion.count * sizeof motion.event[0]);
}
static void bank_find(void)                           /* (stopped, no song: chain.source[1] is free) */
{
    uint32_t i;
    for (i = 0; i < PB_N; i++)
        if (bank_used(i) && !bank_fetch(i, &chain.source[1]) && bank_same(&chain.source[1])) {
            pb.cur = (uint8_t)i;
            bk_sig = bank_sig();
            return;
        }
}
/* a white key (4.4.1): pattern id, an empty one blank. Stopped, with steps not saved: "SAVE A02 FIRST?"; steps no pattern has:
 * "KEEP THIS IN A08?" (an empty one asked for) or "SAVE IN A03 FIRST?" (the bank's first empty one). Playing it never asks
 * (nothing can be saved then): SAVE held brings them back */
static void bank_press(uint32_t id)
{
    uint32_t i, at;
    int own, used = bank_used(id);
    bank_sync();
    bk_sel = (uint8_t)id;
    at = pb.cur;
    own = id == at;
    if (chain_busy()) {
        bank_go(id, PB_AT_END);                       /* (says why not) */
        return;
    }
    if (transport_busy()) {
        if (own && !used) {                           /* the new one plays already: what waited does not come */
            pb.armed = PB_IDLE;
            pb.next = PB_NONE;
        } else {
            bank_load(id, PB_AT_END, 1);
        }
        return;
    }
    if (at >= PB_N && !bank_blank()) {
        bank_find();
        at = pb.cur;
        own = id == at;
    }
    if (!bank_dirty()) {
        if (own && !used)
            bank_say(id, " EMPTY");
        else
            bank_load(id, PB_AT_END, 1);
        return;
    }
    if (at >= PB_N) {
        at = id;
        for (i = 0; i < PB_N && bank_used(at); i++)
            at = (id / PB_PATS * PB_PATS + i) % PB_N;
        if (bank_used(at)) {                          /* (all 64 are full: nowhere to ask about) */
            bank_load(id, PB_AT_END, 1);
            return;
        }
    }
    bk_to = (uint8_t)id;
    bk_had = (uint8_t)bank_used(at);
    confirm_open(CF_BANK_LEAVE, at);
}
static int bank_put(uint32_t id, int erase);
static void bank_leave(uint32_t at, int yes)          /* the answer: OCT+ saves in `at` first, OCT- does not */
{
    ui.act = 4u;
    if (bank_used(at) != bk_had) {                    /* (the editor wrote or erased it meanwhile: asked anew) */
        bank_press(bk_to);
        return;
    }
    if (yes && (!bank_put(at, 0) || at == bk_to))
        return;                                       /* (not saved: it stays; or saved right there) */
    if (bk_to == pb.cur && !bank_used(bk_to))
        return;                                       /* (a new one, its own key, NO: the steps stay) */
    bank_load(bk_to, PB_AT_END, 1);
}

/* the keys of the page (presses): black 1..4 the bank, white 1..16 the pattern */
static void bank_keys(uint32_t notes)
{
    uint32_t k;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k);
        if (!((notes >> k) & 1u))
            continue;
        if (key_black(k)) {
            if (p < PB_BANKS)
                bk_sel = (uint8_t)(p * PB_PATS + bk_sel % PB_PATS);
        } else if (p < PB_PATS) {
            bk_sel = (uint8_t)(bk_sel / PB_PATS * PB_PATS + p);
            bank_press(bk_sel);
        }
        ui.force = 1;
        return;
    }
}
static uint32_t bank_leds(uint32_t *br)               /* lit: the bank, the pattern playing; breathing: the one waiting */
{
    uint32_t k, m = 0, b = bk_sel / PB_PATS;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k);
        if (key_black(k))
            m |= (uint32_t)(p == b) << k;
        else if (b * PB_PATS + p == pb.next && pb.armed)
            *br |= 1u << k;
        else
            m |= (uint32_t)(b * PB_PATS + p == pb.cur) << k;
    }
    return m;
}
static uint32_t bank_glow(void)                       /* the keys that do something: the banks, the used patterns */
{
    uint32_t k, m = 0;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k);
        m |= (uint32_t)(key_black(k) ? p < PB_BANKS : bank_used(bk_sel / PB_PATS * PB_PATS + p)) << k;
    }
    return m;
}
static void bank_knob(uint32_t slot, int32_t s)
{
    if (slot == 0u)
        bk_sel = (uint8_t)(clamp((int32_t)(bk_sel / PB_PATS) + (s > 0 ? 1 : -1), 0, PB_BANKS - 1) * (int32_t)PB_PATS + bk_sel % PB_PATS);
    else if (slot == 1u)
        bk_sel = (uint8_t)clamp((int32_t)bk_sel + s, 0, PB_N - 1);
}
/* GRAVEDRIFT 4.5.1: the pattern on now was erased: its notes go too, and it is there blank, as an empty one opens. They are
 * kept as a switch keeps unsaved work: SAVE held brings them back (bank_back) */
static void bank_wipe(uint32_t id)
{
    uint32_t f;
    pb.armed = PB_IDLE;
    bk_from_keep = 0;
    bank_new(&chain.source[0]);
    pb.next = (uint8_t)id;
    pb.dirty = (uint8_t)(!bank_blank() || motion.count);
    RING_PUBLISH();
    f = motion_guard();
    pb_swap(0);
    motion_unguard(f);
    bank_sync();
}
/* the write itself (after the dialog, over another pattern): q = 0 erases */
static int bank_put(uint32_t id, int erase)           /* 1 done */
{
    uint32_t rc;
    if (transport_busy()) {
        ui_message("STOP TO SAVE");
        return 0;
    }
    if (!erase)
        pb_capture(&chain.source[0]);
    else if (pb.cur >= PB_N && !bank_fetch(id, &chain.source[1]) && bank_same(&chain.source[1]))
        pb.cur = (uint8_t)id;                         /* (after a power-off: the steps here are this pattern's) */
    rc = erase && !bank_stored(id) ? 0u : bank_write(id, erase ? 0 : &chain.source[0]);  
    if (rc) {
        ui_message(rc == 2u ? "PATTERN TOO FULL" : "SAVE ERROR");
        return 0;
    }
    if (erase) {
        if (pb.cur == id)
            bank_wipe(id);
    } else {
        pb.cur = (uint8_t)id;
        bk_sig = bank_sig();
        bk_edited = 0;
    }
    bank_say(id, erase ? " ERASED" : " SAVED");
    ui.force = 1;
    return 1;
}
static void bank_act(uint32_t c)                      /* OCT+: column 2 ERASE, 3 SAVE */
{
    if (transport_busy()) {
        ui_message("STOP TO SAVE");
        return;
    }
    if (c == 2u) {
        ui.act = 4u;
        if (bank_used(bk_sel))
            confirm_open(CF_BANK_ERASE, bk_sel);
        else
            bank_say(bk_sel, " EMPTY");
    } else if (bank_used(bk_sel) && bk_sel != pb.cur) {   /* over another pattern: the dialog */
        confirm_open(CF_BANK_OVR, bk_sel);
    } else {
        bank_put(bk_sel, 0);
    }
}
/* ui_input, every pass: a program change, what a swap leaves for the main loop to do */
static void bank_tick(void)
{
    uint32_t pc = pb.pc;
    pb.ch = (uint8_t)(GB_BANKS ? pch_get() : 0u);
    bank_sync();
    if (bank_keys_on() && !(ui.frame & 15u))
        bk_edited = bank_sig() != bk_sig;
    if (pb.armed)
        pb.dirty = (uint8_t)bank_dirty();             /* (steps recorded while it waits count too) */
    if (pb.armed && !transport_busy()) {              /* stopped while one waited: it goes in now */
        uint32_t f = motion_guard();
        pb_swap(0);
        motion_unguard(f);
    }
    if (pc) {
        pb.pc = 0;
        if (pc - 1u != pb.cur || pb.armed)            /* (the one playing: nothing to do) */
            bank_go(pc - 1u, PB_LATE);
    }
}
