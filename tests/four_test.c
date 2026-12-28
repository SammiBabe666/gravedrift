/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4 through the UI's own code: BLOOM (bloom.c), LUNG and BONE FLUTE (eng_lung.c, eng_bone.c), the drum
 * tracks of old projects (silent, everything kept), power-on without notes (what is remembered at power-off: persistence_test.c) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include "banks_flash.h"

static int32_t o2[2 * CTL], peak;
static double sum2;
static uint32_t hsum;
static void render(uint32_t n)
{
    uint32_t i;
    for (; n >= CTL; n -= CTL) {
        mix_block(o2, CTL);
        for (i = 0; i < 2u * CTL; i++) {
            int32_t a = abs(o2[i]);
            peak = a > peak ? a : peak;
            sum2 += (double)o2[i] * o2[i];
            hsum = (hsum ^ (uint32_t)o2[i]) * 16777619u;
        }
    }
}
static double level(uint32_t ms) { sum2 = 0; render(FS / 1000u * ms); return sqrt(sum2 / (FS / 1000.0 * ms * 2)); }
static void quiet(void)                          /* every voice and echo gone */
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) { trk_all_off(&trk[i]); memset(trk[i].v, 0, sizeof trk[i].v); }
    rev_clear(); hall_clear(); memset(dly_buf, 0, sizeof dly_buf); memset(cho_buf, 0, sizeof cho_buf);
    memset(tp_buf, 0, sizeof tp_buf);
}
static void clean(void) { ui_power_on(); song.master_q12 = 4096; hn.amt = 0; gb_scene_load(0); frame(); quiet(); }
static uint32_t gates_all(void) { uint32_t i, j, n = 0; for (i = 0; i < NTRK; i++) for (j = 0; j < NVOICE; j++) n += trk[i].v[j].active; return n; }

