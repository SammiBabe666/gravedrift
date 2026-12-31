/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 3.2: HAUNT, the main loop's half (haunt.c has the sound). haunt_scan keeps a copy of the steps (gh_was) and
 * looks for steps that had notes and have none: one place, whatever deleted them (EDIT, the drum grid, CLEAR, the REC
 * layer, the web editor). It only reads the steps. What replaces the music is no delete: a pattern, project, scene, card or
 * DREAM (haunt_forget: the old ghosts go too), a phrase (haunt_new), an undo, SHIFT, RANDOM, COOK, EVOL (haunt_same).
 * A note put back where its ghost was: the ghost is gone. A note moved by pitch, or tied over, leaves none. */
#define ui_lowway (favorites.factory[15][8])  /* the Low Way screen (lowway.c): 0 = 2 MIN, 1 OFF, 2.. LW_MIN (a byte no engine uses) */
static const uint8_t LW_MIN[6] = {2, 0, 1, 5, 10, 20};     /* the byte's minutes, .. */
static const uint8_t LW_ORD[6] = {1, 2, 0, 3, 4, 5};       /* .. and the bytes as MENU > SYSTEM > LOW WAY goes: OFF 1 2 5 10 20 */
static gh_step_t gh_was[NTRK][NSTEP] __attribute__((section(".pool")));
static struct {
    uint8_t skip;                            /* bit t: track t's steps are taken as they are, no ghosts of the change */
    uint8_t swaps;                           /* pb.swaps last seen (a pattern switched) */
    uint8_t rest;                            /* detents of the REST knob so far */
} hs;
static void ui_message(const char *s);

static void haunt_same(void) { hs.skip = (1u << NTRK) - 1u; }
static void haunt_new(uint32_t ti)
{
    memset(gh[ti], 0, sizeof gh[ti]);
    hs.skip |= (uint8_t)(1u << ti);
}
static void haunt_forget(void)
{
    memset(gh, 0, sizeof gh);
    haunt_same();
}
static int haunt_has(uint32_t ti, uint32_t i)          /* a ghost that could sound at step i */
{
    const step_t *s = &trk[ti].step[i];
    return (gh[ti][i].n && gh_empty(s)) || (gh[ti][i].hit & (uint8_t)~s->hit);
}
static uint32_t haunt_count(void)
{
    uint32_t i, j, n = 0;
    for (i = 0; i < NTRK; i++)
        for (j = 0; j < NSTEP; j++)
            n += haunt_has(i, j) != 0;
    return n;
}
/* ui_input, every pass: the four tracks compared with their copies */
static void haunt_scan(void)
{
    uint32_t i, j, k;
    if (hs.swaps != pb.swaps) {
        hs.swaps = pb.swaps;
        haunt_forget();
    }
    for (i = 0; i < NTRK; i++) {
        for (j = 0; j < NSTEP; j++) {
            const step_t *s = &trk[i].step[j];
            gh_step_t *w = &gh_was[i][j], *g = &gh[i][j];
            uint32_t n = s->time == ST_NOTE && s->n <= 4u ? s->n : 0u;
            if (!((hs.skip >> i) & 1u)) {
                if (w->n && !n && s->time != ST_TIE)
                    memcpy(g, w, 5u);                    /* (its notes; .hit follows) */
                g->hit |= (uint8_t)(w->hit & ~s->hit);
            }
            if (n)
                g->n = 0;
            g->hit &= (uint8_t)~s->hit;
            for (k = 0; k < 4u; k++)
                w->note[k] = s->note[k];
            w->n = (uint8_t)n;
            w->hit = s->hit;
        }
        hs.skip &= (uint8_t)~(1u << i);
    }
    if (hs.swaps != pb.swaps)                          /* (switched meanwhile, by the ISR: none of these is a delete) */
        haunt_forget();
}
static uint32_t lowway_min(void) { return LW_MIN[ui_lowway < NELEM(LW_MIN) ? ui_lowway : 0u]; }
static uint32_t lowway_get(void)                       /* the menu's value (menu_items.c LWAY_N; an unknown byte: 2 MIN) */
{
    uint32_t i, b = ui_lowway < NELEM(LW_ORD) ? ui_lowway : 0u;
    for (i = 0; LW_ORD[i] != b; i++)
        ;
    return i;
}
static void lowway_put(uint32_t v) { ui_lowway = LW_ORD[v % NELEM(LW_ORD)]; }
/* the page's knobs: 1 HAUNT, 2 REST (turned a little either way: every ghost gone for good) */
static void haunt_knob(uint32_t slot, int32_t steps);
