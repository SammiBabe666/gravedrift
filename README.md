# GRAVEDRIFT

Nola Drift's dungeon synth for the M-VAVE FM-1: haunted pads, ghost choirs, organs, a hurdy-gurdy engine, a cathedral hall
reverb, tape and crush. A tarot deck that writes music. And Roland P-6 inspired sequencing: 64 patterns in 4 banks of 16,
switched while the music plays, from the keys or over MIDI.

**It is made from [GHOULBOX](https://github.com/jasonpersinger/ghoulbox-fm1-dungeon-synth) by Jason Persinger.** Most of
its sounds and engines are his work. GRAVEDRIFT is unofficial: not affiliated with or endorsed by him, Roland or M-VAVE.
It was called "GHOULBOX: Nola Drift edition" until 27 December 2026.

<!-- STATUS: replace this note when v3.3.1 is released -->
> **This page describes version 3.3.1, which is not released yet.** It is a test version. The released version is **2.0**:
> [its page](https://github.com/SammiBabe666/gravedrift/tree/main), [its installer](https://sammibabe666.github.io/gravedrift/webapp/installer/).
>
> **3.3.1 has only been tested on a computer so far.** It is 3.3 with seven new sounds, and 3.3 works on Nola Drift's own
> FM-1 (one unit, 28 December 2026). Yours may differ. It is custom firmware: save a backup first, and install it at your own risk.

## New in 3.3.1

Everything since 2.0. (3.0 to 3.3 were not public.)

- **Answer.** Give it a short phrase of your own and it answers with variations: higher, lower, backwards, sparser, busier, or
  the same rhythm with new notes. Nothing is written until you keep one. [How](#answer)
- **Haunt.** Notes you delete leave ghosts. Turn HAUNT up and they come back now and then, faint and a little late. It is
  off until you turn it up, and a delete is still a delete. [How](#haunt)
- **The Low Way screen.** Left alone for two minutes, the FM-1 goes dark: Nola Drift's moth, flapping about, one of 111 lines
  from her [Low Way](https://noladrift.com/the-low-way/), and one of her Drift Glyphs. [How](#the-low-way-screen)
- **The Oracle.** A key draws one of the 22 major tarot cards, and the card becomes a piece of music. [How](#the-oracle)
- **Long notes in one turn.** On SEQ › STEP, the PRESETS knob makes a note longer or shorter. [How](#long-notes)
- **All 64 patterns in the backup.** The web editor's *Save backup* and *Restore backup* include them. [How](#backup)
- **Its own start-up sequence**, made from Nola Drift's *A Mirror Without a Face*. It is pattern A01 too, until you save
  something of yours there. GHOULBOX's DUNGEON is still on HOME › SCENES.
- **Fifteen new sounds.** New in 3.3.1: VELVET GRAVE and SLOW POISON (ANALOG), SICK LULLABY (PHASE), COLD PARLOR (SAMPLE,
  made from Nola Drift's own piano), BLK MASCARA (TRIO), FOG VEIL (GRAIN), BONE CHIME (PHYS). Since 3.0: STATIC VEIL (ANALOG), GHOST RADIO (LOFI), HAUNTED OHHH (VOICE), THE LOW WAY (TRIO), TAPE ORGAN
  (WHEEL), BELL TOWER (PHYS), and two made from Nola Drift's own recordings, MOTHLIGHT and DROWNED KEYS (GRAIN).
- **A new look:** Nola Drift's colours (DRIFT, the default), her moth and her Drift Glyphs. GHOULBOX's look is still in the
  menu as CRYPT.
- **Gone: SOFT PAD and CLOUD PAD.** VELVET GRAVE and FOG VEIL are in their places. A project saved with either still sounds
  as you saved it, under the new name.
- **Gone: DREAM's page**, which wrote a whole piece at a key. ANSWER is there now. The Oracle still writes pieces, with the
  same composer. A project saved with DREAM's EVOL on loads with it off: its notes stay as you saved them.
- **Gone: SAX.** It made the room for the Oracle and the backup. It was already hidden; an old project that used it plays FLUTE.

## The Oracle

1. Tap HOME until ORACLE shows (after ANSWER).
2. Press any key. The music fades, a card turns over, and its piece plays.
3. Press another key for another card.

- The card picks the mood, the tempo and four sounds. The key you press sets how high it is pitched. The notes are new every time.
- About one card in four lands **reversed**: slower, sparser and darker.
- **KNOB 1** goes back over your last eight cards, note for note, until you switch off.
- It asks before it replaces steps of your own.
- **To keep a card**, save it as a PROJECT: that holds the sounds and the notes. A pattern holds only the notes.

All 22 cards and their sounds: [docs/ORACLE.md](docs/ORACLE.md).

## Answer

1. Pick a track and put a short phrase on it, by recording or on SEQ › STEP.
2. Tap HOME until ANSWER shows (after KEYS).
3. Press one of the first six white keys, from the left: **1** higher, **2** lower, **3** backwards, **4** sparser, **5** busier,
   **6** same rhythm, new notes. Press it again for another. Any other key surprises you.
4. To keep one, press **OCT+**. To undo that, hold **SAVE**.

- Stopped, you hear the answer alone. While playing, you hear your phrase and then the answer.
- **Your phrase never changes**, and nothing is written until you keep an answer. Leave the page and it is gone.
- It goes right after your phrase, as ordinary steps. The track's length grows if it has to. It asks before it replaces
  anything there.
- **KNOB 1** sets how many steps your phrase has, if it guessed wrong (4 to 32).
- **KNOB 3** sends it to the next empty pattern instead: your four tracks, with the answer in your phrase's place. Stop first.
- Notes stay in the track's scale (SCL page). With no scale set, they use the notes your phrase uses.
- On drums, higher and lower do nothing; the other four work.
- It works on the Oracle's pieces too. Not in SONG mode, and not while recording.

## Haunt

1. Tap HOME until HAUNT shows (the last one, after SCENES).
2. Turn **KNOB 1** up while a sequence plays. 0 is OFF, 100 brings a ghost back every time round.

- A ghost is a note or drum hit you deleted. It sounds where it was, a little late, short and much quieter than a note.
- The page shows the four tracks: small marks are your notes, tall ones the ghosts.
- **A delete is still a delete.** The step stays empty. Ghosts are never saved in a pattern, a project or a backup, and never
  go out over MIDI.
- **REST (KNOB 2)** shows how many there are. Turn it a few clicks and they are gone for good.
- They make way: a ghost never cuts off or replaces a note that is playing.
- Switching to another pattern, project, scene or card clears them. So does switching off, which also turns HAUNT to OFF.
- They do not play in SONG mode.

## The Low Way screen

It comes after two minutes without a touch, also while music plays. Touch anything and the page is back, and that key, button
or knob does its normal job. On HOME › HAUNT, **KNOB 3** sets the time: OFF, 1, 2, 5, 10 or 20 minutes. SCREEN OFF in the menu
still works, and turns the screen off completely.

## Patterns

- **SEQ › BANKS.** Tap SEQ until BANKS shows. The first 4 black keys pick bank A to D, the 16 white keys pick a pattern.
  While playing, the new pattern comes in when the loop ends; press the key again to bring it in at the next step.
- **Saving.** Stop, press an empty pattern's key, press OCT+. It asks before it writes over another pattern.
- **A safety net.** Hold SAVE on BANKS to bring back steps you switched away from without saving.
- **Over MIDI.** Program changes 0 to 63 are A01 to D16, the same range the Roland P-6 uses for its 64 patterns. The
  channel is MENU › MIDI › PATTERN CH: 9 to begin with, 1 to 16, or OFF.

A pattern holds all four tracks' steps, lengths, timing and automation. It does not hold the sounds: save a project for those.

## Long notes

On SEQ › STEP, turn **KNOB 1** to your note, then turn **PRESETS**: right for longer, left for shorter, a step per click. It
stops at the next note and never writes over one. In step recording it works on the note you just entered. PRESETS used to
do the same as KNOB 1 on this page; on every other page, and on the drum grid, it is as before.

## Backup

Open the web editor, connect, and on the Settings tab press *Save backup*. It says how many patterns are in the file.
*Restore backup* replaces what is on the FM-1 with what is in the file. Older backups still work, and leave your
patterns alone.

## Also in it, since 2.0

- **SCALE PIANO** and **MUSIC BOX**, under SAMPLE, recorded by Nola Drift.
- **In-scale keys.** On the SCL page set QNT to INKEY and pick a scale: the white keys climb the scale from the far-left
  one, the black keys play its chords. Any sound, and in step entry too.
- **Sounds carry on.** A long note in a playing sequence keeps sounding when you change the track's sound.

## What it takes away

The three user sample slots (USR1 to USR3): the patterns live in their space. Samples uploaded there are lost once you
save patterns.

**Coming from another firmware?** Save a backup with that firmware's own editor first. Saving patterns writes to the
FM-1's memory from 0xA0000 to 0xDBFFF: samples or other work kept there are overwritten, and what another firmware
saved may not load here.

**Coming from GRAVEDRIFT 2.0?** Installing does not touch your patterns, projects or sounds.

## Its ID

An FM-1 running edition 3 answers as **FM-1_66614403** (the last two digits are the edition; 2.0 is FM-1_66614402).

## Going back

Use [GHOULBOX's own installer](https://ghoulbox.messy.quest/webapp/installer/). Your projects and sounds stay; the 64
patterns do not work there.

## Building

As GHOULBOX: see [BUILDING.md](BUILDING.md). GitHub builds the firmware on every push
([build.yml](.github/workflows/build.yml)); only `main` becomes the site. A tag `v3.3.1` makes the release
([release.yml](.github/workflows/release.yml)); the version is in `firmware/src/core.h`.

| What | Code | Test |
|---|---|---|
| Pattern banks, start-up sequence | `banks.c`, `bank_store.c`, `bank_ui.c`, `nola_seq.c` | `banks_test.c` |
| The Oracle | `oracle.c` (its composer: `dream.c`), `tools/gen_oracle_art.py` | `oracle_test.c` |
| Answer | `answer.c`, `answer_ui.c` | `answer_test.c` |
| Haunt | `haunt.c`, `haunt_ui.c` | `haunt_test.c` |
| The Low Way screen | `lowway.c`, `tools/gen_drift_glyphs.py` | `haunt_test.c`, `ui_render.c` |
| Backup | `editor_backup.c`, `web/fm1backup.js` | `banks_test.c`, `web/test_backup.mjs` |
| Long notes | `ui_input.c` (`note_len_turn`) | `ui_test.c` |
| In-scale keys | `seq.c` (`kb_map`), `chord.c` (`key_chrd`) | `scale_test.c` |

The recordings are in `assets/nola-drift/samples/`.

## Credits and licence

GHOULBOX is by **Jason Persinger**, built on **Felucca** by **Leo Kuroshita / Hügelton Instruments**. Please support
the originals: [GHOULBOX on Ko-fi](https://ko-fi.com/ghoulbox), [Felucca](https://github.com/hugelton/Felucca). Based on
GHOULBOX 2.4.1 (commit 3b61f24); changed by Nola Drift, December 2026. Report problems with this edition here, not to
them. The original readme is in [docs/GHOULBOX-README.md](docs/GHOULBOX-README.md).

GPL-3.0-only, see [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md). The two recordings and the start-up sequence are by
Nola Drift, GPL-3.0-only with the rest; her song *A Mirror Without a Face* itself is not part of this project or its
licence. Neither is the Nola Drift logo: please don't use it for your own version. M-VAVE and FM-1 are trademarks of their
owners; this project is not affiliated with or endorsed by them.
