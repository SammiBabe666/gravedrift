/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.5.2: a pattern longer than 16 steps, playing: STEP shows the 16 that sound; editing holds the page on the
 * cursor's for 4 s; STOP goes back to it. Real buttons and knobs, built as the firmware is */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static uint32_t acc, seen, wrong, jumps;                    /* pages shown (bits); frames on another page than the music's; page changes */
static void play(uint32_t ms)                          /* the audio, and a frame about every 16 ms */
{
    int32_t o[2 * CTL]; uint32_t i, was = ui.bank;
    seen = wrong = jumps = 0;
    for (i = 0; i < ms * (FS / 1000u) / CTL; i++) {
        mix_block(o, CTL);
        if ((acc += CTL * 1000u) < 16u * FS) continue;
        acc -= 16u * FS;                               /* (frame() moves fm1_ms by 16) */
        frame();
        seen |= 1u << ui.bank; wrong += song.playing && ui.bank != TSEL->seq_idx / 16u;
        jumps += ui.bank != was; was = ui.bank;
    }
}
static void start(void) { transport_req = 1; play(30); }
static void stop(void) { transport_req = 2; play(60); }
static void fill(uint32_t len, int wide)
{
    uint32_t i; track_t *t = TSEL;
    for (i = 0; i < NSTEP; i++) { step_clear(&t->step[i]); if (i < len) { t->step[i].n = 1; t->step[i].time = ST_NOTE; t->step[i].vel = 100; t->step[i].note[0] = (uint8_t)(wide ? (i & 1u ? 90u : 40u) + i / 16u : 60u + i % 5u); } }
    t->p[P_SLEN] = (int16_t)len;
}
int main(void)
{
    static const uint8_t LEN[] = {1, 12, 16, 17, 24, 32, 33, 48, 64};
    int bad = 0, ok; uint32_t i, n, bar; char s[70]; step_t was[NSTEP]; track_t *t;
    ui_power_on(); go_home(); frame(); t = TSEL; lowway_put(0); song.g[G_BPM] = 240; bar = 1000u;   /* (16 steps: 1 s) */
    for (i = 0; i < sizeof LEN; i++) {
        n = (LEN[i] + 15u) / 16u;
        fill(LEN[i], 0); go_page(GR_ROLL); cursor_set(0); frame(); start(); play(2u * n * bar + 300u);
        ok = seen == (1u << n) - 1u && !wrong && (n > 1u ? jumps >= n : !jumps);
        stop(); ok &= ui.bank == 0u && ui.cursor == 0u;
        snprintf(s, sizeof s, "LEN %u: %u page(s) shown as they play, round again, then the cursor's", LEN[i], n); bad += check(s, ok);
    }
    fill(64, 0); go_page(GR_ROLL); cursor_set(20); frame(); bad += check("stopped: the cursor's page", ui.bank == 1u);
    turn(EN_K1, 1); play(150); start(); ok = ui.bank == 0u; play(2300); bad += check("PLAY right after an edit: with the music at once", ok && !wrong && ui.bank == 2u);
    memcpy(was, t->step, sizeof was);
    turn(EN_K1, 1); ok = ui.bank == 1u && ui.cursor == 22u; play(3500); bad += check("KNOB 1 while it plays: the cursor's page, and it stays", ok && seen == 2u);
    play(700); n = wrong; play(1500); bad += check("  4 s later: with the music again", n && !wrong && !memcmp(was, t->step, sizeof was));
    for (ok = 1, i = 0; i < 3u; i++) { turn(EN_K3, i & 1u ? -1 : 1); play(2500); ok &= seen == 2u; } bad += check("  each touch starts the 4 s anew", ok);
    play(4100); turn(EN_PRESET, 1); play(1500); bad += check("PRESETS (the note's length): the same", ui.cursor / 16u == ui.bank && seen == 1u << ui.bank);
    play(4100); i = ui.cursor; press(B_EDIT); ok = msg_is("STEP CLEARED") && !t->step[i].n; play(1500); bad += check("EDIT clears the cursor's step, and shows it", ok && seen == 1u << (ui.cursor / 16u));
    stop(); ok = ui.bank == ui.cursor / 16u; bad += check("STOP: the cursor's page", ok);
    /* the pages' notes are in view, spread far or not */
    fill(64, 1); for (i = 16; i < 32u; i++) t->step[i].note[0] = (uint8_t)(i & 1u ? 100 : 60); go_page(GR_ROLL); cursor_set(0); frame(); start(); play(1500);
    ok = ui.bank == 1u && proll.lo == 80u - PR_ROWS / 2u; bad += check("notes spread far: the view is the page's, not the cursor's", ok); stop();
    /* the footer's steps on other pages; another track with its own length */
    fill(32, 0); go_page(GR_TRK); start(); play(2100); bad += check("on another page: the footer's steps go with it", seen == 3u && !wrong);
    go_home(); play(2100); bad += check("  and on HOME", seen == 3u && !wrong); stop();
    song.sel = 1; t = TSEL; fill(16, 0); trk[1].p[P_SLEN] = 16; go_page(GR_ROLL); cursor_set(0); start(); play(2100); ok = seen == 1u;
    song.sel = 0; play(2100); ok &= seen == 3u && !wrong; stop(); bad += check("another track: its own pages", ok);
    /* a pattern shorter comes on while it plays */
    fill(64, 0); go_page(GR_ROLL); cursor_set(60); start(); play(3300); TSEL->p[P_SLEN] = 16; play(1500); ok = ui.bank == 0u && ui.cursor < 16u; stop(); bad += check("LEN gets shorter while it plays: page 1", ok);
    /* recorded live: with the music */
    fill(32, 0); go_page(GR_ROLL); cursor_set(0); song.rec = 1; start(); play(500); key_down(0); play(200); key_up(0); play(1500); ok = seen == 3u && !wrong; stop(); song.rec = 0; bad += check("recorded live: the page goes on", ok);
    /* the DRUM grid: its keys are the steps of the page shown */
    select_engine(ENGI_DRUM); t = TSEL; fill(64, 0); for (i = 0; i < NSTEP; i++) step_clear(&t->step[i]);
    go_page(GR_ROLL); song.rec = 1; cursor_set(0); ui.lane = 0; start(); play(4200); bad += check("DRUM grid: its pages go by too", grid_on() && seen == 15u && !wrong);
    stop(); start(); play(1300); ok = ui.bank == 1u; key_down(key_at(0, 2)); frame(); ok &= ui.cursor == 18u && step_lanes(&t->step[18]) == 1u; play(2000); ok &= seen == 2u; key_up(key_at(0, 2)); frame();
    key_down(key_at(0, 5)); frame(); key_up(key_at(0, 5)); play(500); ok &= step_lanes(&t->step[21]) == 1u && ui.bank == 1u; bad += check("  a key: the step seen; the page stays, the next key too", ok);
    play(2500); key_down(key_at(0, 2)); play(6000); ok = seen == 2u && step_lanes(&t->step[18]) == 1u; key_up(key_at(0, 2)); frame(); play(100); ok &= !step_lanes(&t->step[18]) && step_lanes(&t->step[21]) == 1u;
    bad += check("  a hit held 6 s: the page stays, let go: that hit goes, no other", ok);
    play(4300); i = ui.bank; key_down(key_at(1, GK_PGUP)); frame(); key_up(key_at(1, GK_PGUP)); ok = !wrong || ui.bank == (i + 1u) % 4u; play(2000); ok &= ui.bank == (i + 1u) % 4u && ui.cursor / 16u == ui.bank; bad += check("  the page key: the next page, and it stays", ok); stop();
    cursor_set(21); frame(); key_down(key_at(0, 5)); play(300); start(); play(500); ok = ui.bank == 1u && step_lanes(&t->step[21]) == 1u; turn(EN_K1, 1); ok &= motion_lock_steps(0) == (uint64_t)1 << 21; key_up(key_at(0, 5)); play(100); ok &= step_lanes(&t->step[21]) == 1u; stop();
    bad += check("  PLAY with a hit held: its page stays, a lock goes on it, the hit too", ok);
    printf(bad ? "FOLLOW TEST FAILED\n" : "follow: all ok\n");
    return bad != 0;
}
