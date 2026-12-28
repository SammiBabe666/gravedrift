/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift (on GHOULBOX by Jason Persinger, on Felucca by Leo Kuroshita, Hügelton Instruments) */
/* GRAVEDRIFT 3.2: the Low Way screen. The panel left alone for HOME > HAUNT's LOW WAY minutes (2; OFF: never): the moth
 * flies in the dark over a line of The Low Way and a Drift Glyph (tools/gen_drift_glyphs.py). The sound goes on
 * and MIDI plays; nothing is swallowed: the first press, key or turn does its job and brings the page back in the same
 * frame (unlike SCREEN OFF, which comes later and darkens this too). Never over a dialog, the count-in or UPDATE MODE:
 * they count as input (ui.c scr_frame) */
#define LW_SAY_MS 14000u
#define LW_FADE_MS 1500u
/* her words, all of them from The Low Way and its Oath (noladrift.com/the-low-way) */
static const char *const LW_SAY[][2] = {
    {"I WALK THE LOW WAY", ""},
    {"NOT BENEATH OTHERS,", "BUT BENEATH THE SURFACE"},
    {"NOT TOWARD PERFECTION,", "BUT TOWARD BECOMING"},
    {"NOT AWAY FROM THE DARKNESS,", "BUT THROUGH IT"},
    {"GRIEF TAUGHT ME GRACE", ""},
    {"DARKNESS TAUGHT ME BEAUTY", ""},
    {"SURVIVAL TAUGHT ME", "HOW TO BECOME"},
    {"GRACE OVER CRUELTY", ""},
    {"BECOMING OVER PERFECTION", ""},
    {"BOUNDARIES", "OVER OBLIGATION"},
    {"BEAUTY WITHIN DARKNESS", ""},
    {"JOY AS DEFIANCE", ""},
    {"I WILL WALK WITH GRACE", ""},
    {"I WILL MAKE BEAUTY", "FROM DARKNESS"},
    {"I WILL NEVER APOLOGIZE", "FOR BECOMING"},
    {"I WILL SEEK JOY,", "EVEN HERE"},
    {"I WILL NOT ABANDON MYSELF", ""},
    {"AND I WILL KEEP BECOMING", ""},
    {"WE WILL SHARE WHAT WE KNOW", ""},
    {"I WILL NOT BE ASHAMED", "OF THE PERSON WHO SURVIVED"},
    {"I GIVE MYSELF", "PERMISSION TO REST"},
    {"DARKNESS DOES NOT HAVE", "TO MAKE YOU CRUEL"},
    {"SURVIVAL CAN BECOME", "SOMETHING BEAUTIFUL"},
    {"GRIEF CAN TEACH GRACE", ""},
    {"REST IS NOT FAILURE", ""},
    {"JOY CAN BE AN ACT", "OF RESISTANCE"},
    {"BECOMING YOURSELF", "IS AN ONGOING PROCESS"},
    {"A LITTLE DARKNESS. A LITTLE", "BEAUTY. A LITTLE GRACE"},
    {"I LIKE KEEPING", "A RECORD OF BECOMING"},
    {"ROOTS DO NOT NEED", "AN AUDIENCE"},
    {"DARKNESS CAN BE WITNESSED", "WITHOUT BEING WORSHIPPED"},
    {"WE DO NOT HAVE TO", "CONQUER EVERY SHADOW"},
    {"WE CARRY THINGS", "DIFFERENTLY"},
    {"IT CAN BECOME MUSIC", ""},
    {"WE ARE ALLOWED", "TO REMEMBER"},
    {"WE ARE ALLOWED TO MOURN", ""},
    {"YOU CAN BE LOVING", "AND STILL LEAVE"},
    {"PROTECT WHAT IS BECOMING", ""},
    {"RETURN TO THE WORK", ""},
    {"RETURN TO THE RITUAL", ""},
    {"RETURN TO YOURSELF", ""},
    {"A SMALL VICTORY", "IS STILL A VICTORY"},
    {"A QUIET DAY", "CAN STILL BE MEANINGFUL"},
    {"YOU DO NOT NEED TO", "TRANSFORM OVERNIGHT"},
    {"YOU ARE ALLOWED", "TO CHANGE YOUR MIND"},
    {"YOU ARE ALLOWED", "TO REINVENT YOURSELF"},
    {"A SOUND CAN", "PRESERVE A FEELING"},
    {"SOMETIMES REMEMBERING", "IS AN ACT OF LOVE"},
    {"SOMETIMES MAKING SOMETHING", "IS AN ACT OF SURVIVAL"},
    {"SOME THINGS", "DESERVE PATIENCE"},
    {"SOME THINGS", "DESERVE PRIVACY"},
    {"REST IS NOT", "A BETRAYAL OF PROGRESS"},
    {"JOY IS NOT", "A DENIAL OF GRIEF"},
    {"AND STILL, WE ARE HERE", ""},
    {"WE WILL TEND THE EMBER", "WHEN THE FIRE IS SMALL"},
    {"WE WILL REST WHEN WE MUST", ""},
    {"WE WILL REMAIN CURIOUS", ""},
    {"WE BELIEVE THAT", "REST IS SACRED"},
    {"WE BELIEVE THAT", "JOY IS RESISTANCE"},
    {"WE CARRY WHAT", "WE HAVE LIVED"},
    {"WE PROTECT WHAT", "WE ARE BECOMING"},
    {"WE CREATE WHAT", "WE CANNOT EXPLAIN"},
    {"WE FIND BEAUTY", "WHERE WE CAN"},
    {"WE REST WITHOUT SHAME", ""},
    {"WE LOVE WITHOUT", "SURRENDERING OURSELVES"},
    {"WE MAKE OUR OWN NOISE", ""},
    {"WE KEEP WALKING", ""},
    {"WE REMEMBER WITHOUT", "BECOMING TRAPPED"},
    {"A SMALL FLAME", "IS STILL A FLAME"},
    {"YOU CAN ENTER THE DARKNESS", "WITHOUT BELONGING TO IT"},
    {"HEALING DOES NOT", "REQUIRE FORGETTING"},
    {"YOUR PAST CAN SHAPE YOU", "WITHOUT OWNING YOU"},
    {"NEVER CONFUSE KINDNESS", "WITH SURRENDER"},
    {"YOU ARE ALLOWED", "TO CHANGE THE LOCKS"},
    {"REMAIN CURIOUS", ""},
    {"LET WHAT YOU CARRY BECOME", "SOMETHING YOU CREATE"},
    {"YOUR WORTH IS NOT", "MEASURED BY PRODUCTIVITY"},
    {"CARRY IT DIFFERENTLY", ""},
    {"TEND THE EMBER", ""},
    {"MAKE YOUR OWN NOISE", ""},
    {"BECOME YOURSELF", ""},
    {"KEEP WALKING", ""},
    {"PROTECTING OUR DIGNITY", "DOES NOT MAKE US CRUEL"},
    {"WE CREATE BECAUSE", "WE ARE CURIOUS"},
    {"LIFE IS SOMETHING", "WE ARE ALREADY LIVING"},
    {"JOY IS PART", "OF THE REASON WE BECOME"},
    {"CHANGING YOUR MIND", "IS NOT WEAKNESS"},
    {"THERE IS VALUE IN WONDER", ""},
    {"THERE IS VALUE", "IN UNCERTAINTY"},
    {"EVEN THE DEEPEST", "ROOTS CONTINUE TO GROW"},
    {"DARK ART CAN BE DARK", ""},
    {"BEAUTIFUL ART", "CAN BE STRANGE"},
    {"WE ARE TEMPORARY", ""},
    {"A LIFE CONTINUALLY", "PRACTICED"},
    {"GRIEF DESERVES", "ACKNOWLEDGMENT"},
    {"LONELINESS", "DESERVES COMPASSION"},
    {"THE UNFAMILIAR", "DESERVES CURIOSITY"},
    {"THERE IS BEAUTY IN", "THE UNCONVENTIONAL"},
    {"THERE IS BEAUTY IN", "THE THINGS THAT SURVIVE"},
    {"YOU DO NOT HAVE", "TO PERFORM DARKNESS"},
    {"MAKE THE MUSIC", ""},
    {"WRITE THE POEM", ""},
    {"PAINT THE STRANGE", "CREATURE"},
    {"PLANT THE UNUSUAL FLOWERS", ""},
    {"EXPERIMENT WITH SOUNDS", ""},
    {"SOMETIMES YOU", "NEED TO PLAY"},
    {"SOMETIMES YOU NEED TO", "MAKE SOMETHING TERRIBLE"},
    {"WE WILL MAKE MISTAKES", ""},
    {"WE WILL LEARN TO SEE", ""},
    {"WE WILL SEEK", "WITHOUT POSSESSING"},
    {"TO LEAVE SOMETHING", "BEAUTIFUL BEHIND"},
};
#define LW_NEXT 34u                          /* the next line is this many on: every line once, none beside its neighbours */
static struct {
    uint8_t on, lvl, say;                    /* shown; the words' brightness drawn (0..15) and which */
    uint8_t mx, my;                          /* the moth's corner */
    uint32_t t0, tm;                         /* fm1_ms it began, .. the moth last moved */
} lw;
static uint8_t lw_first;                     /* the line the next one begins with */

