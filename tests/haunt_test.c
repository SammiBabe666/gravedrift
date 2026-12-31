/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 3.2: HAUNT and the Low Way screen (haunt.c, haunt_ui.c, lowway.c) through the UI's own code. First of all: a delete
 * stays a delete. The deleted steps stay empty whatever HAUNT does, a project saved with ghosts is byte for byte the one
 * without, nothing of a ghost is on MIDI OUT, and at HAUNT 0 every sample is as if there were none. Then: ghosts sound,
 * quietly; give way to real notes; REST; what is no delete leaves none; the Low Way screen's time, its wake.
 * HAUNT_WAV=dir: a WAV of the start-up piece with half its bells deleted, HAUNT 0 then 60 */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

static uint32_t hsum;
static double sum2;
static int32_t peak;
static FILE *wf;
static void render(uint32_t n)
{
    int32_t o[2 * CTL];
    uint32_t i, k;
    for (; n; n -= k) {
        k = n < CTL ? n : CTL;
        mix_block(o, k);
        for (i = 0; i < 2u * k; i++) {
            int32_t a = o[i] < 0 ? -o[i] : o[i];
            if (a > peak) peak = a;
            sum2 += (double)o[i] * o[i];
            hsum = (hsum ^ (uint32_t)o[i]) * 16777619u;
        }
        if (wf)
            for (i = 0; i < k; i++) wav_put(wf, o[2 * i], o[2 * i + 1]);
    }
}
static void run_ms(uint32_t ms) { uint32_t i; for (i = 0; i < ms / 16u; i++) { frame(); render(FS * 16u / 1000u); } }
static step_t kept[NTRK][NSTEP];
static void keep(void) { uint32_t i; for (i = 0; i < NTRK; i++) memcpy(kept[i], trk[i].step, sizeof kept[i]); }
static int same(void) { uint32_t i; for (i = 0; i < NTRK; i++) if (memcmp(kept[i], trk[i].step, sizeof kept[i])) return 0; return 1; }
static void silence(void) { uint32_t i; for (i = 0; i < NTRK; i++) { trk_all_off(&trk[i]); memset(trk[i].v, 0, sizeof trk[i].v); } }
static uint32_t sounding(void) { uint32_t i, n = 0; for (i = 0; i < NTRK; i++) n += hn.t[i].ns; return n; }
static void fresh(void)                      /* DUNGEON, its steps known, no ghosts, stopped */
{
    ui_power_on();
    hn.amt = 0;
    memset(hn.t, 0, sizeof hn.t);
    song.master_q12 = 4096;
    gb_scene_load(5);
    frame();
    for (uint32_t i = 0; i < NTRK * NSTEP; i++) {   /* a note every fourth step, on all four */
        step_t *s = &trk[i / NSTEP].step[i % NSTEP];
        memset(s, 0, sizeof *s);
        s->time = i & 3u ? ST_REST : ST_NOTE;
        if (!(i & 3u)) { s->n = 1; s->note[0] = (uint8_t)(45u + i / NSTEP * 5u + i % 7u); s->vel = 90; }
        trk[i / NSTEP].p[P_SLEN] = 64;
    }
    haunt_forget(); frame();
}
static void step_page(uint32_t tr) { song.sel = (uint8_t)tr; go_page(GR_ROLL); frame(); }
static void clear_all(void)                  /* SEQ TOOLS' CLEAR on each track */
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) { song.sel = (uint8_t)i; tl_do(&trk[i], TL_CLEAR, 0); frame(); }
}
static uint32_t notes_all(void) { uint32_t i, j, n = 0; for (i = 0; i < NTRK; i++) for (j = 0; j < NSTEP; j++) n += trk[i].step[j].n || trk[i].step[j].hit; return n; }

static void seq_out_on(void) { ui_prefs2 |= PREF_SEQ_OUT >> 16; }

/* a run from the same state as another, echoes and all: in a process of its own; its numbers in R */
static struct { double sum[2]; uint32_t hash[2], rnd[2]; int ok; } *R;
#define APART(body) do { fflush(stdout); if (!fork()) { body; _exit(0); } wait(0); } while (0)

