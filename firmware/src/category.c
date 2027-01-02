/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Sound categories (1.2, Discussion #90): every sound in the PRESETS list belongs to one, so KNOB 4 (LIST) can show
 * only the basses, the pads, .. (ui.c list_mode). Factory presets: a static table here (a letter per preset, in the
 * engine's preset order); user presets: a byte of their record (upreset.c up_cat, set on the NAME screen when saving
 * or renaming, ui_name.c). Included by ui.c and upreset.c (the host build of the user presets needs the numbers only).
 * The numbers are stored (a user preset's record, the editor's UP_LIST / UP_GET / UP_PUT): append-only. CAT_NONE is a
 * record of before (or the editor's without one): its category follows from its engine (cat_of_engine) */
#ifndef FELUCCA_CATEGORY
#define FELUCCA_CATEGORY 1
enum { CAT_NONE, CAT_BASS, CAT_LEAD, CAT_PAD, CAT_PLUCK, CAT_KEYS, CAT_DRUM, CAT_FX, CAT_OTHER, CAT_N };
static const char *const CAT_NAME[CAT_N] = {"-", "BASS", "LEAD", "PAD", "PLUCK", "KEYS", "DRUM", "FX", "OTHER"};
/* the category a sound without one is listed under: a kit (DRUM, SLICE: engines 10, 13) DRUM, any other OTHER */
static uint32_t cat_of_engine(uint32_t e) { return e == 10u || e == 13u ? CAT_DRUM : CAT_OTHER; }

#ifndef UP_HOST
/* the factory presets' categories: per engine number (engines.c ENGINES[]), a letter per preset in its order (B BASS,
 * L LEAD, P PAD, U PLUCK, K KEYS, D DRUM, F FX, O OTHER); a preset past its string (DIGITAL's, FELUCCA_FM4 builds
 * only; SAMPLE's retired PERC, past SMP_NPRESETS): its engine's (cat_of_engine). tests/ui_test.c checks every string
 * against its engine's preset count. A preset's category is a hint for browsing: nothing else reads it */
static const char *const PRESET_CAT[NENGINES] = {   /* GHOULBOX: its sounds after Felucca's, GURDY at 14 */
    "LPBPBKBBULLP" "PPLB" "P",   /* 0 ANALOG: SAW LEAD, VELVET GRAVE, SQR BASS, PWM STR, ACID, SINE KEY, SLOW POISON, SUB BASS,
                                  * PLUCK, BRASS, WIND, STRINGS; CRYPT PAD, FROST STR, WAR HORN, DIRGE BASS; GRAVEDRIFT 3, here and
                                  * below last: STATIC VEIL */
    "",                          /* 1 DIGITAL (retired) */
    "LKPLUU" "L",                /* 2 PHASE: BRASS, ORGAN, STRING, RESO, SICK LULLABY, WIRE; GRIM BRASS */
    "LBLLL" "LPL" "L",               /* 3 LOFI: PULSE LD, WAVE BASS, ARP 8BIT, WAVE LEAD, STEP LEAD; TOWER LEAD, CASIO CHOIR,
                                  * RECORDER; GHOST RADIO */
    "KKPP" "K" "PKPU" "KUK" "PPPFLLL" "PPP",   /* 4 SAMPLE: PIANO, (PIANO: the retired TRANH's alias), (BOWED PSALT: FLUTE, SAX), (PIANO: the retired
                                  * PERC's alias); BOWED PSALT, REN ORGAN, (BOWED PSALT: TENOR RECORD), FOLK HARP;
                                  * Nola Drift edition: SCALE PIANO, MUSIC BOX, COLD PARLOR; NOLA AHH OHH MMM BREATH, OLD, HUNTING, BATTLE HORN;
                                  * GHOST AHH OHH MMM */
    "PLPF" "PPFP" "P",               /* 5 VOICE: CHOIR AAH, VOX LEAD, BLACK VESPER, WHISPER; MONKS, CRYPT CHOIR, WRAITH, LOW DRONE; HAUNTED OHHH */
    "BLLUP" "PLPL" "P",              /* 6 TRIO: FAT BASS, ARP LEAD, BLK MASCARA, RING BELL, CHIP CHOIR; FANTASY PAD, MOURN HORN,
                                  * STRING MACH, SHAWM; THE LOW WAY */
    "KKKKK" "KKKK" "K",              /* 7 WHEEL: the organs; CRYPT ORGAN, CATHEDRAL, HARMONIUM, TOWER FLUTE; TAPE ORGAN */
    "PFPP" "PP",                 /* 8 GRAIN: FOG VEIL, GLITCH, FROZEN, SHIMMER; MOTHLIGHT, DROWNED KEYS */
    "UUUPUDDPK" "UKUP" "U",          /* 9 PHYS: BELL TREE, BONE CHIME, PLUCK, BOWED METAL, KALIMBA, HAND DRUM, TOMS, DRONE
                                  * STRING, PORCELAIN; LUTE, HARPSICHORD, DUNGEON HARP, GURDY DRONE; BELL TOWER */
    "D" "DD",                    /* 10 DRUM: DRUM KIT; CRYPT KIT, TOMB DRUMS */
    "FFFF" "FF",                 /* 11 NOISE: WIND, RAIN, ARCADE, METAL; CAVE WIND, TORCH */
    "KUBLPUKU" "LKPPLKB",        /* 12 FM6: TINE EP, BELL, FM BASS, BRASS, PAD, MARIMBA, ORGAN, PLUCK; FRENCH HORN,
                                  * VIRGINAL, GLASS CHOIR, DARK STRINGS, LOFI FLUTE, PIPE ORGAN, TUBA */
    "DD",                        /* 13 SLICE: CHOP, STUTTER */
    "LPLLLL" "L",                /* 14 GURDY: HURDY GURDY, DRONE WHEEL, DANCE GURDY, TROMPETTE, VIELLE, BAGPIPE; DARK GURDY */
    "KK",                        /* 15 LUNG: PARLOR, CARNIVAL */
    "LLL",                       /* 16 BONE: LONELY BONE, BONE BREATH, CRACKED BONE */
    "PPP",                       /* 17 GLASS: CLEAR GLASS, SHIVER GLASS, BLACK GLASS */
};
static uint32_t preset_cat(uint32_t e, uint32_t k)    /* factory preset k of engine e */
{
    static const char L[] = "?BLPUKDFO";               /* (a letter's index is its CAT_*) */
    const char *s = e < NELEM(PRESET_CAT) && PRESET_CAT[e] ? PRESET_CAT[e] : "";
    uint32_t i, c;
    for (i = 0; i < k && s[i]; i++)
        ;
    for (c = 1; s[i] && L[c] && L[c] != s[i]; c++)
        ;
    return s[i] && L[c] ? c : cat_of_engine(e);
}
#endif
#endif
