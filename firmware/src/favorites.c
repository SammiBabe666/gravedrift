/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
#define FELUCCA_FAVORITES 1
/* Stable engine/preset references; fixed capacity independent of optional engines. */
typedef struct {
    uint8_t factory[16][32]; /* engine 0..15, preset 0..255 */
    uint32_t user, filter;
} favorites_t;
static favorites_t favorites;
/* GRAVEDRIFT 4: engine 16 (BONE FLUTE) keeps its stars in SLICE's row (13, never offered): there is no row 16. Row 15 is
 * LUNG's for its first 64 presets only: from byte 8 on it holds settings (ui.c ui_prefs, ..) */
static uint32_t fav_row(uint32_t e) { return e == ENGI_BONE || e == ENGI_GLASS ? ENGI_SLICE : e; }
/* GLASS (4.1) shares the row: from its byte 16 on */
static uint32_t fav_at(uint32_t e, uint32_t k) { return k / 8u + (e == ENGI_GLASS ? 16u : 0u); }
static int fav_ok(uint32_t e, uint32_t k) { return e < NENGINES && fav_row(e) < 16u && k < (fav_row(e) == 15u ? 64u : e > 15u ? 128u : 256u); }
static int favorite_has(uint32_t engine, uint32_t preset)
{
    if (engine == NENGINES)
        return preset < UP_SLOTS && ((favorites.user >> preset) & 1u);
    return fav_ok(engine, preset) &&
        ((favorites.factory[fav_row(engine)][fav_at(engine, preset)] >> (preset % 8u)) & 1u);
}
static int favorite_set(uint32_t engine, uint32_t preset, int on)
{
    if (engine > NENGINES || (engine == NENGINES ? preset >= UP_SLOTS : !fav_ok(engine, preset)))
        return 0;
    if (favorite_has(engine, preset) == !!on) return 0;
    if (engine == NENGINES) {
        if (on) favorites.user |= 1u << preset;
        else favorites.user &= ~(1u << preset);
    } else {
        uint8_t *b = &favorites.factory[fav_row(engine)][fav_at(engine, preset)];
        if (on) *b |= (uint8_t)(1u << (preset % 8u));
        else *b &= (uint8_t)~(1u << (preset % 8u));
    }
    return 1;
}
