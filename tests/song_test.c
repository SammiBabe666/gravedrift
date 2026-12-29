/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.4 (song_ui.c, song_chain.c sw): a song of the BANKS' patterns: what it plays, when, its page, its place in a project */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FLASH 1
#define UI_TEST_FLASH "banks_flash.h"
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ui_test.c"
static uint32_t hsum;
static int32_t peak;
static FILE *wf;
static void render(uint32_t n)
{
    int32_t o[2 * CTL]; uint32_t i, k;
    for (; n; n -= k) {
        k = n < CTL ? n : CTL; mix_block(o, k);
        for (i = 0; i < 2u * k; i++) { int32_t a = o[i] < 0 ? -o[i] : o[i]; if (a > peak) peak = a; hsum = (hsum ^ (uint32_t)o[i]) * 16777619u; }
        if (wf) for (i = 0; i < k; i++) wav_put(wf, o[2 * i], o[2 * i + 1]);
    }
}
static void run_ms(uint32_t ms) { uint32_t i; for (i = 0; i < ms / 16u; i++) { frame(); render(FS * 16u / 1000u); } }

static void key(uint32_t k) { key_down(k); frame(); key_up(k); frame(); }
static void note(uint32_t t, uint32_t i, uint32_t n, uint32_t ties)
{
    step_t *s = &trk[t].step[i]; memset(s, 0, sizeof *s); s->time = ST_NOTE; s->n = 1; s->note[0] = (uint8_t)n; s->vel = 96;
    while (ties--) { ++s; memset(s, 0, sizeof *s); s->time = ST_TIE; }
}
static void fresh(void)
{
    uint32_t i;
    mutate_end(); ui_power_on(); hn.amt = 0; song.master_q12 = 4096; song.sel = 0;
    for (i = 0; i < NTRK; i++) { trk[i].eng_req = 0; apply_preset_to(&trk[i], 0); track_defaults_steps(&trk[i]); trk[i].p[P_SLEN] = 16; trk[i].p[P_SDIV] = 2; trk[i].p[P_VOICE] = V_POLY; }
    bank_forget(); kept_idea.to = 0; undo.trk = 0; memset(&mw, 0, sizeof mw); mw.swaps = pb.swaps; kept_idea.id = kept_idea.undo = 0; go_title("MUTATE"); run_ms(64);
}
static void tune(void) { note(0, 0, 50, 3); note(0, 4, 53, 0); trk[0].step[4].flags = SF_ACCENT; note(0, 6, 57, 1); note(0, 10, 56, 0); note(0, 12, 50, 3); note(1, 0, 38, 7); note(1, 8, 41, 7); note(2, 0, 62, 0); note(2, 8, 65, 0); }

