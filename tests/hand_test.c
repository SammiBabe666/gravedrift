/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.2: HAND (HOME > CLOCK KNOB 4), SOFT steps (STEP's FLAG), MENU > MIDI > CLOCK OUT, through the UI's and the
 * sequencer's own code. What plays is read from the packets SEQ OUT sends, block by block */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static struct { uint32_t t, ch, note, vel; } on[8192];
static uint32_t non, noff, now, mo, clk_t[4096], nclk, tr_t[64], tr_s[64], ntr, nboth;
static int32_t held[16][128];
static void drain(void)
{
    for (; mo != mo_w; mo++) {
        uint32_t p = midi_out_q[mo % MQ], st = (p >> 8) & 255u, d1 = (p >> 16) & 127u, d2 = p >> 24;
        if (st == 0xF8u) { if (nclk < 4096u) clk_t[nclk++] = now; }
        else if (st >= 0xF8u) { if (ntr < 64u) { tr_t[ntr] = now; tr_s[ntr++] = st; } }
        else if ((st & 0xF0u) == 0x90u) {
            if (non < 8192u) { on[non].t = now; on[non].ch = st & 15u; on[non].note = d1; on[non++].vel = d2; }
            held[st & 15u][d1]++;
        } else if ((st & 0xF0u) == 0x80u) { noff++; held[st & 15u][d1]--; }
        nboth++;
    }
    mo_r = mo_w;                                        /* (the computer takes everything) */
}
static void go(uint32_t ms)
{
    uint32_t n = 0, end = (uint32_t)((uint64_t)FS * ms / 1000u);
    static uint32_t frac;
    for (; n < end; n += CTL) {
        events_block(CTL);
        drain();
        now += CTL;
        frac += CTL * 1000u;
        while (frac >= FS) { frac -= FS; fm1_ms++; }
    }
}
static void reset(void)
{
    uint32_t i;
    ui_power_on();
    host_tracks_init();
    for (i = 0; i < NTRK; i++) { memset(trk[i].step, 0, sizeof trk[i].step); trk[i].p[P_SLEN] = 16; trk[i].p[P_SDIV] = 2; }
    song.g[G_ROUTE] = 0; song.g[G_BPM] = 120; song.g[G_SWING] = 0; song.g[G_CLOCK] = 0; song.g[G_HAND] = 0;
    usb.config = 1;
    ui_prefs2 |= (uint8_t)(PREF_SEQ_OUT >> 16);
    ui_prefs2 &= (uint8_t)~(PREF_CLK_OUT >> 16);
    frame();
    memset(held, 0, sizeof held);
    mo = mo_r = mo_w; non = noff = nclk = ntr = nboth = now = 0;
    memset(&midi_clock, 0, sizeof midi_clock); memset(&cko, 0, sizeof cko); midi_beat_samples = 0;
}
static void note(uint32_t t, uint32_t s, uint32_t n) { step_t *p = &trk[t].step[s]; p->time = ST_NOTE; p->note[p->n++] = (uint8_t)n; p->vel = 96; }
static void every(uint32_t t, uint32_t n) { uint32_t i; for (i = 0; i < 16u; i++) note(t, i, n); }
static int stuck(void) { uint32_t c, n; for (c = 0; c < 16u; c++) for (n = 0; n < 128u; n++) if (held[c][n]) return 1; return 0; }

int main(void)
{
    int bad = 0, ok;
    uint32_t i, k, step = FS / 8u, late, hi, lo, sum, soft, hard, prev;
    static project_t a, b;
    static project_store_t w;

    /* ---- HAND ---- */
    reset(); every(0, 60); seq_start(); go(8000);
    ok = non >= 63u;
    for (i = 0; i < non; i++) ok &= on[i].vel == 96u && (on[i].t + CTL) % step <= 2u * CTL;
    bad += check("HAND OFF (the default): every step on its start, at its own loudness", ok && GP[G_HAND].def == 0);

    reset(); every(0, 60); trk[0].step[4].flags = SF_ACCENT; note(0, 8, 64); note(0, 8, 67); every(1, 48);
    song.g[G_HAND] = 127; seq_start(); go(64000); seq_stop(); go(100);
    for (i = 0, ok = 1, hi = lo = sum = soft = hard = 0; i < non; i++) {
        late = (on[i].t + CTL / 2u) % step;
        if (late > step - 2u * CTL) late = 0;               /* (a block's rounding) */
        k = (on[i].t + CTL / 2u) / step % 16u;
        ok &= late <= FS * 60u / 1000u + 2u * CTL;
        hi = late > hi ? late : hi; sum += late;
        if (on[i].ch == 0 && k == 4u) ok &= on[i].vel == 127u;
        else { ok &= on[i].vel >= 50u && on[i].vel <= 122u; soft += on[i].vel < 80u; hard += on[i].vel > 104u; }
    }
    printf("ui:   HAND 100 %%: late %u ms at most, %u ms on average; %u softer, %u harder of %u\n", hi * 1000u / FS, sum / non * 1000u / FS, soft, hard, non);
    bad += check("HAND full: never early, at most 60 ms late, softer and harder, an accent stays 127", ok && hi > FS / 40u && soft > non / 8u && hard > non / 16u);
    for (i = 0, ok = 1, k = 0; i + 2u < non; i++)
        if (on[i].ch == 0 && on[i + 1u].ch == 0 && on[i + 1u].note == 64u) { k++; ok &= on[i].t == on[i + 1u].t && on[i + 2u].t == on[i].t && on[i].vel == on[i + 1u].vel; }
    bad += check("HAND: a chord's notes stay together", ok && k > 20u);
    bad += check("HAND: no note left on after STOP, none missed", !stuck() && non == noff && non >= 512u + 512u + 2u * 32u - 3u);

    reset(); every(0, 60); song.g[G_HAND] = 30; seq_start(); go(16000);
    for (i = 0, hi = 0; i < non; i++) { late = (on[i].t + CTL / 2u) % step; if (late > step - 2u * CTL) late = 0; hi = late > hi ? late : hi; }
    bad += check("HAND low: a little (under 17 ms)", hi < FS * 17u / 1000u && hi > FS / 500u);

    /* ties, slides, ratchets, fast steps, nudges, tempo changes, other DIVs, the knob turned while it plays */
    reset();
    for (i = 0; i < 4u; i++) {
        for (k = 0; k < 16u; k++) {
            uint32_t r = (i * 16u + k) * 2654435761u >> 24;
            if (r & 1u) note(i, k, 40u + (r >> 3)); else trk[i].step[k].time = r & 2u ? ST_TIE : ST_REST;
            if (r & 8u) trk[i].step[k].flags |= SF_SLIDE;
            if ((r & 0x30u) == 0x30u) step_set_ratchet(&trk[i].step[k], 3);
            if (r & 0x40u) step_set_nudge(&trk[i].step[k], (int32_t)(r & 15u) - 8);
        }
        trk[i].p[P_SDIV] = (int16_t)i; trk[i].p[P_SQNT] = (int16_t)(i & 1u);
    }
    song.g[G_HAND] = 127; seq_start(); prev = 1; ok = 1;
    for (i = 0; i < 200u; i++) {
        prev = prev * 1103515245u + 12345u;
        song.g[G_HAND] = (int16_t)(prev >> 16 & 127u) * (int16_t)(prev >> 24 & 1u);
        song.g[G_BPM] = (int16_t)(40u + (prev >> 8) % 200u);
        go(150);
    }
    seq_stop(); go(300);
    bad += check("HAND with ties, slides, ratchets, nudges, every DIV, knobs turning for 30 s: no note left on", ok && !stuck() && non > 200u);

    /* two tracks and the metronome do not drift apart: 200 bars later the steps start where they would */
    reset(); every(0, 60); trk[0].p[P_SLEN] = 16; song.g[G_HAND] = 127; seq_start(); go(60000); i = trk[0].seq_idx; k = trk[0].seq_pos;
    reset(); every(0, 60); seq_start(); go(60000);
    bad += check("HAND: the beat itself never moves (after a minute the sequencer is where it is without it)", trk[0].seq_idx == i && trk[0].seq_pos == k);

    /* the page, the project */
    reset(); go_title("CLOCK"); frame();
    turn(EN_K4, 3); ok = song.g[G_HAND] == 3; turn(EN_K4, -9); ok &= song.g[G_HAND] == 0;
    { char v[12]; const char *u; param_format(&GP[G_HAND], 0, v, &u); ok &= !strcmp(v, "OFF"); param_format(&GP[G_HAND], 127, v, &u); ok &= !strcmp(v, "100"); }
    bad += check("HOME > CLOCK: KNOB 4 is HAND, OFF .. 100 %", ok);
    song.g[G_HAND] = 77; song.g[G_BLOOM] = 55; project_capture(&a); ok = proj_pack(&w, &a) != 0 && proj_import(&b, &w, sizeof w) && b.g[G_HAND] == 77 && b.g[G_BLOOM] == 55;
    a.g[G_HAND] = 0; ok &= proj_pack(&w, &a) != 0 && w.raw[PROJ_HAND_OFF] == 0 && proj_import(&b, &w, sizeof w) && b.g[G_HAND] == 0 && b.g[G_BLOOM] == 55;
    bad += check("HAND is saved with the project; one from before 4.2 (0 there) loads with it OFF", ok);

    /* ---- SOFT ---- */
    reset(); note(0, 0, 60); song.sel = 0; go_title("STEP"); ui.cursor = 0; frame();
    turn(EN_K4, -1); ok = step_soft(&trk[0].step[0]) && !trk[0].step[0].flags;
    turn(EN_K4, -1); ok &= step_soft(&trk[0].step[0]) && trk[0].step[0].flags == SF_SLIDE; turn(EN_K4, -1); ok &= step_soft(&trk[0].step[0]);
    turn(EN_K4, 1); turn(EN_K4, 1); ok &= !step_soft(&trk[0].step[0]) && trk[0].step[0].vel == 96u && !trk[0].step[0].flags;
    turn(EN_K4, 1); ok &= trk[0].step[0].flags == SF_ACCENT; turn(EN_K4, 1); ok &= trk[0].step[0].flags == SF_SLIDE; turn(EN_K4, 1); ok &= trk[0].step[0].flags == (SF_SLIDE | SF_ACCENT);
    bad += check("STEP: FLAG goes S+S, SOFT, -, ACC, SLD, A+S", ok);
    reset(); note(0, 0, 60); note(0, 4, 60); trk[0].step[4].vel = SOFT_VEL; note(0, 8, 60); trk[0].step[8].flags = SF_ACCENT; seq_start(); go(1900);
    bad += check("SOFT plays quieter than a plain step, ACC louder", non == 3u && on[0].vel == 96u && on[1].vel == SOFT_VEL && on[2].vel == 127u);
    ok = 1; go_title("STEP"); for (i = 0; i < 40u; i++) frame();
    { static uint16_t s0[240 * 240]; ui.cursor = 0; ui_prefs |= PREF_ANIM_OFF; seq_stop(); frame(); frame(); turn(EN_K4, -1); frame(); frame(); memcpy(s0, host_screen, sizeof s0); ui.force = 1; frame(); ok = !memcmp(s0, host_screen, sizeof s0); }
    bad += check("SOFT is drawn at once", ok);
    project_capture(&a); ok = proj_pack(&w, &a) != 0 && proj_import(&b, &w, sizeof w) && step_soft(&b.t[0].step[4]) && !step_soft(&b.t[0].step[8]);
    bad += check("SOFT is saved with the project", ok);

    /* ---- CLOCK OUT ---- */
    reset(); every(0, 60); seq_start(); go(3000); seq_stop(); go(100);
    bad += check("CLOCK OUT OFF (the default): no clock, start or stop goes out", !nclk && !ntr);
    reset(); ui_prefs2 |= (uint8_t)(PREF_CLK_OUT >> 16); frame(); go(10000);
    bad += check("CLOCK OUT ON, stopped: 24 clocks a beat (120 BPM: 480 in 10 s), no start", nclk >= 479u && nclk <= 481u && !ntr);
    for (k = 40; k <= 240u; k += 25u) {
        uint32_t jit = 0, d; song.g[G_BPM] = (int16_t)k; go(500); nclk = 0; go(20000);
        for (i = 1, ok = 1; i < nclk; i++) { d = clk_t[i] - clk_t[i - 1u]; d = d > FS * 60u / 24u / k ? d - FS * 60u / 24u / k : FS * 60u / 24u / k - d; jit = d > jit ? d : jit; }
        ok = nclk >= k * 8u - 1u && nclk <= k * 8u + 1u && jit <= 2u * CTL;
        if (!ok) { printf("ui:   %u BPM: %u clocks, jitter %u\n", k, nclk, jit); break; }
    }
    bad += check("CLOCK OUT: the right number at 40 .. 240 BPM, evenly (within a block)", ok);
    song.g[G_BPM] = 120; every(0, 60); nclk = ntr = non = 0; k = now; transport_req = 1; go(4000); transport_req = 2; go(200);
    ok = ntr == 2u && tr_s[0] == 0xFAu && tr_s[1] == 0xFCu && tr_t[0] == k && non >= 31u && on[0].t == k;
    for (i = 0; i < nclk && clk_t[i] < k; i++) ;
    ok &= clk_t[i] == k;                                /* the first clock with the first step .. */
    for (i = 0; i < non; i++) { uint32_t want = i * 6u, t = clk_t[want]; ok &= (on[i].t > t ? on[i].t - t : t - on[i].t) <= 2u * CTL; }   /* .. and six a step */
    bad += check("CLOCK OUT: PLAY sends Start with the first note, six clocks a 1/16 step, STOP sends Stop", ok);
    ntr = 0; transport_req = 1; go(1000); transport_req = 3; go(1000); ok = ntr == 2u && tr_s[0] == 0xFAu && tr_s[1] == 0xFAu;
    ui_prefs2 &= (uint8_t)~(PREF_CLK_OUT >> 16); frame(); go(100); ok &= ntr == 3u && tr_s[2] == 0xFCu; nclk = 0; go(500); ok &= !nclk;
    bad += check("CLOCK OUT: GLO + PLAY starts it again; switched off while playing: Stop, then nothing", ok);
    /* CLK USB: nothing goes back */
    reset(); every(0, 60); ui_prefs2 |= (uint8_t)(PREF_CLK_OUT >> 16); song.g[G_CLOCK] = 1; frame(); go(50); transport_req = 1; go(2000);
    midi_enqueue(0x0Fu | 0xFAu << 8, 1); for (i = 0; i < 100u; i++) { midi_enqueue(0x0Fu | 0xF8u << 8, 1); go(20); }
    bad += check("CLOCK OUT with CLK USB: nothing goes back to the computer that sends the clock", !nclk && !ntr && song.playing && non > 10u);
    /* CLK TRS: the machine's clock passed on */
    reset(); every(0, 60); ui_prefs2 |= (uint8_t)(PREF_CLK_OUT >> 16); song.g[G_CLOCK] = 2; frame(); go(50);
    midi_enqueue(0x0Fu | 0xFAu << 8, 2);
    for (i = 0; i < 480u; i++) { midi_enqueue(0x0Fu | 0xF8u << 8, 2); go(20); }
    midi_enqueue(0x0Fu | 0xFCu << 8, 2); go(100);
    bad += check("CLOCK OUT with CLK TRS: the other machine's Start, every clock and its Stop passed on", nclk == 480u && ntr == 2u && tr_s[0] == 0xFAu && tr_s[1] == 0xFCu && tr_t[0] <= clk_t[0]);
    nclk = ntr = 0; go(1000); ok = !nclk; transport_req = 1; go(2000); ok &= nclk > 60u && ntr == 1u && tr_s[0] == 0xFAu;
    k = nclk; midi_enqueue(0x0Fu | 0xFAu << 8, 2); for (i = 0; i < 100u; i++) { midi_enqueue(0x0Fu | 0xF8u << 8, 2); go(20); }
    ok &= ntr == 2u && tr_s[1] == 0xFAu && nclk == k + 100u;
    bad += check("CLOCK OUT with CLK TRS and no clock: PLAY sends our own; the machine's Start takes over", ok);
    /* a computer that does not read: the clocks do not fill the queue */
    reset(); every(0, 60); ui_prefs2 |= (uint8_t)(PREF_CLK_OUT >> 16); frame(); ui_prefs2 &= (uint8_t)~(PREF_SEQ_OUT >> 16); frame();
    for (i = 0; i < 20000u; i++) events_block(CTL);
    bad += check("CLOCK OUT: nobody reading: clocks dropped, room left for notes", mo_w - mo_r <= 17u);
    puts(bad ? "HAND SOFT CLOCK OUT TEST FAILED" : "HAND SOFT CLOCK OUT tests passed");
    return bad != 0;
}
