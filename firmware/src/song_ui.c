/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 4.4: GLO > SONG, 32 places, each a pattern of the BANKS and how many times it plays. KNOB 1 the place (white
 * keys too: 16 on a page, the first two black keys the page), KNOB 2 the pattern (all the way left: none), KNOB 3 the times,
 * KNOB 4 what happens at the end. Only PLAY on this page (and its OCT+) starts it: everywhere else, and for a machine that
 * sends Start or program changes, there is no song. An empty place, or a pattern erased since, is skipped. The live steps
 * are not touched: the song plays from chain.source[0] and [1] in turn (song_chain.c sw), filled here while it plays.
 *
 * It is kept in the project's chain (core.h song_places_t), where a song of project slots has its rows: with no rows there,
 * firmware before 4.4 sees an empty song. A project that has rows still plays them as it did. */
static int song_new(void) { return !chain_config.count && chain_config.rsv[0] == SONG_TAG; }
static song_places_t *song_pl(void) { return (song_places_t *)&chain_config; }
static uint32_t song_pat(uint32_t k) { return song_new() ? song_pl()->pat[k % SONG_N] : 0u; }   /* the pattern + 1, 0 none */
static uint32_t song_times(uint32_t k) { return song_pat(k) ? song_pl()->times[k % SONG_N] : 0u; }
static int song_loop(void) { return song_new() && song_pl()->loop; }
static int song_any(void)
{
    uint32_t k;
    for (k = 0; k < SONG_N && !song_pat(k); k++)
        ;
    return k < SONG_N;
}
/* a chain as it was loaded: every place in its range */
static void song_fit(chain_config_t *c)
{
    song_places_t *s = (song_places_t *)c;
    uint32_t k;
    if (c->count)
        return;
    if (c->rsv[0] != SONG_TAG) {
        chain_defaults(c);
        return;
    }
    s->loop = s->loop != 0;
    for (k = 0; k < SONG_N; k++) {
        if (s->pat[k] > PB_N)
            s->pat[k] = 0;
        s->times[k] = (uint8_t)(s->pat[k] ? clamp(s->times[k], 1, 16) : 0);
    }
}
static void song_make(void)                             /* (the first edit) */
{
    if (!song_new()) {
        memset(&chain_config, 0, sizeof chain_config);
        chain_config.rsv[0] = SONG_TAG;
    }
}
/* the track whose loop is the pattern's length: the longest of those with notes (as bank_clock) */
static uint32_t song_clock(const chain_pattern_t *q)
{
    uint32_t i, j, best = 0, bv = 0;
    for (i = 0; i < NTRK; i++) {
        uint32_t len = (uint32_t)clamp(q->timing[i][0], 1, NSTEP), v = div_samples((uint32_t)q->timing[i][1]) / 16u * len;
        for (j = 0; j < len && !(q->step[i][j].time == ST_NOTE && (q->step[i][j].n || q->step[i][j].hit)); j++)
            ;
        if (j < len && v > bv) {
            bv = v;
            best = i;
        }
    }
    return best;
}
/* the first place from k on (n of them) whose pattern can be read, into buffer b; SONG_N: none */
static uint32_t song_fetch(uint32_t k, uint32_t n, uint32_t b)
{
    for (; n; n--, k = (k + 1u) % SONG_N)
        if (song_pat(k) && !bank_fetch(song_pat(k) - 1u, &chain.source[b])) {
            sw.clk[b] = (uint8_t)song_clock(&chain.source[b]);
            chain.config.row[b] = chain_row_of(b, song_times(k));
            return k;
        }
    return SONG_N;
}
static void song_play(void)                             /* PLAY on the page, stopped */
{
    uint32_t k;
    if (transport_busy()) {
        ui_message("STOP FIRST");
        return;
    }
    if (!song_any()) {
        ui_message("PUT IN A PATTERN");
        return;
    }
    pb.armed = PB_IDLE;                                 /* (chain.source[0] is the BANKS' too; what they kept is in [3]) */
    pb.next = PB_NONE;
    RING_PUBLISH();
    k = song_fetch(0, SONG_N, 0);
    if (k == SONG_N) {
        ui_message("PATTERNS EMPTY");
        return;
    }
    sw.at = (uint8_t)k;
    sw.ready = SW_FETCH;
    sw.on = 1;
    RING_PUBLISH();
    chain.armed = 1;
    transport_req = 1;
    ui.song_row = (uint8_t)k;
    ui.force = 1;
}
/* ui_input, every pass: the pattern after the one that plays */
static void song_tick(void)
{
    uint32_t k, b;
    if (!sw.on || !chain.running)
        return;
    if (sw.ready == SW_FETCH) {
        ui.song_row = sw.at;                            /* (the cursor goes along) */
        b = (chain.row ^ 1u) & 1u;
        k = sw.at + 1u;
        k = song_loop() ? song_fetch(k % SONG_N, SONG_N, b) : song_fetch(k % SONG_N, SONG_N - k, b);
        sw.next = (uint8_t)k;
        RING_PUBLISH();
        sw.ready = k == SONG_N ? SW_END : SW_NEXT;
    }
}
/* edits: only stopped; a song from before 4.4 is not written over unasked */
static int song_edit(void)
{
    if (chain_busy()) {
        ui_message("STOP TO EDIT");
        return 0;
    }
    if (chain_config.count) {
        confirm_open(CF_CLEAR_SONG, 0);
        return 0;
    }
    return 1;
}
static void song_knob(uint32_t slot, int32_t s)
{
    uint32_t k = ui.song_row % SONG_N;
    if (!slot) {
        ui.song_row = (uint8_t)clamp((int32_t)k + s, 0, SONG_N - 1);
    } else if (song_edit()) {
        if (slot == 1u) {
            int32_t p = (int32_t)song_pat(k), d = s > 0 ? 1 : -1, q;
            for (; s; s -= d) {
                for (q = p + d; q > 0 && q <= (int32_t)PB_N && !bank_used((uint32_t)q - 1u); q += d)
                    ;
                if (q > (int32_t)PB_N)
                    break;
                p = q > 0 ? q : 0;
            }
            if (!p && d > 0) {
                ui_message("SAVE A PATTERN");
                return;
            }
            song_make();
            song_pl()->pat[k] = (uint8_t)p;
            song_pl()->times[k] = (uint8_t)(!p ? 0u : song_pl()->times[k] ? song_pl()->times[k] : 1u);
        } else if (slot == 2u && song_pat(k)) {
            song_pl()->times[k] = (uint8_t)clamp((int32_t)song_times(k) + s, 1, 16);
        } else if (slot == 3u) {
            song_make();
            song_pl()->loop = s > 0;
        }
    }
}
static void song_keys(uint32_t notes)                   /* (song.grid 3: silent keys) */
{
    uint32_t k;
    for (k = 0; k < 27u && !((notes >> k) & 1u); k++)
        ;
    if (k == 27u)
        return;
    if (!key_black(k) && key_place(k) < 16u)
        ui.song_row = (uint8_t)(ui.song_row / 16u * 16u + key_place(k));
    else if (key_black(k) && key_place(k) < SONG_N / 16u)
        ui.song_row = (uint8_t)(key_place(k) * 16u + ui.song_row % 16u);
}
static uint32_t song_leds(uint32_t *glow)               /* lit: the page, the place; glowing: the places with a pattern */
{
    uint32_t k, m = 0, g = 0, pg = ui.song_row / 16u;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k);
        if (key_black(k)) {
            g |= (uint32_t)(p < SONG_N / 16u) << k;
            m |= (uint32_t)(p == pg) << k;
        } else if (p < 16u) {
            g |= (uint32_t)(song_pat(pg * 16u + p) != 0u) << k;
            m |= (uint32_t)(p == ui.song_row % 16u) << k;
        }
    }
    if (glow)
        *glow = g;
    return m;
}
/* SAVE > TOOLS > PLACE: the place goes, those after it move up */
static void song_cut(uint32_t k)
{
    song_places_t *s = song_pl();
    for (; k + 1u < SONG_N; k++) {
        s->pat[k] = s->pat[k + 1u];
        s->times[k] = s->times[k + 1u];
    }
    s->pat[k] = s->times[k] = 0;
}
static uint32_t song_sig(void)
{
    uint32_t k, h = fnv(2166136261u, &chain_config, sizeof chain_config);
    for (k = 0; k < SONG_N; k++)
        h = h * 31u + (uint32_t)(song_pat(k) && bank_used(song_pat(k) - 1u));
    return h ^ (ui.song_row + 1u) * 40503u ^ (chain.running ? chain.remaining * 1299709u + 1u : 0u);
}
