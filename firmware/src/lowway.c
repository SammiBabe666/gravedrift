/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 3.2: the Low Way screen. The panel left alone for HOME > HAUNT's LOW WAY minutes (2; OFF: never): the moth
 * drifts in the dark over a line of the Oath of the Low Way and a Drift Glyph (tools/gen_drift_glyphs.py). The sound goes on
 * and MIDI plays; nothing is swallowed: the first press, key or turn does its job and brings the page back in the same
 * frame (unlike SCREEN OFF, which comes later and darkens this too). Never over a dialog, the count-in or UPDATE MODE:
 * they count as input (ui.c scr_frame) */
#define LW_SAY_MS 14000u
#define LW_FADE_MS 1500u
static const char *const LW_SAY[][2] = {              /* her words, noladrift.com/the-low-way */
    {"I WALK THE LOW WAY", ""},
    {"NOT BENEATH OTHERS,", "BUT BENEATH THE SURFACE"},
    {"NOT TOWARD PERFECTION,", "BUT TOWARD BECOMING"},
    {"NOT AWAY FROM THE DARKNESS,", "BUT THROUGH IT"},
    {"GRIEF TAUGHT ME GRACE", ""},
    {"DARKNESS TAUGHT ME BEAUTY", ""},
    {"SURVIVAL TAUGHT ME", "HOW TO BECOME"},
    {"GRACE OVER CRUELTY", ""},
    {"BECOMING OVER PERFECTION", ""},
    {"BEAUTY WITHIN DARKNESS", ""},
    {"I WILL NOT APOLOGIZE", "FOR BECOMING"},
    {"I GIVE MYSELF", "PERMISSION TO REST"},
};
static struct {
    uint8_t on, lvl, say;                    /* shown; the words' brightness drawn (0..15) and which */
    uint8_t mx, my;                          /* the moth's corner */
    uint32_t t0, tm;                         /* fm1_ms it began, .. the moth last moved */
} lw;
static uint8_t lw_first;                     /* the line the next one begins with */

static void lowway_moth(uint32_t t)
{
    int32_t x = 84 + ((sine_i(t * 137000u) * 74) >> 15), y = 44 + ((sine_i(t * 311000u + 0x30000000u) * 28) >> 15);
    uint32_t a = 11u + (uint32_t)((sine_i(t * 900000u) + 32768) >> 14);            /* (it breathes) */
    x = lw.tm ? clamp(x, lw.mx - 2, lw.mx + 2) : x;    /* (at most the canvas' margin: it wipes its own trail) */
    y = lw.tm ? clamp(y, lw.my - 2, lw.my + 2) : y;
    lw.mx = (uint8_t)x;
    lw.my = (uint8_t)y;
    lw.tm = fm1_ms | 1u;
    cv_begin(GB_MOTH_W + 4u, GB_MOTH_H + 4u, T_BG);
    cv_oy = 0;
    cv_alpha_hc(2, 2, GB_MOTH_W, GB_MOTH_H, GB_MOTH, GB_HC, ramp(swap16(ramp(T_ACCENT, T_BG)[a > 15u ? 15u : a]), T_BG));
    cv_blit((uint32_t)x, (uint32_t)y);
}
static void lowway_words(uint32_t say, uint32_t lvl)
{
    const char *const *s = LW_SAY[say % NELEM(LW_SAY)];
    uint32_t g = say % (NELEM(GLYPH_ART));
    cv_begin(240, 100, T_BG);
    cv_oy = 0;
    if (lvl) {
        uint16_t ink = swap16(ramp(T_TEXT, T_BG)[lvl]);
        cv_text_in(0, s[1][0] ? 6 : 16, 240, &AF_M, s[0], ink, T_BG);
        if (s[1][0])
            cv_text_in(0, 26, 240, &AF_M, s[1], ink, T_BG);
        cv_alpha_hc((240 - (int32_t)GLYPH_W) / 2, 56, GLYPH_W, GLYPH_H, GB_ART + GLYPH_ART[g], GB_HC,
                    ramp(swap16(ramp(T_THEME, T_BG)[lvl]), T_BG));
    }
    cv_blit(0, 132);
}
/* scr_frame, every frame: idle = ms since the last input. 1 = this screen is shown (the page is not drawn) */
static int lowway_frame(uint32_t idle)
{
    uint32_t t, p, lvl, say;
    if (!lowway_min() || (int32_t)(idle - lowway_min() * 60000u) < 0) {
        lowway_end();
        return 0;
    }
    if (!lw.on) {
        memset(&lw, 0, sizeof lw);
        lw.on = 1;
        lw.t0 = fm1_ms;
        lcd_fill(0, 0, 240, 240, T_BG);
        ui.msg_t = 0;                                  /* (as SCREEN OFF: a clean page back) */
        ui.msg2[0] = 0;
        ui.hot_t = ui.bpm_t = 0;
    }
    t = fm1_ms - lw.t0;
    p = t % LW_SAY_MS;
    say = (lw_first + t / LW_SAY_MS) % NELEM(LW_SAY);
    p = p < LW_SAY_MS - p ? p : LW_SAY_MS - p;         /* (ms from its nearer end) */
    lvl = p >= LW_FADE_MS ? 15u : p * 15u / LW_FADE_MS;
    if (lvl != lw.lvl || (lvl && say != lw.say)) {
        lw.lvl = (uint8_t)lvl;
        lw.say = (uint8_t)say;
        lowway_words(say, lvl);
    } else if (fm1_ms - lw.tm >= 50u) {                /* (one of them a frame) */
        lowway_moth(t);
    }
    return 1;
}
static void lowway_end(void)
{
    if (!lw.on)
        return;
    lw.on = 0;
    lw_first = (uint8_t)((lw.say + 1u) % NELEM(LW_SAY));
    ui.force = 1;
}
static void haunt_knob(uint32_t slot, int32_t steps)   /* (haunt_ui.c) */
{
    uint32_t i;
    if (slot == 0u) {
        hn.amt = (uint8_t)clamp(hn.amt + steps * 5, 0, 100);
    } else if (slot == 1u) {
        hs.rest++;
        if (hs.rest < 3u || !haunt_count())
            return;
        hs.rest = 0;
        memset(gh, 0, sizeof gh);
        ui_message("LAID TO REST");
    } else if (slot == 2u) {
        for (i = 0; i < NELEM(LW_ORD) - 1u && LW_ORD[i] != ui_lowway; i++)
            ;
        ui_lowway = LW_ORD[clamp((int32_t)i + (steps > 0 ? 1 : -1), 0, (int32_t)NELEM(LW_ORD) - 1)];
        hs.save = 1;
    }
}
