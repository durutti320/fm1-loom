# SPROUT: Sound Garden on the M-VAVE FM-1

SPROUT is this branch's FM-1 firmware: a first instrument for a young child, built on LOOM-8's engine. It has three
worlds: PIPTONE, a little home keyboard; the garden; and SMALL AXE, a dub desk. A grown-ups' menu goes between them. The
code is `app/sprout.c` and `app/piptone.c`; LOOM-8's own pages run only in SMALL AXE's workshop. The SMK-37 build of
this branch is still plain LOOM-8.

## PIPTONE

The FM-1 as a home keyboard of the early eighties: a button a sound, a beat box with its own bass and chords, and a bank
of tunes that any key plays. On this branch the FM-1 opens in it. The name, the look, the sounds, the beats and the bass
lines are its own, not a copy of any one keyboard's.

| Control | Does |
| --- | --- |
| FX, SEL, ENV, LFO, EDIT, GLO | the sounds: piano, organ, flute, strings, guitar, robot. Pressed again: music box, accordion, clarinet, trumpet, bells, frog |
| PRESETS | through all twelve sounds |
| KNOBS 1–4 | the sound's number, a digit each, 0 to 9: bright, long, wobble, echo. Each sound keeps its own |
| PLAY | the beat on and off |
| ALGORITHM | which beat: rock, disco, waltz, swing, samba, bossa, march, train, lullaby, hip hop, reggae, digital |
| SELECT | the tempo |
| SEQ | a drum fill while held, a cymbal on the next bar line. From a stop, it starts the beat |
| ARP | one-finger chords on F3 to E4 |
| HOME | the tunes: any key plays the next note, and the key it lives on glows |
| SAVE | the tune plays by itself, with the band, and ends |
| REC | records a tune of the child's own, up to 64 notes: REC again ends it |
| OCT-, OCT+ | the keys an octave down or up; with the tunes on, the tune before or after |

- **Chords.** A white key alone plays the chord that white keys build on it (C, Dm, Em, F, G, Am, Bdim), a black key a
  major chord. A second key turns it from major to minor or back, a third makes it a seventh. With the beat on, the bass
  and the chords follow from the next step. With it off, the chord sounds while its key is held.
- **Tunes.** Twinkle Twinkle, Happy Birthday, Frère Jacques, Little Lamb, Row Your Boat, London Bridge, Old MacDonald,
  Au Clair de la Lune, Ode to Joy, Jingle Bells, Waltzing Matilda, and the child's own. All of them are on white keys, and
  each was in print before 1929. Each brings its own beat and its chords, which follow the player's pace.
- **A tune of the child's own** is timed to the nearest sixteenth of the beat. Recorded with the chords on, it keeps
  them. Recorded with them off, the band picks a chord a bar that fits the notes.
- **a few buttons** (the grown-ups' menu) leaves the sounds, their number, the beat and the octaves, and turns the rest off.
- The sounds are LOOM-8's knit, jacquard, bellows and rayon engines kept plain: one wave, one envelope, a filter that
  stays put, a little grain. The drums are its x models, short.

## The garden (level 1)

- The screen is a keyboard laid out like the FM-1's 27 keys (F3 to G5). The key being played lights, its name
  shows big above it, and *low*, *middle* or *high* sits under the name.
- The keys play real notes (a gentle marimba).
- **KNOB 1** turns between **free** (the keys alone) and **garden**: an endless bed to play over, never quite the
  same twice. A low drone on C and G, a bell wandering over the C major pentatonic (questions, then answers that come
  home to C) and a quiet shaker pulse, at 84 BPM. It never changes chord, so every white key fits. While it plays,
  the white keys glow, and the key the bell is on glows brighter (on the screen too: a gold dot), so the child can
  watch it and copy it.
- Nothing else on the panel does anything at level 1. The volume knob always works.

## The grown-ups' menu

Hold **GLO** and **HOME** together for a second and a half. **SELECT** moves, **KNOB 1** changes, **SEL** opens,
**HOME** goes back.

- **piptone**, **garden**, **small axe**: the three worlds. **workshop**: LOOM-8's own pages on the desk's riddim.
- **opens in**: PIPTONE or the garden, when the FM-1 is switched on.
- **note names**: letters (C, C#), do re mi (fixed do: do, di, re ...), or hidden.
- **piptone's buttons**: all, or a few.
- **garden's level**: the level the child is on, its idea, and the signs that say they are ready for the next. This build
  has level 1; levels 2–8 (beat, echo, loop, loud & soft, drums, voices, bass & space) come in later builds.

Every world's project carries the settings, and the one saved last has them when the FM-1 is switched on.

## SMALL AXE

A synth-only version of BLOODCLOT's idea. Eight channels play a one-drop riddim in A minor at 75 BPM: DRUM (Velvet's
kit with Linen's rim), BASS, SKNK, ORGN (the bubble), HORN, VOX (dropped at the start), SIRN, HAND.

| Control | Does |
| --- | --- |
| black keys 1–8 | drop a channel: a tap takes it out or brings it back, a hold takes it out while held |
| white keys 1–8 | throw a channel into the echo while held |
| white keys 9–16 | throw a channel into the spring while held |
| black keys 9–11 | the siren, three pitches |
| KNOB 1–4 | the echo's time, repeats and tone; the spring's size |
| SELECT | the tempo |
| PLAY | play / stop |
| HOME | the workshop (LOOM-8's pages); the grown-ups' menu comes back |

## The slots

Three worlds, three slots. The garden keeps its project in the last slot, or the last free one; PIPTONE and SMALL AXE
each open the slot that holds theirs, else start in the first free one. A slot that holds anything else (a LOOM-8
project, say) is never written, and a world without a slot plays unsaved. In the workshop, SAVE TO and LOAD refuse the
garden's slot and PIPTONE's.

## Building and testing

As LOOM-8 (`BUILDING.md`): `./build.sh` makes `app/build/sprout.fwsc`, `./build.sh --host` the simulator
`app/build/host/sprout_host`. SPROUT's scenarios are `tests/scenarios_sprout/*.xy`; LOOM-8's own run on the same build
with `SPROUT_SHOP=1` (the workshop open from the start). On GitHub, `.github/workflows/sprout.yml` builds each of the
branches `sprout` and `piptone` with the community's shared builder: the firmware onto the branch `BRANCH-firmware`, the
browser emulator onto `BRANCH-emu`, the logs onto `BRANCH-ci-log`.

The simulator logs every note it sends as MIDI (`midi_out.txt` beside the screenshots): PIPTONE's drums on channel 1, its
bass on 2, its chords on 3, the keys on 4, a tune playing itself on 5, the tinkling line on 6.