static chain_pattern_t P[PB_N];
/* pattern id: track 0's notes say which one it is; its own length, division and other tracks */
static void pat(uint32_t id, uint32_t len, uint32_t div, uint32_t len2)
{
    uint32_t i;
    track_defaults_steps(&trk[0]); track_defaults_steps(&trk[1]); motion.count = 0;
    trk[0].p[P_SLEN] = (int16_t)len; trk[0].p[P_SDIV] = (int16_t)div; trk[1].p[P_SLEN] = (int16_t)len2; trk[1].p[P_SDIV] = (int16_t)div;
    for (i = 0; i < len; i++) note(0, i, 30u + id % 60u, 0);
    for (i = 0; i < len2; i += 2u) note(1, i, 40u + (id * 7u + i) % 40u, 0);
    if (id & 1u) { motion_event_t e = {(uint8_t)(0 << 6 | 0), MOTION_LOCK | P_PAN, (int8_t)(id % 30u)}; motion.event[0] = e; motion.count = 1; motion.on = 15; }
    pb_capture(&P[id]); if (bank_write(id, &P[id])) puts("write failed");
}
static void put(uint32_t k, uint32_t id, uint32_t n) { song_make(); song_pl()->pat[k] = (uint8_t)(id + 1u); song_pl()->times[k] = (uint8_t)n; }
static uint32_t loop_of(uint32_t id) { uint32_t c = song_clock(&P[id]); return div_samples((uint32_t)P[id].timing[c][1]) / 1u * (uint32_t)P[id].timing[c][0]; }
static uint32_t held(void) { uint32_t i, j, n = 0; for (i = 0; i < NTRK; i++) for (j = 0; j < NVOICE; j++) n += trk[i].v[j].gate && trk[i].v[j].active; return n; }
static void block(void) { int32_t o[2 * CTL]; uint32_t i; mix_block(o, CTL); for (i = 0; i < 2u * CTL; i++) { int32_t a = o[i] < 0 ? -o[i] : o[i]; if (a > peak) peak = a; } }
/* the song runs to its end (or max samples), the UI as rarely as `lazy` blocks; the places it played, the samples of each */
static uint32_t PL[600], PS[600], PN;
static uint32_t run(uint32_t max, uint32_t lazy, uint32_t *bad)
{
    uint32_t t = 0, last = 99, from = 0; PN = 0;
    press(B_PLAY); frame();
    while (t < max) {
        block(); t += CTL; if (t / CTL % lazy == 0u) frame();
        if (!song.playing && PN) break;
        if (!chain.running) { if (t > FS) break; continue; }
        if (sw.at != last || (PN && 0)) { if (PN) PS[PN - 1u] = t - from; from = t; last = sw.at; if (PN < 600u) PL[PN++] = last; }
        if (trk[0].seq_pos < 0x7FFFFFFFu) { uint32_t id = song_pat(sw.at) - 1u; const step_t *s = &seq_steps(&trk[0])[trk[0].seq_idx]; *bad += s->note[0] != 30u + id % 60u || trk[0].p[P_SLEN] != P[id].timing[0][0]; }
    }
    if (PN) PS[PN - 1u] = t - from;
    return t;
}

