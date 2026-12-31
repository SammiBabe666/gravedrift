/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* GRAVEDRIFT 4.5.1, built as the firmware is (no GB_TEST_SCENES, the banks on): no ready-made pattern, PHRASES only with a
 * user sound that holds one; VOICE 2 has SPREAD, and VOICE 3 is gone */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static int cycle(uint32_t b, char *s)                  /* the pages a button goes round, as "USER PROJECT .." */
{
    uint32_t i, first;
    s[0] = 0;
    press(b); frames(320);
    for (first = ui.page, i = 0; i < 12u; i++) {
        str_cpy(s + str_len(s), cur_page()->title, 100);
        str_cpy(s + str_len(s), " ", 2);
        press(b); frames(320);
        if (ui.page == first) return 1;
    }
    return 0;
}
int main(void)
{
    int bad = 0, ok; char s[400]; uint32_t i, e, k; track_t *t;
    step_t before[NSTEP]; uint32_t knob_n;
    ui_power_on(); go_home(); frame();
    bad += check("no ready-made pattern in the firmware", NPATTERNS == 0u && pat_count() == 0u);
    ok = cycle(B_SAVE, s); bad += check("SAVE: USER PROJECT TOOLS PRESETS, no PHRASES", ok && str_eq(s, "USER PROJECT TOOLS PRESETS "));
    for (ok = 1, e = 0; e < NENGINES; e++) if (eng_ok(e)) for (k = 0; k < ENGINES[e]->npresets; k++) if (!preset_hidden(ENGINES[e], k)) {
        select_engine(e); apply_preset(k); preset_hinted(); ok &= preset_pat_hint() == -1; }
    bad += check("no sound suggests one", ok);
    t = TSEL;
    for (i = 0; i < 6u; i++) { step_clear(&t->step[i]); t->step[i].n = 1; t->step[i].time = ST_NOTE; t->step[i].vel = 100; t->step[i].note[0] = (uint8_t)(50 + i); }
    t->p[P_SLEN] = 16; up_store(5, "MINE");
    go_home(); frame(); ok = cycle(B_SAVE, s); bad += check("a user sound that holds a pattern: PHRASES is there", ok && pat_count() == 1u && str_eq(s, "USER PHRASES PROJECT TOOLS PRESETS "));
    go_page(GR_PATS); frame(); turn(EN_K1, 5); turn(EN_K1, -9); memcpy(before, t->step, sizeof before);
    for (i = 0; i < NSTEP; i++) step_clear(&t->step[i]);
    press(B_OCTUP); frame(); if (ui.confirm) { press(B_OCTUP); frame(); }
    for (ok = 1, i = 0; i < 6u; i++) ok &= t->step[i].n == 1u && t->step[i].note[0] == 50u + i;
    bad += check("  and it loads", ok && msg_is("LOADED U06 MINE"));
    up_put(5, 0); act_do(); knob_n = pat_pick(); frame();
    bad += check("erased while its page shows: nothing breaks, nothing loads", pat_count() == 0u && !knob_n && !ui.confirm && t->step[2].note[0] == 52u);
    ok = str_eq(cur_page()->title, "USER"); press(B_SAVE); frames(320); ok &= str_eq(cur_page()->title, "PROJECT"); go_home(); frame(); ok &= cycle(B_SAVE, s) && str_eq(s, "USER PROJECT TOOLS PRESETS ");
    bad += check("  and the page is gone", ok);
    select_engine(0); apply_preset(4); go_home(); frame(); ok = cycle(B_EDIT, s); printf("ui: %s\n", s);
    bad += check("EDIT: VOICE 2 is the last page", ok && str_eq(s, "EDIT 1 EDIT 2 VOICE VOICE 2 "));
    for (i = 0; i < NPAGES && !str_eq(PAGES[i].title, "VOICE 2"); i++) ;
    ui.home = 0; ui.page = (uint8_t)i; page_entered(); frame(); t->p[P_SPRD] = 0; t->p[P_MUTE] = 0; turn(EN_K4, 3);
    bad += check("  KNOB 4 there is SPREAD, MUTE stays off", t->p[P_SPRD] > 0 && !t->p[P_MUTE]);
    k = (uint32_t)t->p[P_PAN]; turn(EN_K3, 2); bad += check("  KNOB 3 is PAN as before", t->p[P_PAN] != (int)k && motion_param(P_PAN) && lock_page_ok(ui.page));
    go_page(GR_TRK); turn(EN_K4, 1); bad += check("the MIXER's KNOB 4 still mutes", trk[0].p[P_MUTE] || trk[1].p[P_MUTE] || trk[2].p[P_MUTE] || trk[3].p[P_MUTE]);
    printf(bad ? "TIDY TEST FAILED\n" : "tidy: all ok\n");
    return bad != 0;
}