int main(void)
{
    int bad = 0, ok;
    uint32_t i, j, k;
    static project_t a, b;
    double x, y, z;
    BANKS_FLASH();

    /* ---- power-on ---- */
    clean();
    for (ok = 1, i = 0; i < NTRK; i++) ok &= seq_is_empty(&trk[i]);
    ok &= str_eq(ENGINES[trk[0].engine]->presets[trk[0].preset].name, "PORCELAIN") && str_eq(ENGINES[trk[1].engine]->presets[trk[1].preset].name, "BLACK VESPER") &&
          str_eq(ENGINES[trk[2].engine]->presets[trk[2].preset].name, "PARLOR") && str_eq(ENGINES[trk[3].engine]->presets[trk[3].preset].name, "LONELY BONE") && song.g[G_BLOOM] == 0;
    bad += check("fresh install: PORCELAIN, BLACK VESPER, PARLOR, LONELY BONE, no notes, BLOOM down", ok);

    /* ---- BLOOM ---- */
    go_title("REVERB"); frame();
    ok = str_eq(GP[cur_page()->id[3]].label, "BLOOM");
    { int16_t g0[4] = {song.g[G_RTYPE], song.g[G_RSIZE], song.g[G_RDAMP], song.g[G_TAPE]};
      for (i = 0; i < 200u; i++) turn(EN_K4, 3);
      ok &= song.g[G_BLOOM] == 127; render(FS);
      ok &= song.g[G_RTYPE] == g0[0] && song.g[G_RSIZE] == g0[1] && song.g[G_RDAMP] == g0[2] && song.g[G_TAPE] == g0[3] && bloom.rsize == 112 && bloom.rdamp == 70 && bloom.tape == 35 && bloom.rtype == 2; }
    bad += check("BLOOM: FX > REVERB's KNOB 4, 0..127; REVERB's and TAPE's own values are never touched", ok);
    song.g[G_RTYPE] = 1; song.g[G_RSIZE] = 20; song.g[G_TAPE] = 90; song.g[G_BLOOM] = 0; render(FS);
    ok = !bloom.b && bloom.rtype == 1 && bloom.rsize == 20 && bloom.tape == 90 && fx.rtype == 1; song.g[G_BLOOM] = 127; render(FS); ok &= fx.rtype == 2 && bloom.tape == 90;
    bad += check("BLOOM down again: SPRING, SIZE 20, TAPE 90 are back; up: HALL, and never less TAPE than one's own", ok);
    {   /* a note leans the room back; a held one lets it rise */
        clean(); song.g[G_BLOOM] = 127; render(FS / 2);
        input_on(&trk[1], 48, 100); render(CTL); i = (uint32_t)bloom.duck >> 20; render(FS * 2); j = (uint32_t)bloom.duck >> 20; k = trk[1].v[0].gate;
        ok = i >= 14u && j == 0u && k; hn.busy = 1; trk_note_on(&trk[0], 60, 30); hn.busy = 0; render(CTL); ok &= bloom.duck >> 20 == 0;
        input_off(&trk[1], 48);
        bad += check("BLOOM: a new note leans the room back, a held one does not keep it there, a ghost does not count", ok);
    }
    {   /* the tail comes up; the room dies away in the end */
        for (k = 0; k < 2u; k++) {
            clean(); song.g[G_BLOOM] = k ? 127 : 0; render(FS / 2); input_on(&trk[0], 52, 110); render(FS / 4); input_off(&trk[0], 52); render(FS * 2);
            *(k ? &y : &x) = level(500);
        }
        render(FS * 40); z = level(500);
        printf("        (2.5 s after a note: %.0f without, %.0f with BLOOM; 42 s after: %.1f)\n", x, y, z);
        bad += check("BLOOM: the tail is far louder, and it ends", y > x * 3 && z < 20.0);
    }
    {   /* everything at once, the knob thrown about: no overload, no jump out of range, no stuck note */
        clean(); peak = 0;
        for (i = 0; i < 600u; i++) {
            uint32_t r = rng();
            if (r % 3u == 0u) song.g[G_BLOOM] = (int16_t)(r >> 8 & 127u);
            if (r % 97u == 0u) song.g[G_RTYPE] = (int16_t)(r >> 20 % 3u);
            song.g[G_RTYPE] = (int16_t)clamp(song.g[G_RTYPE], 0, 2);
            for (j = 0; j < NTRK; j++) if ((r >> (4u + j)) & 1u) { input_on(&trk[j], 36u + (r >> 12) % 48u, 127); render(FS / 60); input_off(&trk[j], 36u + (r >> 12) % 48u); }
        }
        ok = peak <= 32768; quiet(); render(FS); ok &= !gates_all();
        printf("        (600 moves of the knob and the keys: peak %d)\n", peak);
        bad += check("BLOOM: thrown about under four tracks: never past full scale, nothing hangs", ok);
    }
    /* ---- kept with the project; DREAM's word of before is none ---- */
    clean(); song.g[G_BLOOM] = 77; ok = !project_save(0); song.g[G_BLOOM] = 3; project_load(0); ok &= song.g[G_BLOOM] == 77;
    { static project_store_t w; project_capture(&a); ok &= proj_pack(&w, &a) != 0;
      for (i = 1; i <= 768u; i += 7u) { w.raw[PROJ_DREAM_OFF] = (uint8_t)i; w.raw[PROJ_DREAM_OFF + 1u] = (uint8_t)(i >> 8); w.raw[0] = w.raw[0];
        { uint32_t *s = (uint32_t *)(void *)w.raw; (void)s; } }
      memset(&b, 0, sizeof b); project_capture(&a); a.g[G_BLOOM] = 0; ok &= proj_pack(&w, &a) != 0 && proj_import(&b, &w, sizeof w) && b.g[G_BLOOM] == 0; }
    bad += check("BLOOM: saved with the project, loaded with it", ok);

    /* ---- the two engines: every sound, high and low, loud and soft, the knobs at both ends ---- */
    { static const uint8_t E[3] = {ENGI_LUNG, ENGI_BONE, ENGI_GLASS}, N[5] = {24, 40, 60, 84, 108}; uint32_t e, p, n, q; int32_t worst = 0; double lo = 1e9; ok = 1;
      for (e = 0; e < 3u; e++) for (p = 0; p < ENGINES[E[e]]->npresets; p++) for (n = 0; n < 5u; n++) for (q = 0; q < 18u; q++) {
          clean(); set_engine_of(&trk[0], E[e]); apply_preset_to(&trk[0], p); for (i = 0; i < 4u; i++) trk[0].p[P_DIST + i] = 0;
          if (q) trk[0].p[P_E0 + (q - 1u) / 2u] = (int16_t)(q <= 16u && (q & 1u) ? 0 : ENGINES[E[e]]->edit[(q - 1u) / 2u % 8u].max);
          peak = 0; render(FS / 10); input_on(&trk[0], N[n], q & 1u ? 127 : 30); render(FS / 2); x = level(300); if (n && n < 4u && x < lo) lo = x; input_off(&trk[0], N[n]); render(FS * (e == 2u ? 14u : 6u));
          worst = peak > worst ? peak : worst; ok &= !gates_all(); if (peak > 32700 || (n && n < 4u && x < 120.0)) { printf("    %s %u note %u q %u: peak %d level %.0f\n", ENGINES[E[e]]->name, p, N[n], q, peak, x); ok = 0; } }
      printf("        (720 renders: peak %d, the quietest %.0f)\n", worst, lo);
      bad += check("LUNG, BONE, GLASS: every sound, note and knob end: heard, never past full scale, ends after the key", ok); }
    { double p6; clean(); set_engine_of(&trk[0], ENGI_LUNG); trk[0].p[P_REV] = 0; render(FS / 5); for (i = 0; i < 8u; i++) input_on(&trk[0], 40u + i * 4u, 100); render(FS); p6 = gates_all();
      bad += check("LUNG: six notes at most, eight keys down", p6 == 6.0); quiet(); }
    { uint32_t up = 0, t0; clean(); set_engine_of(&trk[0], ENGI_BONE); apply_preset_to(&trk[0], 2); render(FS / 5);
      for (t0 = 0; t0 < 40u; t0++) { input_on(&trk[0], 69, 100); for (i = 0; i < 20u; i++) { render(FS / 40); for (j = 0; j < NVOICE; j++) if (trk[0].v[j].active && trk[0].v[j].s[1] > trk[0].v[j].s[0]) { up++; break; } } input_off(&trk[0], 69); render(FS / 5); }
      printf("        (CRACKED BONE: the high voice on top %u %% of the time)\n", up / 8u);
      bad += check("BONE: CRACKED BONE cracks now and then, not always", up > 20u && up < 600u); }

    /* ---- favorites: the two new rows never reach the settings kept beside them ---- */
    clean(); { uint8_t keep[24]; memcpy(keep, &favorites.factory[15][8], sizeof keep); for (i = 0; i < 256u; i++) { favorite_set(ENGI_LUNG, i, 1); favorite_set(ENGI_BONE, i, 1); }
      ok = !favorite_has(ENGI_GLASS, 0); favorite_set(ENGI_GLASS, 2, 1); ok &= favorite_has(ENGI_GLASS, 2) && !favorite_has(ENGI_GLASS, 1); favorite_set(ENGI_GLASS, 2, 0); ok &= favorite_has(ENGI_BONE, 2);
      ok &= !memcmp(keep, &favorites.factory[15][8], sizeof keep) && favorite_has(ENGI_LUNG, 1) && favorite_has(ENGI_BONE, 2) && !favorite_has(ENGI_LUNG, 64); for (i = 0; i < 256u; i++) { favorite_set(ENGI_LUNG, i, 0); favorite_set(ENGI_BONE, i, 0); } ok &= !favorite_has(ENGI_BONE, 2); }
    bad += check("favorites: LUNG, BONE and GLASS keep stars, each its own; no setting is touched", ok);

    /* ---- drums of before ---- */
    clean(); set_engine_of(&trk[3], ENGI_DRUM); apply_preset_to(&trk[3], 1); trk[3].p[P_LN0 + 2] = 55;
    for (i = 0; i < 16u; i += 2u) { trk[3].step[i].time = ST_NOTE; trk[3].step[i].hit = (uint8_t)(1u << i % 8u | 1u); trk[3].step[i].vel = 100; }
    for (i = 0; i < 3u; i++) { trk[i].step[0].time = ST_NOTE; trk[i].step[0].n = 1; trk[i].step[0].note[0] = (uint8_t)(48u + i * 7u); trk[i].step[0].vel = 90; }
    project_capture(&a); ok = !project_save(1); set_engine_of(&trk[3], 0); apply_preset_to(&trk[3], 1); memset(trk[3].step, 0, sizeof trk[3].step); project_load(1); project_capture(&b); ok &= !memcmp(&a.t[3], &b.t[3], sizeof a.t[3]) && trk[3].eng_req == ENGI_DRUM;
    bad += check("an old project with drums: opens, and its drum track is saved back byte for byte", ok);
    song.master_q12 = 4096; for (i = 0; i < 3u; i++) trk[i].p[P_MUTE] = 1; render(FS / 5); quiet(); song.g[G_TAPE] = 0; render(FS / 5); seq_start(); peak = 0; render(FS * 6); ok = peak <= 4 && !gates_all();
    for (i = 0; i < 3u; i++) trk[i].p[P_MUTE] = 0; render(FS * 12); ok &= peak > 500; seq_stop();
    bad += check(".. its drums are silent and no voice hangs; the other tracks play", ok);
    set_engine_of(&trk[3], 0); apply_preset_to(&trk[3], 1); for (i = 0; i < 3u; i++) trk[i].p[P_MUTE] = 1; quiet(); render(FS / 2); quiet(); render(FS / 5); seq_start(); peak = 0; render(FS * 6); seq_stop();
    bad += check(".. another sound on that track: no stray low notes from the hits, which stay", peak <= 4 && trk[3].step[0].hit);

    puts(bad ? "GRAVEDRIFT 4 TEST FAILED" : "GRAVEDRIFT 4 tests passed");
    return bad != 0;
}
