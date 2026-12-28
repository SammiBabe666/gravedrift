/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 3: HOME > ORACLE (DREAM tapped again). Any key draws one of the 22 major cards; the key is the reading's root.
 * A card is a mood (scale, tempo, tape, how much plays) and four sounds; DREAM's composer (dream.c) then writes the parts,
 * new every time. One card in four lands reversed: the PHRYGIAN scale, slower, sparser, more tape. The music before fades
 * out, the card turns over as the reading fades in and plays.
 * What it writes is ordinary sounds and steps: a PROJECT keeps both, a pattern of the BANKS the steps alone.
 * KNOB 1 goes back over the last ORA_KEEP readings: each comes again note for note (its seed is kept, not its steps).
 * A key asks first when there are steps nobody but the player wrote: not over the power-on patterns, nor a reading left as
 * it came. The keys never sound here (seq.c: song.grid 7). */
#define ORA_N 22u
#define ORA_KEEP 8u
typedef struct { const char *name, *say; uint8_t mood, bpm, tape, dens, evol, snd[NTRK][2]; } ora_card_t;
/* the sounds: engine, preset (tests/oracle_test.c prints their names, and checks none is out of range or retired) */
static const ora_card_t ORA[ORA_N] = {
    {"THE FOOL", "STEP OFF THE EDGE", 5, 92, 30, 6, 0, {{9, 9}, {3, 7}, {14, 0}, {10, 1}}},
    {"THE MAGICIAN", "YOU HAVE THE TOOLS", 3, 84, 30, 5, 0, {{9, 10}, {12, 10}, {3, 5}, {0, 15}}},
    {"HIGH PRIESTESS", "LISTEN UNDERNEATH", 1, 60, 50, 3, 0, {{5, 8}, {8, 4}, {9, 11}, {14, 1}}},
    {"THE EMPRESS", "LET IT GROW WILD", 4, 72, 30, 4, 0, {{4, 8}, {6, 9}, {5, 0}, {4, 7}}},
    {"THE EMPEROR", "HOLD THE WALL", 0, 76, 40, 5, 0, {{2, 6}, {0, 14}, {12, 14}, {10, 2}}},
    {"THE HIEROPHANT", "OLD WORDS, NEW MOUTH", 1, 62, 40, 4, 0, {{4, 6}, {5, 4}, {14, 4}, {9, 13}}},
    {"THE LOVERS", "TWO VOICES, ONE ROOM", 4, 68, 40, 4, 0, {{4, 10}, {6, 7}, {5, 8}, {4, 5}}},
    {"THE CHARIOT", "DO NOT LOOK BACK", 0, 104, 30, 7, 0, {{14, 2}, {9, 9}, {0, 15}, {10, 1}}},
    {"STRENGTH", "SOFT HANDS", 1, 70, 40, 4, 0, {{6, 9}, {9, 11}, {6, 8}, {14, 1}}},
    {"THE HERMIT", "ONE LAMP IS ENOUGH", 0, 54, 60, 2, 0, {{7, 7}, {4, 7}, {11, 4}, {4, 9}}},
    {"WHEEL OF FORTUNE", "IT TURNS AGAIN", 5, 88, 40, 6, 1, {{14, 0}, {14, 1}, {12, 9}, {4, 10}}},
    {"JUSTICE", "WEIGH IT HONESTLY", 3, 66, 30, 4, 0, {{9, 10}, {12, 11}, {12, 14}, {7, 6}}},
    {"THE HANGED MAN", "SEE IT UPSIDE DOWN", 2, 50, 70, 3, 0, {{8, 5}, {12, 10}, {5, 6}, {0, 7}}},
    {"DEATH", "LET IT BE FINISHED", 2, 56, 55, 3, 0, {{9, 13}, {5, 5}, {7, 5}, {10, 2}}},
    {"TEMPERANCE", "POUR SLOWLY", 1, 64, 45, 4, 0, {{0, 13}, {4, 9}, {12, 12}, {7, 9}}},
    {"THE DEVIL", "NAME WHAT HOLDS YOU", 3, 80, 60, 5, 0, {{14, 3}, {5, 7}, {0, 15}, {10, 2}}},
    {"THE TOWER", "STAND IN THE RUBBLE", 2, 74, 65, 7, 0, {{9, 13}, {0, 14}, {0, 16}, {10, 2}}},
    {"THE STAR", "HOPE, QUIETLY", 4, 60, 40, 3, 0, {{8, 4}, {4, 10}, {12, 10}, {9, 11}}},
    {"THE MOON", "NOT ALL SHADOWS LIE", 0, 52, 80, 3, 0, {{8, 5}, {0, 16}, {3, 8}, {5, 8}}},
    {"THE SUN", "WARMTH, NO APOLOGY", 4, 84, 20, 6, 0, {{4, 8}, {3, 7}, {6, 5}, {14, 5}}},
    {"JUDGEMENT", "WAKE UP AND ANSWER", 3, 70, 35, 5, 0, {{6, 6}, {5, 0}, {7, 6}, {9, 13}}},
    {"THE WORLD", "THE CIRCLE CLOSES", 5, 72, 40, 5, 0, {{14, 0}, {6, 9}, {4, 9}, {9, 11}}},
};
typedef struct { uint8_t card, rev, root; uint32_t seed; } ora_read_t;
static struct {
    ora_read_t r[ORA_KEEP];                                 /* the readings, the oldest first */
    uint8_t n, at;                                          /* how many; the one shown */
    uint8_t wait;                                           /* the one coming + 1 (the music fades out), 0 none */
    uint8_t t0;                                             /* ui.frame when its card began to turn; */
    uint8_t turn;                                           /* .. 1 while it turns */
    uint32_t sig;                                           /* the steps as the last reading left them (bank_sig) */
} ora;
static uint8_t scene_req;                                   /* (scenes.c) */
static uint32_t bank_sig(void);                             /* (bank_ui.c) */
static void confirm_open(uint32_t kind, uint32_t trk);
static int ora_same(int set);