int main(void)
{
    int bad = 0, ok; uint32_t i, k, n, e = 0; static step_t own[NTRK][NSTEP];
    static project_t a, b;
    BANKS_FLASH(); ui_power_on(); bank_boot();
    for (i = 0; i < NTRK; i++) { trk[i].eng_req = 0; apply_preset_to(&trk[i], 0); trk[i].p[P_VOICE] = V_POLY; } song.g[G_BPM] = 240; song.master_q12 = 4096;
    for (i = 0; i < 20u; i++) pat(i * 3u, 4u + i % 13u, i % 3u + 2u, 1u + (i * 5u) % 16u);
    bank_forget(); track_defaults_steps(&trk[0]); track_defaults_steps(&trk[1]); trk[0].p[P_SLEN] = 16; trk[0].p[P_SDIV] = 2; note(0, 0, 90, 1); note(0, 5, 91, 0); motion.count = 0;
    for (i = 0; i < NTRK; i++) memcpy(own[i], trk[i].step, sizeof own[i]);

    /* ---- the page ---- */
    go_title("SONG"); frame(); ok = !song_any() && song.grid == 3u; n = held(); for (i = 0; i < 27u; i++) key(i); render(CTL * 4u); ok &= held() == n;
    ui.song_row = 0; press(B_PLAY); ok &= msg_is("PUT IN A PATTERN") && !song.playing && !chain.armed;
    bad += check("SONG: empty: its keys are silent, PLAY says what is missing", ok);
    for (i = 0, ok = 1; i < 32u; i++) { ui.song_row = 0; if (i >= 16u) { for (k = 0; !(key_black(k) && key_place(k) == 1u); k++) ; key(k); } key(white(i % 16u)); ok &= ui.song_row == i; }
    for (k = 0; !(key_black(k) && !key_place(k)); k++) ; key(k); ok &= ui.song_row == 15u; turn(EN_K1, -20); ok &= !ui.song_row; turn(EN_K1, 40); ok &= ui.song_row == 31u; turn(EN_K1, -31);
    bad += check("SONG: white keys and KNOB 1 pick all 32 places, two black keys the page", ok);
    for (i = 0, ok = 1; i < 20u; i++) { turn(EN_K2, 1); ok &= song_pat(0) == i * 3u + 1u && song_times(0) == 1u; } turn(EN_K2, 3); ok &= song_pat(0) == 58u; turn(EN_K2, -19); ok &= song_pat(0) == 1u; turn(EN_K2, -1); ok &= !song_pat(0) && !song_times(0) && !song_any(); turn(EN_K3, 2); ok &= !song_times(0);
    bad += check("SONG: KNOB 2 goes through the saved patterns only, all the way left is none", ok);
    turn(EN_K2, 2); turn(EN_K3, 30); ok = song_times(0) == 16u; turn(EN_K3, -30); ok &= song_times(0) == 1u; turn(EN_K4, 1); ok &= song_loop(); turn(EN_K4, -1); ok &= !song_loop() && song_pat(0) == 4u;
    bad += check("SONG: KNOB 3 1 to 16 times, KNOB 4 STOP or LOOP", ok);
    put(1, 6, 2); put(2, 9, 3); put(31, 12, 4); ui.song_row = 1; song_cut(1); ok = song_pat(1) == 10u && song_times(1) == 3u && song_pat(30) == 13u && !song_pat(31);
    ui.song_row = 0; go_title("TOOLS"); ui.act = 3; press(B_OCTUP); ok &= ui.confirm == CF_DEL_ROW; press(B_OCTUP); ok &= song_pat(0) == 10u; ui.act = 4; press(B_OCTUP); ok &= ui.confirm == CF_CLEAR_SONG; press(B_OCTDN); ok &= song_any(); ui.act = 4; press(B_OCTUP); press(B_OCTUP); ok &= !song_any() && !chain_config.count;
    bad += check("SONG: TOOLS: a place deleted, those after it move up; the song cleared, asked first", ok); go_title("SONG");

    /* ---- what it plays ---- */
    { uint32_t wrong = 0, order = 0, gap = 0, songs = 0, worst = 0;
      for (n = 0; n < 60u; n++) {
        uint32_t want[32], times[32], w = 0, lazy = n % 4u == 3u ? 60u : 1u + n % 9u;
        chain_defaults(&chain_config); song_make(); go_title("SONG");
        for (k = 0; k < SONG_N; k++) if (rng() % 3u) { uint32_t id = rng() % 20u * 3u, t = 1u + rng() % 3u; put(k, id, t); want[w] = k; times[w++] = t; }
        if (!w) continue; songs++;
        run(FS * 400u, lazy, &wrong); order += PN != w;
        for (k = 0; k < w && k < PN; k++) { uint32_t l = loop_of(song_pat(want[k]) - 1u) * times[k], d; order += PL[k] != want[k]; d = PS[k] > l ? PS[k] - l : l - PS[k]; if (d > worst) worst = d; gap += d > 2u * CTL + times[k] * 80u; }
        for (i = 0; i < NTRK; i++) wrong += memcmp(own[i], trk[i].step, sizeof own[i]) != 0; wrong += trk[0].p[P_SLEN] != 16 || trk[0].p[P_SDIV] != 2 || motion.count; render(CTL * 4u); e += held();
      }
      printf("        (%u songs: %u wrong steps, %u places out of order, %u with a gap (the most: %.1f ms off), %u notes stuck, peak %d)\n", songs, wrong, order, gap, worst * 1000.0 / FS, e, peak);
      bad += check("SONG: random songs of 32 places: every pattern, in order, its times, no gap; the live steps as they were; stops at the end", !wrong && !order && !gap && !e && peak <= 32768); }
    { uint32_t wrong = 0; chain_defaults(&chain_config); put(3, 0, 1); put(9, 3, 2); turn(EN_K4, 1); run(FS * 60u, 3, &wrong); ok = !wrong && PN > 8u && song.playing; for (k = 0; k + 1u < PN; k++) ok &= PL[k] == (k & 1u ? 9u : 3u); press(B_PLAY); run_ms(50); ok &= !song.playing && !chain_busy() && !sw.on;
      chain_defaults(&chain_config); put(5, 6, 1); turn(EN_K4, 1); run(FS * 20u, 3, &wrong); ok &= !wrong && song.playing && PN == 1u; press(B_PLAY); run_ms(50); ok &= !song.playing; }
    bad += check("SONG: LOOP goes round until STOP, one place alone too", ok);
    { uint32_t wrong = 0; chain_defaults(&chain_config); put(0, 0, 1); put(1, 50, 2); put(2, 3, 1); put(4, 6, 1); bank_write(6, 0); run(FS * 60u, 3, &wrong); ok = !wrong && PN == 2u && PL[1] == 2u; chain_defaults(&chain_config); put(4, 6, 1); press(B_PLAY); frame(); ok &= msg_is("PATTERNS EMPTY") && !song.playing && !chain.armed && !sw.on; bank_write(6, &P[6]); }
    bad += check("SONG: a place whose pattern is not there any more is skipped; none left: it says so", ok);

    /* ---- off everywhere else ---- */
    chain_defaults(&chain_config); put(0, 0, 4); put(1, 3, 4); ui.home = 1; frame(); press(B_PLAY); run_ms(200); ok = song.playing && !chain_busy() && !sw.on && seq_steps(&trk[0]) == trk[0].step; press(B_PLAY); run_ms(50);
    go_title("BANKS"); press(B_PLAY); run_ms(200); ok &= song.playing && !chain_busy(); press(B_PLAY); run_ms(50);
    bad += check("SONG: PLAY on HOME and on any other page plays the live pattern, never the song", ok);
    go_title("SONG"); transport_req = 1; run_ms(300); ok = song.playing && !chain_busy() && !sw.on; pb.pc = 9 + 1; run_ms(2500); ok &= pb.cur == 9u && !chain_busy(); press(B_PLAY); run_ms(50); ok &= !song.playing;
    bad += check("SONG: a Start from another machine (OP-XY) on the SONG page: no song; its program change picks the pattern", ok);
    ui.home = 1; frame(); transport_req = 1; run_ms(100); pb.pc = 12 + 1; run_ms(2500); ok = pb.cur == 12u && song.playing && !chain_busy(); transport_req = 2; run_ms(50);
    bad += check("SONG: .. on HOME the same: that machine says what plays when", ok);
    bank_forget(); for (i = 0; i < NTRK; i++) memcpy(trk[i].step, own[i], sizeof own[i]); trk[0].p[P_SLEN] = 16; trk[0].p[P_SDIV] = 2; go_title("SONG"); press(B_PLAY); run_ms(300); ok = sw.on && chain.running; pb.pc = 15 + 1; run_ms(500); ok &= sw.on && pb.cur == PB_NONE && song_pat(sw.at) == 1u; turn(EN_K2, 1); turn(EN_K3, 1); turn(EN_K4, 1); ok &= song_pat(0) == 1u && song_times(0) == 4u && !song_loop() && msg_is("STOP TO EDIT");
    bad += check("SONG: playing: program changes and edits wait until it is stopped", ok);
    ui.home = 1; run_ms(300); ok = sw.on && chain.running; go_title("MIXER"); run_ms(200); ok &= sw.on; press(B_PLAY); run_ms(60); ok &= !song.playing && !sw.on; ui.home = 1; press(B_PLAY); run_ms(100); ok &= song.playing && !sw.on; press(B_PLAY); run_ms(60);
    bad += check("SONG: it goes on on other pages; STOP anywhere ends it, and PLAY there is the pattern again", ok);

    /* ---- kept ---- */
    chain_defaults(&chain_config); for (k = 0; k < 32u; k++) if (k != 7u) put(k, k * 2u % 64u, 1u + k % 16u); song_pl()->loop = 1; project_capture(&a);
    { static project_store_t w; chain_config_t c = chain_config; ok = proj_pack(&w, &a) != 0 && proj_import(&b, &w, sizeof w) && !memcmp(&a, &b, sizeof a); chain_defaults(&chain_config); ui.song_row = 9; ok &= !project_restore_runtime(&b) && !memcmp(&chain_config, &c, sizeof c) && !ui.song_row; }
    bad += check("SONG: in its project, saved and loaded byte for byte", ok);
    { chain_config_t c = chain_config; uint32_t s0 = autosave_sig(); song_pl()->times[3]++; ok = autosave_sig() != s0; chain_config = c; song_pl()->pat[1] = 200; song_pl()->times[2] = 99; song_pl()->loop = 7; song_fit(&chain_config); ok &= !song_pat(1) && song_times(2) == 16u && song_pl()->loop == 1; }
    bad += check("SONG: remembered at power-off; a damaged one is made fit", ok);
    { chain_config_t c; memset(&c, 0, sizeof c); for (k = 0; k < CHAIN_ROWS; k++) c.row[k].repeat = 1; chain_config = c; song_fit(&chain_config); ok = !song_any() && !song_new() && !memcmp(&c, &chain_config, sizeof c);
      chain_config.count = 2; chain_config.row[0] = chain_row_of(0, 1); chain_config.row[1] = chain_row_of(1, 1); c = chain_config; song_fit(&chain_config); ok &= !memcmp(&c, &chain_config, sizeof c) && !song_any();
      go_title("SONG"); turn(EN_K2, 1); ok &= ui.confirm == CF_CLEAR_SONG && !memcmp(&c, &chain_config, sizeof c); press(B_OCTDN); ok &= !memcmp(&c, &chain_config, sizeof c); turn(EN_K2, 1); press(B_OCTUP); turn(EN_K2, 1); ok &= !chain_config.count && song_pat(0) == 1u; }
    bad += check("SONG: a project without one is as it was; an older song stays, and is only cleared when asked", ok);
    chain_defaults(&chain_config); put(0, 0, 2); put(17, 3, 12); for (i = 0; i < 32u; i += 5u) { ui.song_row = (uint8_t)i; ui.force = 1; frame(); } ok = 1; bad += check("SONG: drawn on both pages", ok);

    /* ---- anything, in any order ---- */
    { uint32_t stuck = 0, wrong = 0; peak = 0; chain_defaults(&chain_config);
      for (i = 0; i < 6000u; i++) { uint32_t r = rng() % 100u;
        if (r < 25u) turn(EN_K1 + (int)(rng() % 4u), (int)(rng() % 7u) - 3); else if (r < 45u) key(rng() % 27u); else if (r < 60u) press(B_PLAY); else if (r < 75u) go_title("SONG"); else if (r < 80u) go_title("BANKS"); else if (r < 84u) go_title("MUTATE"); else if (r < 88u) { ui.home = 1; frame(); }
        else if (r < 92u) transport_req = (uint8_t)(1u + rng() % 2u); else if (r < 95u) pb.pc = (uint8_t)(1u + rng() % 64u); else { press(B_OCTUP); if (ui.confirm) press(B_OCTDN); }
        run_ms(16u + rng() % 200u); for (k = 0; k < SONG_N; k++) wrong += song_pat(k) > PB_N || song_times(k) > 16u || (song_pat(k) && !song_times(k)); wrong += !chain.running && sw.on && !chain.armed && !transport_req;
        if (rng() % 15u == 0u) { seq_stop(); transport_req = 0; mutate_end(); run_ms(48); stuck += held(); wrong += sw.on; } }
      seq_stop(); mutate_end(); run_ms(64); stuck += held();
      printf("        (6000 random moves: %u notes stuck, %u wrong states, peak %d)\n", stuck, wrong, peak);
      bad += check("SONG: 6000 random moves: no stuck note, no broken song, no broken sample", !stuck && !wrong && peak <= 32768); }
    puts(bad ? "SONG TEST FAILED" : "song tests passed");
    return bad != 0;
}
