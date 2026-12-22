# BLOODCLOT

A dub box for the M-VAVE SMK-37 Pro, on SPIDER's base (branch `bloodclot`, package `bloodclot-smk37.fwsc`). Its home screen is
a mixing desk with eight channels: build a riddim as on SPIDER, then dub it live, dropping channels out and throwing them
into the echo. Everything not named here works as on SPIDER ([SMK37.md](SMK37.md)).

Beta: it has run in the simulator and the browser emulator, not yet on a keyboard. Back up first (SPIDER's backup page). It
shares the keyboard's two project slots with SPIDER and leaves SPIDER's projects alone (it has eight channels where SPIDER
has six tracks): the starter riddim takes a free slot, and with both taken the screen says NO FREE SLOT and BT asks before it
replaces one. SPIDER leaves BLOODCLOT's alone the same way. Copy the ones you want to keep to the projects page's library
first.

**On one sheet:** [the cheat sheet](docs/SMK37-QRG.pdf) (A4 landscape: page 1 is BLOODCLOT, pages 2 and 3 SPIDER's for everything
else), also the emulator's **Cheat sheet** button.

## The desk (GLOBE's first page, and what it starts on)

| Control | What it does |
|---|---|
| Pads 1–8 (top row) | drop a channel: tap, it stays out; hold, it is out while held |
| Pads 9–16 (bottom row) | throw a channel into the echo while held; with PATCH held, into the spring |
| CHORD | the siren, while held (on the other pages CHORD opens the envelope, as on SPIDER) |
| FX, held | the echo feeds on itself (RUNAWAY) until let go; tapped, FX opens the effects' pages |
| PATCH + FX | kicks the spring tank (CRASH) |
| Pitch wheel | bends the echo's tape; while the siren sounds, the siren's pitch |
| Mod wheel | while the siren sounds, its speed; otherwise as Setup's MOD WHEEL says |
| Faders | DRUM BASS SKNK ORGN; FADER BANK: HORN VOX SIRN HAND (lit); again: the echo's time and repeats, the echo's and the spring's level (blinking) |
| KNOB BANK | the pads: the desk, or drums (1–8 DRUM's, 9–16 HAND's) |

## The channels

| | Channel | Starts with |
|---|---|---|
| 1 | DRUM | the acoustic kit, a one drop |
| 2 | BASS | "dub bass" (mono), two bars in A minor |
| 3 | SKNK | "skank" (poly), the offbeats |
| 4 | ORGN | "bubble" (poly), the sixteenths between |
| 5 | HORN | "horn stab": trumpet, tenor sax and trombones, a minor chord on the key; K4: horns maj, horn line (holds), horn fall |
| 6 | VOX | "aah min": three voices, a minor chord on the key; K4: aah maj, hey, prekeh. Nothing written for it: play it |
| 7 | SIRN | "siren" (two tones); K4: siren wail, siren whoop, siren laser. CHORD, or its keys |
| 8 | HAND | the "nyabinghi" kit: thunder, thunder damped, funde, funde damped, repeater (two tones), its slap, shaker, vibraslap, hands, a low drum |

Two rhythms more on a kit's Steps list (RHYTHM): **heartbeat** and **nyabinghi**, for that kit. One kit more: **dub fx**, a
box of one-shots (the shout, the voices, the horns, a vibraslap, a crash, a blip) for a kit channel.

## The two effects

**ECHO** (FX I): a tape echo on LOOM-8's delay. Its time glides as a tape speeding up or slowing down does (never past an
octave either way), wavers a little, and each repeat loses some low end as well as some high. Up to 0.65 s: a dotted eighth
at 75 BPM.

**SPRING** (FX II; "spring" in its list of effects): a two-spring tank after Parker and Välimäki's model. SIZE the springs'
length, DECAY, TONE (dark, bright), DAMP.

## Its samples

Horns, voices and hand drums made by `tools/prep_bloodclot.py` from openly licensed recordings; every source file is named in
[app/samples/bloodclot/ATTRIBUTION.txt](app/samples/bloodclot/ATTRIBUTION.txt). They are stand-ins for the real thing: the
hand drums are bobobo drums from Ghana and an orchestral bass drum, the horns single notes put together into a section, the
voices one singer three times. Your own go in from the samples page, up to 180 KB beside these: they come after the built-in
ones on the sampler's SAMPLE knob.

## Not there yet

HAND's LOOP / SLICES switch, pages of their own for the echo, the spring and the siren, the boot animation, A/B versions, more
starter riddims, and a check of the processor's load on the keyboard itself (the Status page, GLOBE's last, shows it).
