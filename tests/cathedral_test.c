/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.3.1, the drawing (cath.c): the rose window's 16 panes are the selected track's 16 steps, on the pages it belongs on */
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

static void draw(void) { uint32_t k; ui.msg_t = 0; ui.hot_t = 0; ui.force = 1; for (k = 0; k < 4u; k++) ui_draw(); }
/* pane i's colour, off its middle (the scope's line crosses some of them) */
static uint16_t pane(uint32_t i, int32_t d)
{
    static const int8_t P[16][2] = {{0,-53},{20,-49},{37,-37},{49,-20},{53,0},{49,20},{37,37},{20,49},{0,53},{-20,49},{-37,37},{-49,20},{-53,0},{-49,-20},{-37,-37},{-20,-49}};
    int32_t R = (int32_t)graph_h() / 2 - 5;
    return host_screen[((int32_t)graph_y() + (int32_t)graph_h() / 2 + P[i][1] * R / 74 + d) * 240 + 120 + P[i][0] * R / 74];
}
static int is(uint32_t i, uint16_t c) { return pane(i, 4) == swap16(c) || pane(i, -4) == swap16(c) || pane(i, 2) == swap16(c); }
int main(void)
{
    int bad = 0, ok; uint32_t i, p, n;
    BANKS_FLASH(); ui_power_on(); bank_boot(); fresh(); tune(); ui.home = 1;
    for (p = 0, ok = 1; p < NPALETTES; p++) {
        settings.palette = (uint8_t)p; palette_set(p); draw();
        for (i = 0; i < 16u; i++) ok &= is(i, ux_mix(T_SURF, i & 1u ? T_THEME : T_ACCENT, trk[0].step[i].time == ST_NOTE ? 34 : 11));
    }
    bad += check("rose: stopped: a pane for each of the 16 steps, coloured where there is a note, in every palette", ok);
    settings.palette = UI_DRIFT_INDEX; palette_set(UI_DRIFT_INDEX); trk[0].p[P_SLEN] = 40; note(0, 20, 50, 0); note(0, 35, 50, 0); seq_start();
    for (n = 0, ok = 1, p = 99; n < 5000u; n++) {
        frame(); render(FS * 4u / 1000u);
        if (trk[0].seq_idx == p) continue;
        p = trk[0].seq_idx; draw(); ok &= is(p % 16u, ux_mix(T_SURF, T_ACCENT, 54));
        for (i = 0; i < 16u; i++) if (i != p % 16u) { uint32_t s = p / 16u * 16u + i; ok &= is(i, ux_mix(T_SURF, i & 1u ? T_THEME : T_ACCENT, s < 40u && trk[0].step[s].time == ST_NOTE ? 34 : 11)); }
    }
    bad += check("rose: playing 40 steps: the step that plays is lit, its 16 are shown, nothing past LEN", ok);
    go_title("ENV"); draw(); for (ok = 1, i = 0; i < 40u; i++) { p = trk[0].seq_idx; while (trk[0].seq_idx == p) { frame(); render(FS * 4u / 1000u); } frame(); frame(); ok &= is(trk[0].seq_idx % 16u, ux_mix(T_SURF, T_ACCENT, 54)); }
    bad += check("rose: a page that stands still (ENV) follows the steps by itself", ok); seq_stop();
    { static const char *const ON[5] = {"ENV", "LFO", "REVERB", "FX", "CLOCK"}, *const OFF[8] = {"SEANCE", "STEP", "BANKS", "PRESETS", "MUTATE", "ANSWER", "HAUNT", "SONG"};
      for (ok = 1, i = 0; i < 5u; i++) { go_title(ON[i]); ok &= ca_glass(); } for (i = 0; i < 8u; i++) { go_title(OFF[i]); ok &= !ca_glass(); } }
    bad += check("rose: on the pages with a curve, not where small notes, names and numbers are", ok);
    draw_splash(); for (ok = 1, i = 0; i < 8u; i++) { splash_light(i); ok &= (host_screen[(SPL_ROSE_Y - 40) * 240 + 120] == swap16(ux_mix(T_BG, T_ACCENT, 80))) == (i > 0u); } ok &= SPL_LIT == 7u;
    bad += check("power-on: the panes light from the top", ok);
    { chain_pattern_t *q = &kept_idea.next; uint16_t a, b; pb_capture(q); bank_write(4, q); bk_sel = 0; go_title("BANKS"); draw(); a = host_screen[(Y_GRAPH + 52) * 240 + 13 + 27 * 4 + 3]; b = host_screen[(Y_GRAPH + 52) * 240 + 13 + 27 * 5 + 3]; ok = a == swap16(ux_mix(T_SURF, T_ACCENT, 38)) && b != a; bank_write(4, 0); }
    bad += check("banks: a saved pattern's window is lit, an empty one's is not", ok);
    puts(bad ? "CATHEDRAL TEST FAILED" : "cathedral tests passed");
    return bad != 0;
}