static int oracle_keys_on(void)
{
    return !ui.home && !ui.menu && !ui.confirm && !ui.layer && cur_page()->graph == GR_ORACLE;
}
static uint32_t ora_mood(const ora_read_t *r) { return r->rev ? 2u : ORA[r->card].mood; }
static uint32_t ora_bpm(const ora_read_t *r) { return r->rev ? ORA[r->card].bpm * 7u / 8u : ORA[r->card].bpm; }

/* reading i of ora.r: out with what plays, then oracle_tick */
static void ora_go(uint32_t i)
{
    ora.wait = (uint8_t)(i + 1u);
    ora.turn = 0;
    scene_req = 0xFF;                                       /* (a SCENES switch that was on its way: not now) */
    fade_to(0u, song.playing ? 900u : 120u);
    ui.force = 1;
}
/* a new card on root */
static void ora_draw(uint32_t root)
{
    ora_read_t *r;
    uint32_t i, x, last = ora.n ? ora.r[ora.n - 1u].card : ORA_N;
    if (chain_busy()) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
    if (ora.n == ORA_KEEP) {
        for (i = 1; i < ORA_KEEP; i++)
            ora.r[i - 1u] = ora.r[i];
        ora.n--;
    }
    r = &ora.r[ora.n++];
    x = rng() ^ fm1_ticks() * 2654435761u;                  /* (when the key came down: no two power-ons read alike) */
    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 13;
    r->seed = x | 1u;
    r->card = (uint8_t)((x >> 8) % (ORA_N - 1u));           /* (never the same card twice running) */
    if (r->card >= last)
        r->card++;
    r->rev = (x >> 28) < 4u;
    r->root = (uint8_t)(root % 12u);
    ora_go(ora.n - 1u);
}
/* steps on the tracks that the player would miss */
static int ora_theirs(void)
{
    uint32_t i;
    if (ora_same(0))
        return 0;
    for (i = 0; i < NTRK; i++)
        if (!seq_is_empty(&trk[i]) && steps_sig(&trk[i]) != pat_sig[i])
            return 1;
    return 0;
}
/* what: a root 0..11, or 12 + a reading to go back to */
static void ora_do(uint32_t what)
{
    if (what >= 12u)
        ora_go(what - 12u);
    else
        ora_draw(what);
}
static void ora_ask(uint32_t what)
{
    if (ora_theirs() && !chain_busy() && !ora.wait)
        confirm_open(CF_ORACLE, what);
    else
        ora_do(what);
}
static void oracle_keys(uint32_t notes)
{
    uint32_t k;
    for (k = 0; k < 27u && !((notes >> k) & 1u); k++)
        ;
    if (k < 27u)
        ora_ask((53u + k) % 12u);                           /* (key 0 is F3) */
}
static void oracle_knob(uint32_t slot, int32_t s)
{
    int32_t i, at = ora.wait ? ora.wait - 1 : ora.at;
    if (slot || !ora.n)
        return;
    i = clamp(at + (s > 0 ? 1 : -1), 0, ora.n - 1);
    if (i == at)
        return;
    if (chain_busy())
        ui_message("STOP THE SONG FIRST");
    else
        ora_ask(12u + (uint32_t)i);
}
/* the reading: the card's sounds, then its piece (as gb_scene_apply; the globals not the card's stay) */
static void ora_apply(const ora_read_t *r)
{
    const ora_card_t *c = &ORA[r->card];
    uint32_t i, j;
    undo_depth++;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        track_defaults(t);
        set_engine_of(t, c->snd[i][0]);
        apply_preset_to(t, c->snd[i][1]);
        track_defaults_steps(t);
        for (j = 0; j < NSTEP * 4u; j++)                    /* (the notes of steps emptied before: none left, so the */
            t->step[j / 4u].note[j % 4u] = 0;               /* same reading is the same bytes) */
    }
    undo_depth--;
    song.g[G_BPM] = (int16_t)ora_bpm(r);
    song.g[G_RTYPE] = 2;                                    /* HALL */
    song.g[G_TAPE] = (int16_t)(c->tape + (r->rev ? 25u : 0u));
    song.g[G_DMOOD] = (int16_t)ora_mood(r);
    song.g[G_DDENS] = (int16_t)(r->rev ? (c->dens > 3u ? c->dens - 2u : 1u) : c->dens);
    song.g[G_DREAM] = c->evol;                              /* (the WHEEL's reading goes on changing) */
    dr_seed = r->seed;
    dream_compose(r->root);
    dr_seed = 0;
    ora.sig = bank_sig();
}
/* the steps are a reading as it came (set: they are, from here on) */
static int ora_same(int set)
{
    if (set)
        ora.sig = bank_sig();
    return ora.sig && ora.sig == bank_sig();
}
/* ui_input, every pass */
static void oracle_tick(void)
{
    if (ora.turn && (uint8_t)(ui.frame - ora.t0) >= 24u)
        ora.turn = 0;
    if (!ora.wait || fade_level())
        return;
    if (!chain_busy()) {                                    /* (a song started meanwhile: it plays) */
        ora.at = (uint8_t)(ora.wait - 1u);
        ora_apply(&ora.r[ora.at]);
        ora.t0 = (uint8_t)ui.frame;
        ora.turn = 1;
    }
    ora.wait = 0;
    ui.force = 1;
    fade_to(FADE_FULL, 1200u);
}
