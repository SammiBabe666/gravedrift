/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* HOME > ORACLE (GRAVEDRIFT 3, oracle.c) through the UI's own code: every card's sounds are there and not retired, a key
 * draws a card on its root and it plays, the piece is in key, the same reading comes back note for note, reversed is
 * sparser and slower, never the same card twice, the dialog over steps of one's own, the readings before, 40 cards while
 * playing without a broken sample; each card's level. ORACLE_WAV=dir: every card as a WAV (and a list) */
#define DREAM_TEST_NO_MAIN 1
#include "dream_test.c"

static int32_t peak;
static double sum2;
static uint32_t nsum;
static FILE *wf;
static void render(uint32_t n)
{
    int32_t o[2 * CTL];
    uint32_t i, k;
    while (n) {
        k = n < CTL ? n : CTL;
        mix_block(o, k);
        for (i = 0; i < 2u * k; i++) {
            int32_t a = o[i] < 0 ? -o[i] : o[i];
            if (a > peak) peak = a;
            sum2 += (double)o[i] * o[i];
        }
        nsum += 2u * k;
        if (wf)
            for (i = 0; i < k; i++) wav_put(wf, o[2 * i], o[2 * i + 1]);
        n -= k;
    }
}
static void run_ms(uint32_t ms)
{
    uint32_t i;
    for (i = 0; i < ms / 16u; i++) { host_ticks += 16000u; frame(); render(FS * 16u / 1000u); }
}
static void okey(uint32_t k) { key_down(k); frame(); key_up(k); frame(); }
static uint32_t all_notes(void) { uint32_t i, n = 0; for (i = 0; i < NTRK; i++) n += notes_of(&trk[i]); return n; }

