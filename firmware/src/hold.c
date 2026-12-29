/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.3: a pattern on its way to the next empty one of the BANKS, from ANSWER and MUTATE. Stopped, it is written at
 * once. While the music plays it cannot be (flash: the sound would stop), so it is held here and written after STOP: a
 * second later, when the last note has died away, four at most. One at a time; another asks first (CF_HOLD). It is in RAM
 * until then: switched off before STOP, it is gone. SAVE held on either page lets it go, or erases what was written. */
static struct {
    chain_pattern_t q;                                  /* the pattern (or, id 0, the scratch it is made in) */
    chain_pattern_t next;                               /* .. a second one, while the question is asked */
    uint32_t since;                                     /* fm1_ms of the STOP */
    uint8_t id;                                         /* where it goes, + 1; 0 nothing held */
    uint8_t stopped;
    uint8_t undo;                                       /* the pattern + 1 the last one went to */
    uint8_t to;                                         /* KNOB 3's pick + 1; 0: none, the bank's first empty one */
} kept_idea __attribute__((section(".pool")));
static int autosave_quiet(void);                        /* (project.c) */

/* .. nor the one opened blank and being written in (4.4.1: pb.cur, not saved yet) */
static int hold_taken(uint32_t id) { return bank_used(id) || id == pb.cur; }
/* where the next one goes: the empty pattern picked with KNOB 3, else the first empty one after it (none picked: from this
 * bank's first); PB_N: all 64 are full */
static uint32_t hold_room(void)
{
    uint32_t i, b = kept_idea.to ? kept_idea.to - 1u : bk_sel / PB_PATS * PB_PATS;
    for (i = 0; i < PB_N && hold_taken((b + i) % PB_N); i++)
        ;
    return i < PB_N ? (b + i) % PB_N : PB_N;
}
/* KNOB 3 (TO): the live steps (bank 0), then every empty pattern in turn, from this bank's first on around to the one before
 * it; never one with something in it. Returns the new `bank` */
static uint8_t hold_turn(uint32_t bank, int32_t s)
{
    uint32_t b = bk_sel / PB_PATS * PB_PATS, at, i;
    int32_t d = s > 0 ? 1 : -1;
    for (; s; s -= d) {
        if (!bank) {
            if (d < 0)
                break;
            bank = 1;
            kept_idea.to = 0;
            continue;
        }
        at = hold_room();
        if (at >= PB_N)
            return d > 0;
        i = (at + PB_N - b) % PB_N;                     /* (its place in the turn) */
        do
            i += (uint32_t)d;
        while (i < PB_N && hold_taken((b + i) % PB_N));
        if (i < PB_N)
            kept_idea.to = (uint8_t)((b + i) % PB_N + 1u);
        else if (d < 0)
            bank = kept_idea.to = 0;
    }
    return (uint8_t)bank;
}
static void hold_write(uint32_t id)
{
    uint32_t rc = bank_write(id, &kept_idea.q);
    kept_idea.id = kept_idea.stopped = 0;
    if (rc) {
        ui_message(rc == 2u ? "PATTERN TOO FULL" : "SAVE ERROR");
        return;
    }
    kept_idea.undo = (uint8_t)(id + 1u);
    bank_say(id, " SAVED");
    str_cpy(ui.msg2, "[SAVE] HOLD TO UNDO", sizeof ui.msg2);
}
/* kept_idea.next is ready: written, or held until STOP (the question about one held already: answered) */
static void hold_put(void)
{
    uint32_t id = hold_room();
    if (id >= PB_N) {
        ui_message("NO EMPTY PATTERN");
        return;
    }
    kept_idea.q = kept_idea.next;
    if (!transport_busy()) {
        hold_write(id);
        return;
    }
    kept_idea.id = (uint8_t)(id + 1u);
    kept_idea.stopped = kept_idea.undo = 0;
    bank_say(id, " AFTER STOP");
    str_cpy(ui.msg2, "[SAVE] HOLD TO UNDO", sizeof ui.msg2);
}
static void hold_send(void)
{
    if (kept_idea.id)
        confirm_open(CF_HOLD, kept_idea.id - 1u);
    else
        hold_put();
}
static int hold_page(void) { return !ui.home && (cur_page()->graph == GR_ANSWER || cur_page()->graph == GR_MUTATE); }
/* SAVE held: 1 = it was about one of these */
static int hold_back(void)
{
    uint32_t id = kept_idea.undo;
    if (!hold_page())
        return 0;
    if (kept_idea.id) {
        bank_say(kept_idea.id - 1u, " NOT SAVED");
        kept_idea.id = 0;
        return 1;
    }
    if (!id)
        return 0;
    if (transport_busy()) {
        ui_message("STOP TO UNDO");
        return 1;
    }
    kept_idea.undo = 0;
    bank_put(id - 1u, 1);
    return 1;
}
/* ui_input, every pass, on any page */
static void hold_tick(void)
{
    uint32_t ms;
    if (!hold_page())
        kept_idea.undo = 0;
    if (!kept_idea.id || ui.confirm)
        return;
    if (transport_busy()) {
        kept_idea.stopped = 0;
        return;
    }
    if (!kept_idea.stopped) {
        kept_idea.stopped = 1;
        kept_idea.since = fm1_ms;
        return;
    }
    ms = fm1_ms - kept_idea.since;
    if (ms < 1000u || (ms < 4000u && !autosave_quiet()))
        return;
    ms = kept_idea.id - 1u;
    if (hold_taken(ms)) {                                /* (taken meanwhile, by the editor: the next empty one) */
        kept_idea.id = 0;
        ms = hold_room();
        if (ms >= PB_N) {
            ui_message("NO EMPTY PATTERN");
            return;
        }
    }
    hold_write(ms);
}
