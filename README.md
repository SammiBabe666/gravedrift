# GRAVEDRIFT

**A haunted dungeon synth for the M-VAVE FM-1, by [Nola Drift](https://noladrift.com/).** Free custom firmware: it turns the FM-1
into four tracks of ghost choirs, old horns, accordion, bone flute, wine glasses, organs and hurdy-gurdy, in a cathedral that
blooms.

![GRAVEDRIFT on the FM-1: the start screen, the rose window on Home, a song, and the Low Way screen](docs/screens.png)

**[Play it in your browser](https://sammibabe666.github.io/gravedrift/webapp/emu/)** ·
**[Install it](https://sammibabe666.github.io/gravedrift/webapp/installer/)** ·
[Hear Nola Drift](https://noladrift.bandcamp.com/) · [Report a problem](https://github.com/SammiBabe666/gravedrift/issues)

It is made from **[GHOULBOX](https://github.com/jasonpersinger/ghoulbox-fm1-dungeon-synth) by Jason Persinger**, which is built on
**[Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita**. Most of its sounds and engines are their work. GRAVEDRIFT is
unofficial: not affiliated with or endorsed by them, Roland or M-VAVE.

## What it does

- **92 sounds, 15 engines.** [The whole list](#the-sounds)
- **Nola Drift's own voice**, as an instrument you can play.
- **[Bloom](#bloom):** one knob turns the reverb into a huge room that rises behind every note.
- **[Answer](#answer):** play a short phrase, and it answers you with variations. Keep the one you love.
- **[Mutate](#mutate):** new versions of the rhythm you wrote. The original is always there to go back to.
- **[Seance](#seance):** it remembers what you play when you are not recording. Hear it again, and keep it as a pattern.
- **[Haunt](#haunt):** notes you delete come back now and then, as ghosts.
- **[Song](#song):** put your patterns in order, and it plays them as one piece.
- **[64 patterns](#patterns)** in 4 banks, switched while the music plays, from the keys or over MIDI. Inspired by the Roland P-6.
- **In-scale keys.** Pick a scale, and the white keys never play a wrong note.
- **[It remembers](#it-remembers).** Switch it off, switch it on, and you are where you were.
- **[The Low Way screen](#the-low-way-screen):** left alone, it goes dark, with a moth and a line to keep you company.
- **A rose window** on the screen: its 16 panes are your 16 steps, and the one that plays lights up.
- **[Eight colours](#colours)**, from Nola Drift's own world.

## Your first five minutes

1. Switch on. There are no notes yet, just four instruments waiting, one on each track: porcelain, a dark choir, an accordion and
   a bone flute.
2. Play the keys. Turn **ALGORITHM** to move between the four tracks.
3. Turn **PRESETS** for another sound. For Nola Drift's voice, hold **EDIT** and press the fifth white key from the left, let go,
   and turn PRESETS until you see NOLA AHH.
4. Tap **FX** until REVERB shows, and turn **KNOB 4** up slowly. That is Bloom.
5. Press **REC**, then **PLAY**, and play something short. It loops, and you can add more each time round. Press REC again when
   you are done, and PLAY to stop.
6. Tap **HOME** until ANSWER shows, and press the first white key. It answers you.

## Install

You need an FM-1, a USB cable that carries data, and Chrome or Edge on a computer.

1. **Save a backup first**, with the editor of the firmware you have now.
2. Open [the installer](https://sammibabe666.github.io/gravedrift/webapp/installer/) and plug the FM-1 straight into the computer.
3. Press Install, and leave the cable in until the bar reaches 100% and the FM-1 has started again.

**This is unofficial custom firmware. Install it at your own risk.** It works on Nola Drift's own FM-1; yours may differ. If an
install fails and the FM-1 no longer starts, recovering it needs a
[Transporter](https://github.com/kurogedelic/FM-1-transporter).

**Older and newer FM-1s.** Many FM-1s sold since autumn 2026 have a different memory chip, and firmware that only knows the older one cannot save on them.
GRAVEDRIFT knows both, but Nola Drift's own FM-1, the one it is tested on, has the older one. The M-VAVE logo under the screen does not tell you which
you have: hers has the logo too. HOME (held) › SYSTEM › INFO does, from 4.5.2: **856014** is the older chip, **B36014** the newer one. If yours is a newer one,
[tell her how it runs](https://github.com/SammiBabe666/gravedrift/issues/new/choose).

**What it takes away.** The three user sample slots (USR1 to USR3): the patterns live in their space. Samples uploaded there are lost once you
save patterns.

**Coming from another firmware?** Saving patterns writes to the FM-1's memory from 0xA0000 to 0xDBFFF: samples or other work kept
there are overwritten, and what another firmware saved may not load here.

**Coming from GRAVEDRIFT 2.0?** Your patterns, projects and sounds stay. Drum tracks go silent and keep their steps.

**Going back.** Use [GHOULBOX's own installer](https://ghoulbox.messy.quest/webapp/installer/). Your projects and sounds stay; the 64
patterns do not work there.

## The sounds

| Engine | What it is | Sounds |
|---|---|---|
| **SAMPLE** | Nola Drift's voice | NOLA AHH, NOLA OHH, NOLA MMM, NOLA BREATH, GHOST AHH, GHOST OHH, GHOST MMM |
| | horns, from real players | OLD HORN, HUNTING HORN, BATTLE HORN |
| | her piano and music box | SCALE PIANO, MUSIC BOX, COLD PARLOR |
| | old instruments | BOWED PSALT, REN ORGAN, FOLK HARP |
| **LUNG** | an old accordion that gets tired | PARLOR, CARNIVAL |
| **BONE** | a bone flute that cracks | LONELY BONE, BONE BREATH, CRACKED BONE |
| **GLASS** | a wet finger on wine glasses | CLEAR GLASS, SHIVER GLASS, BLACK GLASS |
| **GURDY** | a hurdy-gurdy | HURDY GURDY, DRONE WHEEL, DANCE GURDY, TROMPETTE, VIELLE, BAGPIPE, DARK GURDY |
| **VOICE** | choirs | CHOIR AAH, BLACK VESPER, MONKS, CRYPT CHOIR, WRAITH, LOW DRONE, HAUNTED OHHH |
| **WHEEL** | organs | FULL ORGAN, SOFT FLUTE, CRYPT ORGAN, CATHEDRAL, HARMONIUM, TOWER FLUTE, TAPE ORGAN |
| **PHYS** | struck and plucked things | BONE CHIME, PORCELAIN, LUTE, HARPSICHORD, DUNGEON HARP, GURDY DRONE, BELL TOWER |
| **ANALOG** | warm, slow synths | VELVET GRAVE, PWM STR, SLOW POISON, SUB BASS, WIND, STRINGS, CRYPT PAD, FROST STR, WAR HORN, DIRGE BASS, STATIC VEIL |
| **TRIO** | three oscillators | BLK MASCARA, CHIP CHOIR, FANTASY PAD, MOURN HORN, STRING MACH, SHAWM, THE LOW WAY |
| **FM6** | glass, bells, brass | BELL, PAD, FRENCH HORN, VIRGINAL, GLASS CHOIR, DARK STRINGS, LOFI FLUTE, PIPE ORGAN, TUBA |
| **GRAIN** | clouds of tiny pieces | FOG VEIL, FROZEN, MOTHLIGHT, DROWNED KEYS |
| **LOFI** | old game machines | TOWER LEAD, CASIO CHOIR, RECORDER, GHOST RADIO |
| **PHASE** | bent waves | STRING, SICK LULLABY, GRIM BRASS |
| **NOISE** | places | CAVE WIND, TORCH |

There are no drums. Pair it with a drum machine, or let it breathe.

**How loud it all is (4.4.2):** every sound is evened out, so changing sounds doesn't make you jump, and four voices together stay clean
up to about the middle of MASTER; above it they are held back so they don't distort. In the MIXER, **0 dB** is the normal level: leave every voice there, and set how loud it all is with MASTER.
The mixer is for your own balance, above or below 0. To see it, tap HOME until MIXER shows; **KNOB 1** is LEVEL.

**GLASS, knob by knob:** RUB is how fast the finger goes round, WET the squeak, RIM the edge of the tone, SHIV the shiver, and CHIP
a chipped glass.

## Bloom

FX, then tap FX until REVERB shows. **KNOB 4** is BLOOM.

- All the way down: your own reverb, exactly as before.
- Turn it up and the room grows very large and is squeezed hard, so its tail comes up as loud as the note. When a new note
  starts, the room leans back; then it rises behind it. A long held note does not keep it down.
- It ages the whole mix a little too, like TAPE at 35, unless your own TAPE is higher.
- It uses the HALL. If your REVERB TYPE is ROOM or SPRING, turning BLOOM up from zero switches to HALL, and all the way down
  switches back.
- Your own SIZE, DAMP, TYPE and TAPE are never changed. BLOOM is saved with the project.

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
- **KNOB 3** sends it to an empty pattern instead (keep turning to pick which): your four tracks, with the answer in your phrase's place.
  While playing, it is held and [saved after you press STOP](#kept-while-playing).
- Notes stay in the track's scale (SCL page). With no scale set, they use the notes your phrase uses.
- Not in SONG mode, and not while recording.

## Mutate

*Preserve the groove. Disturb the pattern. Let it evolve.*

ANSWER changes the melody. MUTATE changes the rhythm: some notes move, go, come back twice, get longer, shorter, louder or softer.

1. Pick a track with notes on it. Tap HOME until MUTATE shows (after ANSWER), and press PLAY.
2. Press the first white key, **NEW**. You hear a variation at once. Press it again for another.
3. The second white key, **BACK**, is the one before. The third, **MINE**, is your own, to compare. Press either again to return.
4. To keep the one you hear, press **OCT+**. To undo that, hold **SAVE**.

- **Your steps never change** until you keep one, and every variation is made from your own steps, not from the last variation.
- **AMOUNT (KNOB 1):** low is a small change, and leaves the first step and your ACC notes alone. High can change anything.
- **TRACK (KNOB 2):** this track, or ALL four together. A drum track is left as it is.
- **TO (KNOB 3):** HERE puts it in place of your steps. keep turning right for the next empty patterns, A01 to D16. It puts
  it in the one you pick and leaves this one alone. It never writes over a pattern, and says so when all 64 are full.
- **OCT-** goes back to your original, however many you have kept. It is forgotten when you change pattern, load a project or
  switch off.
- No new pitches: an added note repeats one near it.
- Notes move by whole steps. For looser timing use [HAND](#hand-and-soft-notes).
- Not in SONG mode, and not while recording.

### Kept while playing

The FM-1 cannot save while it plays. So with TO on a pattern, in ANSWER and in MUTATE, the idea is held and saved after you press STOP.
It says where it is going.

- Give it a few seconds after STOP. It tells you when it is saved. If you switch off before that, it is lost.
- It holds one at a time, and asks before it replaces it: **OCT+** yes, **OCT-** no.
- Hold **SAVE** on either page to let it go.

## Seance

*Speak, and it remembers. Every note you play leaves a ghost.*

Everything you play is remembered, whether you were recording or not. When something good happens, go to SEANCE and keep it.
There is nothing to switch on.

1. Play. On any page, with the sequencer stopped or running, on the keys or over MIDI.
2. Tap HOME until SEANCE shows (after MUTATE). What you just played is there, as steps, and your first note is step 1.
3. Press the first white key, **HEAR**. It goes round until you press it again, or OCT-.
4. **OCT+** keeps it, in the pattern **TO** shows. If that pattern has notes in it, it asks first.

- **It guesses your speed** from the notes. If it feels wrong, turn **SPEED (KNOB 3)**: it starts again from what you played, so nothing
  is lost. After you keep it, it asks if the FM-1 should take that speed too.
- **START (KNOB 1)** and **LENGTH (KNOB 2)** pick the part you want, up to 64 steps.
- **TO (KNOB 4)** is any of the 64 patterns. It starts on an empty one.
- **LOOSE or TIGHT**, the fourth white key: as early and late as you played it, or right on the steps.
- **OLDER and NEWER**, the second and third white keys: a pause of about 4 seconds begins a new take, and the last ones are kept too.
  It holds the last 512 notes, twice what a full pattern can.
- **Played while the sequencer runs**, the notes land on the steps you played them on, and the other tracks are kept with them. The FM-1 cannot save
  while it plays, so it is [saved after you press STOP](#kept-while-playing).
- With the arpeggiator on, it remembers the notes the arpeggiator played.
- A held note ends when the next one starts on the same track, as it does when you record.
- Looking and listening never change what it remembers. Switching off does: it starts empty.
- To undo a keep, hold **SAVE** on the page. What was in the pattern comes back.

## Haunt

1. Tap HOME until HAUNT shows (the last one, after SEANCE).
2. Turn **KNOB 1** up while a sequence plays. 0 is OFF, 100 brings a ghost back every time round.

- A ghost is a note you deleted. It sounds where it was, a little late, short and much quieter than a note.
- The page shows the four tracks: small marks are your notes, tall ones the ghosts.
- **A delete is still a delete.** The step stays empty. Ghosts are never saved in a pattern, a project or a backup, and never
  go out over MIDI.
- **REST (KNOB 2)** shows how many there are. Turn it a few clicks and they are gone for good.
- They make way: a ghost never cuts off or replaces a note that is playing.
- Switching to another pattern, project or card clears them. So does switching off, which also turns HAUNT to OFF.
- They do not play in SONG mode.

## Hand, and soft notes

The FM-1's keys do not feel how hard you press. These two bring that back to a sequence.

- **HAND:** tap HOME until CLOCK shows, and turn **KNOB 4**. Each note then plays a little softer or harder, and a little late,
  differently every time round. Low is barely there, 100 is loose and tired. OFF is exactly as written.
- The beat never moves, chords stay together, and your steps are not changed. It is saved with the project.
- **SOFT:** tap SEQ until STEP shows, pick a step with KNOB 1, and turn **KNOB 4** (FLAG) one click left. SOFT plays that note
  quietly. ACC, to the right, plays it loud, and HAND leaves an ACC note at full strength. S+S is soft and sliding.

## Your tempo in a recorder (Reel, or a computer)

1. Hold HOME for the menu, turn ALGORITHM to the MIDI tab, turn PRESETS to **CLOCK OUT**, and turn KNOB 1 right for ON.
2. In the other app, turn on MIDI and let it receive the clock (in Reel: In/Out, MIDI, *Receive clock*).

- The FM-1 sends its tempo over USB all the time, and Start and Stop when you press PLAY.
- With CLK on TRS it passes on the tempo of the machine it follows. With CLK on USB it sends nothing back.

## Patterns

- **SEQ › BANKS.** Tap SEQ until BANKS shows. The first 4 black keys pick bank A to D, the 16 white keys load a pattern.
  While playing, the new pattern comes in when the loop ends; press the key again to bring it in at the next step.
- **A new pattern.** Press an empty pattern's key: it opens blank. Write in it, press STOP, go back to BANKS and press OCT+ to save it.
- **It asks first.** Stopped, with changes that are not saved, a key asks: SAVE A02 FIRST? OCT+ saves, then loads the other one. OCT- loads it
  without saving. While playing it never asks, because nothing can be saved then.
- **A copy.** Stop, turn KNOB 2 to another pattern (the red line moves, nothing loads), press OCT+. It asks before it writes over one.
- **Erasing one.** Press STOP, and press the pattern's white key. Turn **KNOB 3** right, until the bottom of the screen says OCT+ ERASE. Press **OCT+**,
  and OCT+ again for yes. If it is the pattern you are on, its notes go too, and the pattern is empty. Changed your mind? Hold **SAVE** on this page before you
  switch off, and the notes are back; press OCT+ to save them again.
- **A safety net.** Hold SAVE on BANKS to bring back steps you switched away from without saving.
- **Over MIDI.** Program changes 0 to 63 are A01 to D16, the same range the Roland P-6 uses for its 64 patterns. The
  channel is MENU › MIDI › PATTERN CH: 9 to begin with, 1 to 16, or OFF.

A pattern holds all four tracks' steps, lengths, timing and automation. It does not hold the sounds: save a project for those.

## Song

A song plays your saved patterns one after another. It has 32 places, and each holds a pattern and how many times it plays.

1. Save your patterns first, on SEQ › BANKS.
2. Tap **GLO** for the SONG page.
3. **KNOB 1** picks a place. The 16 white keys do too, and the first two black keys pick places 1 to 16 or 17 to 32.
4. **KNOB 2** picks the pattern, from the ones you have saved. All the way left empties the place.
5. **KNOB 3** is how many times it plays, 1 to 16. **KNOB 4** is the end: STOP, or LOOP to go round again.
6. Press **PLAY** on that page. It plays from the top. The place that plays lights up, and HOME shows its pattern at the top right.

- **It is off everywhere else.** PLAY on any other page plays the pattern you are on. Start and program changes from another machine
  never start a song, so a sequencer can still tell the FM-1 what to play and when.
- Once it plays you can go to other pages. Press PLAY anywhere to stop it. Program changes are ignored until then.
- Edit it while stopped. Empty places are skipped, and so is a pattern you have erased since.
- The steps you were working on are not touched. They are back when the song stops.
- It uses the sounds and tempo you have loaded, and is saved with the project. Change a pattern and it changes everywhere in the song.
- SAVE › TOOLS › PLACE deletes the place you are on and moves the rest up. SONG clears it all.
- A song made before 4.4, from saved projects, still plays. KNOB 2 clears it, and asks first.

## Long notes

On SEQ › STEP, turn **KNOB 1** to your note, then turn **PRESETS**: right for longer, left for shorter, a step per click. It
stops at the next note and never writes over one. In step recording it works on the note you just entered.
While stopped, the bottom of the screen says so when you are on a note (4.4.1).

## A count-in before you record

Four clicks (or eight) before recording starts, so you can get your hands ready. It is off until you turn it on:

1. Hold **HOME** for the menu, turn ALGORITHM to the **AUDIO** tab, and turn PRESETS to **COUNT-IN**.
2. Turn **KNOB 1** right, for 1 BAR or 2 BARS. Tap HOME to leave.
3. Stopped, tap **REC**. The screen counts 4 3 2 1, and recording starts after the 1. PLAY stops it.

It only counts when the track is set to record: PLAY alone starts at once. On SEQ › STEP, REC lets you write steps, so press PLAY after it for the count.

## Chords on a step

On SEQ › STEP, stopped, with REC on, hold up to 4 keys together: they all go on that step. Let go, and it moves to the next.

Some sounds play one note at a time, like HURDY GURDY, BAGPIPE, the flutes and the basses. A step keeps only the last key, and the screen
says ONE NOTE ONLY and shows you the way to change it. To give that track chords:

1. Tap **HOME** first. (On STEP, EDIT clears the step.)
2. Tap **EDIT** until VOICE shows.
3. Turn **KNOB 1** left, to **POLY**.
4. Go back to SEQ › STEP and hold your keys again.

The sound no longer slides from note to note. Turn KNOB 1 back to **LEG** if you miss it.

## In-scale keys

On the SCL page set QNT to INKEY and pick a scale: the white keys climb the scale from the far-left one, the black keys play its
chords. It works with any sound, and in step entry too.

## It remembers

Switch the FM-1 off and on, and the sounds, knobs, steps and tempo are as you left them.

- Before you switch off: press stop, and give it half a minute. It saves about three seconds after your last change, at most
  every 30 seconds, and never while the sequencer plays.
- MENU > SYSTEM > RESTORE LAST turns it off.

## The Low Way screen

Left alone for two minutes, the FM-1 goes dark: Nola Drift's moth, one of 111 lines from her
[Low Way](https://noladrift.com/the-low-way/), and one of her Drift Glyphs. It comes while music plays, too. Touch anything and the page is back, and that key, button
or knob does its normal job. To set the time, hold HOME for the menu, turn ALGORITHM to the SYSTEM tab, turn PRESETS to **LOW WAY**, and turn KNOB 1: OFF, 1, 2, 5, 10 or 20 minutes. SCREEN OFF in the menu
still works, and turns the screen off completely.

## Colours

![The eight colours: DRIFT, MIDNIGHT, VELVET, CRIMSON, CANDLE, GLYPH, PARCHMENT, VOID](docs/colours.png)

Hold HOME for the menu. **COLOR**, the first row, has DRIFT, MIDNIGHT, VELVET, CRIMSON, CANDLE, GLYPH, PARCHMENT and VOID.

## Backup

Open the web editor, connect, and on the Settings tab press *Save backup*. It says how many patterns are in the file.
*Restore backup* replaces what is on the FM-1 with what is in the file. Older backups still work, and leave your
patterns alone.

## What changed

**New in 4.5.4: DARK GURDY.** A new hurdy-gurdy sound, darker and bigger: the melody sings with itself an octave lower, over a deep hum that slowly swells.

- It has no rattle, and it starts on POLY, so you can hold a note and play over it, up to four at once.
- On **EDIT**, turn **LOW** for more or less of the low melody string, **OCT** for the upper part of the hum, **WHL** for darker or brighter, and **WOBL** for how
  fast it swells.
- The other hurdy-gurdy sounds are as they were. A pattern with DARK GURDY does not sound right on 4.5.3 or older.

**New in 4.5.3: hold a note on the hurdy-gurdy, and play over it.** Set VOICE to POLY on HURDY GURDY, DRONE WHEEL, DANCE GURDY, TROMPETTE, VIELLE or
BAGPIPE, and a key you hold sounds on while you press and let go of others, up to four notes with one set of drones. Before, the next key took the note away
and it never came back.

- To turn it on: **HOME**, then **EDIT** until the screen says VOICE, then **KNOB 1** left to POLY.
- They start with one note at a time, as they did, and sound the same that way. A hurdy-gurdy you had already set to POLY now plays all its notes.

**New in 4.5.2: the page follows the music.** Play a pattern longer than 16 steps, and SEQ › STEP turns to the 16 steps you are hearing. Drums too.

- **Change a step while it plays,** and the page goes to that step and stays. About 4 seconds after your last touch it follows the music again.
- **STOP** takes you back to the step you were on.
- A pattern of 16 steps or fewer looks as it did. Your saved patterns and your sound are not changed.
- **If it ever crashes or freezes, it remembers why** until you switch it off: hold **HOME**, then SYSTEM › INFO. That page shows your version and memory
  chip too. [Send me a photo of it](https://github.com/SammiBabe666/gravedrift/issues/new/choose).

**New in 4.5.1: only what belongs here.**

- **The ready-made patterns are gone.** What GRAVEDRIFT plays is what you wrote. SAVE has a PHRASES page only if you saved a sound of your own with a
  pattern in it.
- **Erasing a pattern erases it.** Its notes used to play on. [How to](#patterns), and how to undo it.
- **SPREAD is on EDIT › VOICE 2**, beside PAN, and VOICE 3 is gone. MUTE is in the MIXER.
- **The Low Way screen's time is in the menu:** MENU › SYSTEM › LOW WAY. It was on HAUNT. Your setting stays.
- **The count-in works whatever CLK says.** It was skipped when CLK followed another machine. [How to](#a-count-in-before-you-record).
- **A one-note sound says so.** Hold several keys on a step, and the screen tells you how to set the track to POLY. [How to](#chords-on-a-step).
- **Fixed:** changing ANIM in the menu also changed what HOME shows.
- **The arpeggiator plays when you switch it on.** Tap ARP and turn KNOB 1. It used to play one note and wait if CLK (HOME › CLOCK) followed another machine that
  was stopped, and it ignored keys you were already holding.

**New in 4.5: speak, and it remembers.** **[SEANCE](#seance)** remembers what you play when you are not recording, and turns it into a pattern if you want it.
To make room, TENOR RECORD is gone; a song that used it plays BOWED PSALT. FOG VEIL is now made of BOWED PSALT too.

**New in 4.4.2: leveled for jamming, mix to perfection.** The sounds used to be as much as 29 dB apart, and two loud ones together could distort. Now all 92 are about
as loud as each other, and 0 dB in the mixer is the normal level for every voice. The first time it starts, the mixer goes to 0 by
itself, once. MASTER works as it did. Some sounds are louder than they were, and some quieter.
Your saved projects are not changed: a voice you had turned down in one stays down, and the mixer shows it 4 dB higher (what said -16
says -12). Turn it to 0 if you had it down only for the loudness, and save.

**New in 4.4.1:** it is easier to find your way around, with pattern switching inspired by the Roland P-6, on a synth. On [BANKS](#patterns) every white key loads its pattern. An empty one opens blank, ready to write in, and if you have changes that
are not saved it asks first. BANKS now says which keys do what, and STEP says that PRESETS sets the note's length.

**New in 4.4:** **[SONG](#song)** plays your patterns in the order you choose, up to 32 places. It replaces the old SONG page, which could only
use the steps of the four saved projects.

**New in 4.3.1:**

- **The cathedral.** A rose window behind Home and the pages with a curve: its 16 panes are the 16 steps of the track you are on.
  A step with a note is coloured, and the one that plays lights up. Banks is a wall of windows, lit where something is saved.
  The mixer's windows fill with light as a track sounds. Questions are a doorway, and the window lights up at power-on.
- **[MUTATE](#mutate)**, a page on HOME that makes new versions of your rhythm.
- **ANSWER can keep an idea while you play:** it goes to an empty pattern you pick, after you press STOP.

**New in 4.2:**

- **HAND**, a knob that makes a sequence sound played by a person, and **SOFT** steps.
- **CLOCK OUT:** a recorder or computer can follow the FM-1's tempo over USB.
- **SCENES is gone**, the page and the menu's SCENE. Every sound it used is still there. A fresh install starts as before.

**New in 4.1.2:** over USB the FM-1 is called **GRAVEDRIFT (Felucca)**, for its sound and its MIDI. It was "Felucca". An app that
remembers the old name may ask you to pick it once more.

**Fixes in 4.1.1:**

- **The sequencer stopped after its first step** when CLK (HOME > CLOCK) was on USB or TRS and nothing was sending a clock.
  Now it plays at its own BPM, and follows the other machine as soon as that one starts.
- **PATTERN CH and SLEEP in the menu looked stuck:** the value changed, but the screen did not show it until you left the row.
- **The BPM number flickered** while following another machine's clock. It holds still now. The timing was right all along.

**New in 4.1:** Nola Drift's voice, the three horns, GLASS and the eight colours. FLUTE is gone (it was hidden): an old project that
used it plays TENOR RECORD, and FOG VEIL is made from that recorder now.

**New since 2.0:** LUNG and BONE, Bloom, Answer, Haunt, the Low Way screen, It remembers, long notes in one turn, all 64 patterns in
the backup, and many new sounds. In between, versions 3.0 to 4.0 were not public.

**Gone since 2.0:** the drums, the starter sequence, DREAM, SAX (it plays TENOR RECORD), and SOFT PAD and CLOUD PAD (VELVET GRAVE
and FOG VEIL took their places; a project saved with either sounds as you saved it).

**One way only:** a project saved with a sound that is new in 4.1 does not open, or does not sound right, in an older version.

## For the curious

An FM-1 running edition 4 answers as **FM-1_66614404** (the last two digits are the edition; 2.0 is FM-1_66614402). It was called
"GHOULBOX: Nola Drift edition" until 27 December 2026.

As GHOULBOX: see [BUILDING.md](BUILDING.md). GitHub builds the firmware on every push
([build.yml](.github/workflows/build.yml)); only `main` becomes the site. A tag `v4.5.4` makes the release
([release.yml](.github/workflows/release.yml)); the version is in `firmware/src/core.h`.

| What | Code | Test |
|---|---|---|
| Pattern banks | `banks.c`, `bank_store.c`, `bank_ui.c` | `banks_test.c` |
| LUNG, BONE, GLASS, BLOOM | `eng_lung.c`, `eng_bone.c`, `eng_glass.c`, `bloom.c` | `four_test.c` |
| Answer | `answer.c`, `answer_ui.c` | `answer_test.c` |
| Song | `song_ui.c`, `song_chain.c` | `song_test.c`, `ui_test.c` |
| Mutate, kept while playing | `mutate.c`, `mutate_ui.c`, `hold.c` | `mutate_test.c` |
| Seance | `seance.c`, `seance_ui.c` | `seance_test.c` |
| Haunt | `haunt.c`, `haunt_ui.c` | `haunt_test.c` |
| The Low Way screen | `lowway.c`, `tools/gen_drift_glyphs.py` | `haunt_test.c`, `ui_render.c` |
| Backup | `editor_backup.c`, `web/fm1backup.js` | `banks_test.c`, `web/test_backup.mjs` |
| Long notes | `ui_input.c` (`note_len_turn`) | `ui_test.c` |
| In-scale keys | `seq.c` (`kb_map`), `chord.c` (`key_chrd`) | `scale_test.c` |

The recordings are in `assets/nola-drift/samples/`.

## Credits and licence

GRAVEDRIFT is by **Nola Drift**. GHOULBOX is by **Jason Persinger**, built on **Felucca** by **Leo Kuroshita / Hügelton Instruments**. Please support
the originals: [GHOULBOX on Ko-fi](https://ko-fi.com/ghoulbox), [Felucca](https://github.com/hugelton/Felucca). Based on
GHOULBOX 2.4.1 (commit 3b61f24); changed by Nola Drift, December 2026. Report problems with this edition here, not to
them. The original readme is in [docs/GHOULBOX-README.md](docs/GHOULBOX-README.md).

GPL-3.0-only, see [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md). Scale Piano, Music Box
and the Nola voices are recorded by Nola Drift, GPL-3.0-only with the rest; her song *A Mirror Without a Face* itself is not part of this project or its
licence. Neither is the Nola Drift logo: please don't use it for your own version. M-VAVE and FM-1 are trademarks of their
owners; this project is not affiliated with or endorsed by them.

The horns, recorder, psaltery, organ and harp are made from recordings by Versilian Studios (VSCO-2 Community Edition and VCSL), CC0.