int main(void)
{
    int bad = 0, ok;
    uint32_t i, j, n, seen = 0, revs = 0, same = 0, sig[ORA_KEEP], bpm0;
    const char *dir = getenv("ORACLE_WAV");
    static step_t mine[NTRK][NSTEP];

    ok = 1;
    for (i = 0; i < ORA_N; i++) {
        const ora_card_t *c = &ORA[i];
        printf("    %-17s", c->name);
        for (j = 0; j < NTRK; j++) {
            uint32_t e = c->snd[j][0], p = c->snd[j][1];
            int fine = e < NENGINES && eng_ok(e) && p < ENGINES[e]->npresets && !preset_hidden(ENGINES[e], p);
            printf("%s%s%s", j ? ", " : "", fine ? "" : "BAD ", fine ? ENGINES[e]->presets[p].name : "?");
            ok &= fine;
        }
        puts("");
        ok &= c->mood < 6u && c->dens >= 1u && c->dens <= 8u && c->bpm >= 45u && c->bpm <= 140u && c->tape <= 100u;
    }
    bad += check("ORACLE: 22 cards, their sounds there and in the browser's list", ok);

    song.master_q12 = 4096;                                /* (the MASTER knob: 0 in this harness) */
    ui_power_on();
    gb_scene_load(0);
    go_title("ORACLE");
    frame();
    n = gates();
    okey(white(5));                                        /* D4 */
    bad += check("ORACLE: over the power-on patterns no question; the key does not sound", !ui.confirm && ora.n == 1u && gates() == n && song.grid == 7u);
    run_ms(1500);
    ok = song.playing && !ora.wait && trk[0].p[P_ROOT] == 2 && trk[3].p[P_ROOT] == 2 && fade_level() == FADE_FULL &&
         song.g[G_BPM] == (int)ora_bpm(&ora.r[0]) && piece_ok("first");
    for (j = 0; j < NTRK; j++)
        ok &= trk[j].eng_req == ORA[ora.r[0].card].snd[j][0] && trk[j].preset == ORA[ora.r[0].card].snd[j][1];
    bad += check("ORACLE: D4 draws a card in D: its sounds, its tempo, a piece in key, playing", ok);

    /* every card both ways, on every root: a piece as DREAM's rules ask */
    ok = 1;
    for (i = 0; i < ORA_N * 12u && ok; i++) {
        ora_read_t r = {(uint8_t)(i % ORA_N), 0, (uint8_t)(i / ORA_N), i * 7919u + 1u};
        uint32_t a, b;
        ora_apply(&r); ok &= piece_ok(ORA[r.card].name); a = all_notes(); bpm0 = (uint32_t)song.g[G_BPM];
        n = bank_sig(); ora_apply(&r); same += n == bank_sig();
        r.rev = 1; ora_apply(&r); ok &= piece_ok("reversed") && song.g[G_DMOOD] == 2; b = all_notes();
        ok &= (uint32_t)song.g[G_BPM] < bpm0; if (b < a) revs++;
    }
    bad += check("ORACLE: all 22, upright and reversed, on 12 roots: in key, reversed slower and PHRYGIAN", ok);
    printf("        (reversed sparser in %u of %u)\n", revs, ORA_N * 12u);
    bad += check("ORACLE: the same reading twice: the same steps", same == ORA_N * 12u);

    /* a hundred draws: many cards, none twice running, some reversed */
    memset(&ora, 0, sizeof ora); ok = 1; revs = 0;
    for (i = 0; i < 100u; i++) {
        uint32_t last = ora.n ? ora.r[ora.n - 1u].card : 99u;
        host_ticks += 7331u * (i + 3u);
        ora_draw(i); ok &= ora.r[ora.n - 1u].card != last && ora.r[ora.n - 1u].card < ORA_N;
        seen |= 1u << ora.r[ora.n - 1u].card; revs += ora.r[ora.n - 1u].rev;
    }
    for (n = 0, i = 0; i < ORA_N; i++) n += seen >> i & 1u;
    printf("        (%u of 22 cards seen, %u of 100 reversed)\n", n, revs);
    bad += check("ORACLE: 100 draws: never the same card twice running, nearly all the deck, a quarter reversed", ok && n >= 20u && revs >= 12u && revs <= 40u);

    /* the readings before */
    ui_power_on(); gb_scene_load(0); memset(&ora, 0, sizeof ora); go_title("ORACLE"); frame();
    for (i = 0; i < 4u; i++) { okey(white(i)); run_ms(2500); sig[i] = bank_sig(); }
    turn(EN_K1, -1); run_ms(2500); ok = ora.at == 2u && bank_sig() == sig[2];
    turn(EN_K1, -1); frame(); turn(EN_K1, -1); run_ms(2500); ok &= ora.at == 0u && bank_sig() == sig[0];
    turn(EN_K1, -1); run_ms(500); ok &= ora.at == 0u;
    turn(EN_K1, 1); run_ms(2500); ok &= ora.at == 1u && bank_sig() == sig[1] && !ui.confirm;
    bad += check("ORACLE: KNOB 1 back and forth: each reading again, note for note", ok);

    /* over steps of one's own: a question first; OCT- keeps them */
    trk[1].step[3].time = ST_NOTE; trk[1].step[3].n = 1; trk[1].step[3].note[0] = 61; trk[1].step[3].vel = 99;
    for (i = 0; i < NTRK; i++) memcpy(mine[i], trk[i].step, sizeof mine[i]);
    okey(white(3)); ok = ui.confirm == CF_ORACLE; press(B_OCTDN); run_ms(1500);
    for (i = 0; i < NTRK; i++) ok &= !memcmp(mine[i], trk[i].step, sizeof mine[i]);
    ok &= !ui.confirm;
    bad += check("ORACLE: a changed reading: it asks; OCT- keeps the steps", ok);
    n = ora.n; okey(white(3)); press(B_OCTUP); run_ms(1500);
    bad += check("ORACLE: .. OCT+ draws", !ui.confirm && ora.n == n + 1u && bank_sig() == ora.sig);

    /* EVOL's own changes are still the reading's */
    { ora_read_t w = {10, 0, 0, 12345u}; ora_apply(&w); seq_start(); n = bank_sig(); for (i = 0; i < 9000u && bank_sig() == n; i++) run_ms(64);
      bad += check("ORACLE: the WHEEL's reading changes as it plays, and still draws without a question", song.g[G_DREAM] == 1 && bank_sig() != n && !ora_theirs()); }

    /* forty cards while it plays, some pressed while one is coming; SCENES in between */
    peak = 0; ok = 1;
    for (i = 0; i < 40u; i++) { okey(white(i % 9u)); run_ms(i % 3u ? 1400 : 200); }
    run_ms(2500);
    bad += check("ORACLE: 40 cards while playing: no broken sample, full level after", peak <= 32768 && !ora.wait && fade_level() == FADE_FULL && song.playing);

    song.master_q12 = 4096;
    /* the level of each card, a pass each (48 s at most) */
    { double lo = 1e9, hi = -1e9; const char *ln = "", *hn = "";
      for (i = 0; i < ORA_N; i++) {
        ora_read_t r = {(uint8_t)i, 0, 2, 0x1234567u + i}; char f[256]; double db;
        ora_apply(&r); run_ms(200);
        if (dir) { snprintf(f, sizeof f, "%s/%02u.wav", dir, i); wf = fopen(f, "wb"); wav_hdr(wf, FS * 24u); }
        peak = 0; sum2 = 0; nsum = 0; render(FS * 24u); if (wf) { fclose(wf); wf = 0; }
        db = 10.0 * log10(sum2 / nsum + 1.0) - 20.0 * log10(32768.0);
        printf("        %-17s %6.1f dB RMS, peak %5.1f dB\n", ORA[i].name, db, 20.0 * log10(peak / 32768.0));
        if (db < lo) { lo = db; ln = ORA[i].name; } if (db > hi) { hi = db; hn = ORA[i].name; }
      }
      printf("        (quietest %s %.1f, loudest %s %.1f)\n", ln, lo, hn, hi);
      bad += check("ORACLE: the cards within 12 dB of each other", hi - lo < 12.0); }
    puts(bad ? "ORACLE TEST FAILED" : "oracle tests passed");
    return bad != 0;
}