int main(void)
{
    int bad = 0, ok;
    uint32_t i, j, n, was, seen;
    double loud, faint;
    static project_t a, b;
    const char *dir = getenv("HAUNT_WAV");

    R = mmap(0, sizeof *R, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    /* ---- how loud: on every engine's first sounds */
    { double worst = 99.0; uint32_t e, p, we = 0, wp = 0;
      for (e = 0; e < NENGINES; e++) for (p = 0; p < ENGINES[e]->npresets && p < 12u && eng_ok(e); p++) {
          double l[2]; uint32_t q;
          if (preset_hidden(ENGINES[e], p) || e == ENGI_DRUM) continue;
          for (q = 0; q < 2u; q++) APART(
              ui_power_on(); song.master_q12 = 1024;   /* (half the knob: clear of the limiter, which would hold back the note and not its ghost) */ hn.amt = 0; memset(hn.t, 0, sizeof hn.t);
              for (i = 0; i < NTRK; i++) track_defaults_steps(&trk[i]);
              trk[0].eng_req = (uint8_t)e; apply_preset_to(&trk[0], p); run_ms(200); silence();
              trk[0].p[P_VOICE] = V_POLY;
              for (j = 0; j < 16u; j += 4u) { trk[0].step[j].time = ST_NOTE; trk[0].step[j].n = 1; trk[0].step[j].note[0] = 57; trk[0].step[j].vel = 96; }
              trk[0].p[P_SLEN] = 16; haunt_same(); frame();
              if (q) { for (j = 0; j < 16u; j++) step_clear(&trk[0].step[j]); frame(); hn.amt = 100; }
              sum2 = 0; seq_start(); run_ms(4000); R->sum[q] = sum2);
          l[0] = R->sum[0]; l[1] = R->sum[1];
          if (l[0] > 1e6) { double d = 10.0 * log10(l[0] / (l[1] + 1.0)); if (d < worst) worst = d, we = e, wp = p; }
      }
      printf("        (the least shy ghost: %s %s, %.1f dB under its note)\n", ENGINES[we]->name, ENGINES[we]->presets[wp].name, worst);
      bad += check("HAUNT: no engine makes a ghost as loud as a note", worst > 5.0); }

    /* ---- a delete stays a delete ---- */
    fresh();
    step_page(0);
    for (j = 0; j < NSTEP && !trk[0].step[j].n; j++) ;
    cursor_set(j); frame();
    n = trk[0].step[j].note[0];
    press(B_EDIT); frame();
    ok = !trk[0].step[j].n && gh[0][j].n && gh[0][j].note[0] == n && haunt_count() == 1u;
    bad += check("HAUNT: EDIT on STEP deletes the note; its ghost is kept apart", ok);
    clear_all();
    ok = notes_all() == 0u && haunt_count() > 20u;
    keep();
    song.sel = 0; go_title("HAUNT"); frame();
    turn(EN_K1, 20);
    ok &= hn.amt == 100u;
    seq_start(); seen = 0;
    for (i = 0; i < 60u * 60u; i++) { run_ms(16); seen += sounding() != 0u; ok &= same(); }
    ok &= notes_all() == 0u;
    printf("        (%u ghosts; one sounding in %u %% of a minute)\n", haunt_count(), seen * 100u / 3600u);
    bad += check("HAUNT 100, a minute: the ghosts play and every deleted step is still empty, byte for byte", ok && seen > 200u);
    project_capture(&b); was = haunt_count(); memset(gh, 0, sizeof gh); hn.amt = 0; project_capture(&a);
    bad += check("HAUNT: a project saved with ghosts is the one without them, byte for byte", was && !memcmp(&a, &b, sizeof a));
    seq_stop();

    /* ---- 0 = as if it were not there ---- */
    fresh();
    for (i = 0; i < NTRK; i++) for (j = i; j < NSTEP; j += 3u) step_clear(&trk[i].step[j]);
    frame();
    ok = haunt_count() > 10u;
    for (n = 0; n < 2u; n++)
        APART(if (n) memset(gh, 0, sizeof gh); hsum = 0; seq_start(); run_ms(20000); R->hash[n] = hsum; R->rnd[n] = rng_state);
    bad += check("HAUNT 0: 20 s with ghosts waiting and without any: the same samples, the same random numbers",
                 ok && R->hash[0] && R->hash[0] == R->hash[1] && R->rnd[0] == R->rnd[1]);

    /* ---- MIDI OUT ---- */
    fresh(); clear_all(); hn.amt = 100; seq_out = 1; seq_out_on(); usb.config = 1; mo_r = mo_w; was = mo_w; n = 0;
    seq_start(); for (i = 0; i < 1200u; i++) { events_block(CTL * 8u); n += sounding(); mo_r = mo_w; }
    bad += check("HAUNT: nothing of a ghost on MIDI OUT", n && mo_w == was);
    seq_stop(); ok = sounding() == 0u;
    bad += check("HAUNT: PLAY stops the ghosts too", ok);

    /* ---- how loud ---- */
    fresh(); silence(); sum2 = 0; seq_start(); run_ms(24000); loud = sum2; seq_stop();
    clear_all(); run_ms(6000); silence(); hn.amt = 100; peak = 0; sum2 = 0; seq_start(); run_ms(24000); faint = sum2; seq_stop();
    printf("        (all of them, HAUNT 100: %.1f dB under the notes)\n", 10.0 * log10(loud / (faint + 1.0)));
    bad += check("HAUNT 100: heard, well under the notes", faint > 0.0 && loud > faint * 8.0 && peak > 100);
    /* ---- it gives way ---- */
    fresh(); clear_all(); trk[0].p[P_VOICE] = V_MONO; hn.amt = 100; seq_start();
    for (i = 0; i < 4000u && !hn.t[0].ns; i++) { frame(); render(128); }
    ok = hn.t[0].ns != 0u; n = hn.t[0].snd[0];
    trk_note_on(&trk[0], n > 60u ? 40u : 90u, 100);
    ok &= !hn.t[0].ns && trk[0].mono_note == (n > 60u ? 40u : 90u) && trk[0].nmono == 1u;
    for (i = 0; i < 600u; i++) { frame(); render(256); ok &= !hn.t[0].ns; }
    ok &= trk[0].mono_note == (n > 60u ? 40u : 90u);
    trk_note_off(&trk[0], n > 60u ? 40u : 90u); ok &= !trk[0].mono_note;
    bad += check("HAUNT: a MONO track: a real note sends the ghost off, and none comes while it is held", ok);
    fresh(); clear_all(); trk[0].p[P_VOICE] = V_POLY; hn.amt = 100; seq_start();
    for (i = 0; i < 4000u && !hn.t[0].ns; i++) { frame(); render(128); }
    ok = hn.t[0].ns != 0u; n = hn.t[0].snd[0]; trk_note_on(&trk[0], n, 100); seq_stop();
    for (seen = 0, i = 0; i < NVOICE; i++) seen += trk[0].v[i].gate && trk[0].v[i].note == n && trk[0].v[i].vel == 100u;
    bad += check("HAUNT: a key played on a ghost's note is the key's: it holds when the ghost would end", ok && seen == 1u);

    /* ---- what is no delete ---- */
    fresh(); n = haunt_count();
    step_page(0); cursor_set(0); ok = !n;
    for (j = 0; j < NSTEP && !trk[0].step[j].n; j++) ;
    trk[0].step[j].note[0] += 2; frame(); ok &= haunt_count() == 0u;
    tl_do(&trk[0], TL_LEFT, 0); frame(); ok &= haunt_count() == 0u;
    tl_do(&trk[0], TL_REV, 0); frame(); ok &= haunt_count() == 0u;
    tl_do(&trk[0], TL_RANDOM, 0); frame(); ok &= haunt_count() == 0u;
    undo_swap(); frame(); ok &= haunt_count() == 0u;
    pat_load(&trk[0], 1); frame(); ok &= haunt_count() == 0u;
    gb_scene_load(2); frame(); ok &= haunt_count() == 0u;
    bad += check("HAUNT: a pitch changed, SHIFT, REVERSE, RANDOM, an undo, a phrase, a scene: no ghosts", ok);
    fresh(); clear_all(); ok = haunt_count() > 0u; gb_scene_load(3); frame(); ok &= haunt_count() == 0u;
    bad += check("HAUNT: other music: the ghosts of the old are gone", ok);
    fresh(); clear_all(); n = haunt_count(); undo_swap(); frame();
    bad += check("HAUNT: a CLEAR undone: those notes' ghosts are gone", haunt_count() < n);
    fresh(); set_engine_of(&trk[3], ENGI_DRUM); trk[3].step[0].time = ST_NOTE; trk[3].step[0].n = 0; trk[3].step[0].hit = 0xFF; frame(); step_clear(&trk[3].step[0]); frame(); ok = gh[3][0].hit != 0; trk[3].step[0].time = ST_NOTE; trk[3].step[0].hit = 0xFF; frame();
    bad += check("HAUNT: a drum hit deleted leaves its ghost; put back, none", ok && !gh[3][0].hit);

    /* ---- the page ---- */
    fresh(); clear_all(); keep(); go_title("HAUNT"); frame(); n = haunt_count();
    turn(EN_K2, 1); ok = haunt_count() == n; turn(EN_K2, 1); turn(EN_K2, 1); turn(EN_K2, 1); frame();
    bad += check("HAUNT: REST: every ghost gone for good; the steps as they were", ok && n && !haunt_count() && same());
    ok = lowway_min() == 2u; turn(EN_K3, -1); turn(EN_K3, 2); ok &= lowway_min() == 2u;
    bad += check("4.5.1: KNOB 3 of HAUNT does nothing any more", ok);
    hold(B_HOME); ui.menu_sel = MI_LOWWAY; frame(); ok = ui.menu == 1 && MI_TAB[MI_LOWWAY] == MTAB_SYSTEM && lowway_min() == 2u && str_eq(menu_vname(MI_LOWWAY, menu_get(MI_LOWWAY)), "2 MIN");
    turn(EN_K1, -1); ok &= lowway_min() == 1u; turn(EN_K1, -1); ok &= !lowway_min() && str_eq(menu_vname(MI_LOWWAY, menu_get(MI_LOWWAY)), "OFF"); turn(EN_K1, -1); ok &= !lowway_min();
    { static const uint8_t M[6] = {0, 1, 2, 5, 10, 20}; for (i = 1; i < 6u; i++) { turn(EN_K1, 1); ok &= lowway_min() == M[i] && menu_get(MI_LOWWAY) == i; } } turn(EN_K1, 1); ok &= lowway_min() == 20u;
    ui_lowway = 200; ok &= menu_get(MI_LOWWAY) == 2u && lowway_min() == 2u; press(B_HOME); ui_lowway = 0;
    bad += check("LOW WAY: MENU > SYSTEM, 2 MIN to begin with; OFF 1 2 5 10 20", ok && !ui.menu);
    ui_home_view = 0; menu_put(MI_ANIM, 1); ok = !ui_home_view; menu_put(MI_ANIM, 2); ok &= !ui_home_view; ui_home_view = HV_TRACKS; menu_put(MI_ANIM, 0); ok &= ui_home_view == HV_TRACKS; ui_home_view = 0;
    bad += check("4.5.1: ANIM leaves HOME as it is", ok);

    /* ---- the Low Way screen ---- */
    for (ok = 1, n = 0, i = 0; i < 11200u; i++) { uint32_t o = moth_open(i); ok &= o >= 88u && o <= 256u; n += o < 100u; }
    ok &= n > 500u && moth_open(0) > 250u && moth_open(280) < 100u && moth_open(5000) == 256u;
    { uint32_t w[2] = {0, 0}, k, x;                       /* how wide she is, wings spread and raised; the body the same */
      for (k = 0; k < 2u; k++) { lw.tm = 0; fm1_ms += 50u; lowway_moth(k ? 280u : 5000u);
          for (x = 0; x < cv_w; x++) for (j = 0; j < cv_h; j++) if (cv_px[j * cv_w + x] != swap16(T_BG)) { w[k]++; break; } }
      printf("        (the moth %u px wide, her wings raised %u)\n", w[0], w[1]);
      ok &= w[0] >= 64u && w[1] > 20u && w[1] < 40u; lw.tm = 0; }
    bad += check("LOW WAY: the moth beats her wings, and glides", ok);
    ok = NELEM(LW_SAY) % LW_NEXT != 0u; { static uint8_t sn[256];
      for (i = n = 0; i < NELEM(LW_SAY); i++, n = (n + LW_NEXT) % NELEM(LW_SAY)) {
          ok &= !sn[n]; sn[n] = 1;
          for (j = 0; j < 2u; j++) { const char *c; int w = text_w(&AF_M, LW_SAY[i][j]); if (w > 234) printf("        too wide: %s\n", LW_SAY[i][j]), ok = 0;
              for (c = LW_SAY[i][j]; *c; c++) ok &= *c == ' ' || glyph_at(&AF_M, fold(&AF_M, (uint8_t)*c)) >= 0; } } }
    printf("        (%u lines)\n", (unsigned)NELEM(LW_SAY));
    bad += check("LOW WAY: every line fits, has its letters, and comes once before any comes twice", ok);
    fresh(); run_ms(400); go_home(); frame();
    frames(118000); ok = !lw.on; frames(4000); ok &= lw.on && !scrn.eat && scrn.st == SCR_ON;
    bad += check("LOW WAY: after 2 minutes alone, not before", ok);
    frames(200000); ok = lw.on;
    n = gates(); key_down(white(5)); events_block(CTL); frame();
    ok &= !lw.on && !ui.force; events_block(CTL); ok &= gates() > n; key_up(white(5)); frame();
    bad += check("LOW WAY: a key plays at once and brings the page back", ok);
    frames(123000); ok = lw.on; press(B_HOME); ok &= !lw.on && !ui.home && cur_page()->graph == GR_TRK;
    frames(123000); ok &= lw.on; go_title("CLOCK"); n = (uint32_t)song.g[G_BPM]; turn(EN_K1, 1); frame(); ok &= !lw.on && (uint32_t)song.g[G_BPM] == n + 1u;
    bad += check("LOW WAY: a button and a knob do their job too: nothing swallowed", ok);
    confirm_open(CF_CLEAR_SEQ, 0); frames(130000); ok = !lw.on && ui.confirm; press(B_OCTDN);
    ui_lowway = 1; frames(400000); ok &= !lw.on; ui_lowway = 0;
    bad += check("LOW WAY: never over a question; never when OFF", ok);
    scr_put(1); frames(130000); ok = lw.on && scrn.st == SCR_ON; frames(180000); ok &= !lw.on && scrn.st == SCR_OFF; scr_put(0);
    bad += check("LOW WAY: SCREEN OFF still darkens the panel at its time", ok);

    if (dir) {
        char path[512];
        snprintf(path, sizeof path, "%s/haunt.wav", dir); wf = fopen(path, "wb"); wav_hdr(wf, FS * 50u);
        for (n = 0; n < 2u; n++) {
            fresh();
            for (i = 0; i < NTRK; i++) for (seen = 0, j = 0; j < NSTEP; j++) if (trk[i].step[j].n || trk[i].step[j].hit) { if (i != 1u && seen++ % 3u) step_clear(&trk[i].step[j]); }
            frame(); hn.amt = n ? 60 : 0; silence(); rng_state = 77u; seq_start(); run_ms(23000); seq_stop(); run_ms(2000);
        }
        fclose(wf); wf = 0;
    }
    puts(bad ? "HAUNT TEST FAILED" : "haunt tests passed");
    return bad != 0;
}