/* her wings, seen from above: the moth on the canvas drawn again with the wings narrower, open 256 (spread) .. 90 (raised).
 * The body and the feelers (MO_BODY px to each side) stay. The copy goes behind the canvas, in cv_px's unused end */
#define MO_BODY 5
static void moth_fold(uint32_t open)
{
    const int32_t mid = 2 + (int32_t)GB_MOTH_W / 2;
    uint32_t x, y;
    uint16_t *was = cv_px + cv_w * cv_h, bg = swap16(T_BG);
    memcpy(was, cv_px, cv_w * cv_h * 2u);
    for (y = 0; y < cv_h; y++)
        for (x = 0; x < cv_w; x++) {
            int32_t d = (int32_t)x - mid, a = d < 0 ? -d : d;
            if (a <= MO_BODY)
                continue;
            a = MO_BODY + (int32_t)((uint32_t)(a - MO_BODY) * 256u / open);
            d = mid + (d < 0 ? -a : a);
            cv_px[y * cv_w + x] = d >= 0 && d < (int32_t)cv_w ? was[y * cv_w + (uint32_t)d] : bg;
        }
}
/* six beats, then a glide with the wings spread */
static uint32_t moth_open(uint32_t t)
{
    uint32_t p = t % 5600u;
    if (p >= 6u * 560u)
        return 256;
    return 256u - (uint32_t)(((32768 - sine_i((p % 560u) * (0xFFFFFFFFu / 560u) + 0x40000000u)) * 83) >> 15);
}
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
    if (moth_open(t) < 256u)
        moth_fold(moth_open(t));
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
    say = (lw_first + t / LW_SAY_MS * LW_NEXT) % NELEM(LW_SAY);
    p = p < LW_SAY_MS - p ? p : LW_SAY_MS - p;         /* (ms from its nearer end) */
    lvl = p >= LW_FADE_MS ? 15u : p * 15u / LW_FADE_MS;
    if (lvl != lw.lvl || (lvl && say != lw.say)) {
        lw.lvl = (uint8_t)lvl;
        lw.say = (uint8_t)say;
        lowway_words(say, lvl);
    } else if (fm1_ms - lw.tm >= 40u) {                /* (one of them a frame) */
        lowway_moth(t);
    }
    return 1;
}
static void lowway_end(void)
{
    if (!lw.on)
        return;
    lw.on = 0;
    lw_first = (uint8_t)((lw.say + LW_NEXT) % NELEM(LW_SAY));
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
