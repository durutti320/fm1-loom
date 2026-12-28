/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Cam Durnsford (PIPTONE) */
/* PIPTONE: the FM-1 as a little home keyboard, the early-eighties kind: a button a sound, a beat box with its own bass
 * and chords, and a bank of tunes that any key plays. Included by sprout.c, between its drawing and its worlds. The name,
 * the look, the sounds, the beats and the bass lines are PIPTONE's own; the tunes are old ones (each in print before 1929).
 *
 *   FX SEL ENV LFO EDIT GLO   the sounds: a family a button, pressed again its other sound (PRESETS: all twelve)
 *   KNOBS 1-4                 the sound's number, a digit a knob: bright, long, wobble, echo (each sound keeps its own)
 *   PLAY, ALGORITHM, SELECT   the beat: on and off, which one, how fast
 *   SEQ                       a fill for as long as it is held (from a stop: it starts the beat)
 *   ARP                       one-finger chords: the lower keys (F3..E4) play the band's chord. A white key alone is the
 *                             chord that grows on it from white keys; with a second key it turns (major to minor or
 *                             back), with a third it is a seventh. The band is the beat's bass and chords
 *   HOME                      the tunes: any key plays the next note (the right one glows). OCT- and OCT+ pick the tune
 *   SAVE                      the tune plays itself, with the band
 *   REC                       keeps a tune of the child's own (the twelfth): up to 64 notes
 *   OCT- OCT+                 the keys an octave down or up (outside the tunes)
 *
 * The band: patterns two bars long on T1-T3 and T6, written once a beat; the bass and the chords are written as degrees of
 * the chord (C D E: root, third, fifth) and follow the conductor (TP_BRAIN ch. deg), so a chord change is only a chord told
 * to the conductor, heard from the next step, its voicing by itself the nearest one. A tune playing itself is written a
 * bar ahead of the playhead onto T5, its chords onto the conductor's own steps (they fire before the tracks').
 *
 * The project keeps the choices and the child's tune as steps of T8's patterns 7 and 8, which nothing plays; everything
 * else is made from the tables here each time it opens. */

enum { PT_DRUM, PT_BASS, PT_CHRD, PT_KEYS, PT_TUNE, PT_TINK, PT_SPARE, PT_MEM };   /* PIPTONE's tracks */
#define PT_NTONE 12
#define PT_NBEAT 12
#define PT_NTUNE 12                     /* the last one the child's own */
#define PT_MINE (PT_NTUNE - 1)
#define PT_SPLIT 12                     /* the chord keys: F3..E4 */
#define PT_VEL 108

/* ---- the sounds ------------------------------------------------------------------------------------------------- */

/* A sound: plain waves with one envelope, a filter that stays put, a vibrato, a little grain: an early digital
 * keyboard's means. Two a button. num: the number it starts with (bright, long, wobble, echo) */
typedef struct {
    const char *name;
    uint8_t eng, e[4], x[4];            /* the engine, its four knobs, its second page */
    uint8_t a, s;                       /* attack; sustain (0: struck or plucked, "long" is then its decay) */
    uint8_t fd, fs, fenv, res;          /* the filter's envelope (decay, sustain, reach) and resonance */
    uint8_t ct, ca, ctn;                /* the character: its type, amount, tone */
    uint8_t lt, lsp, ldst, lx, lx2;     /* the LFO "wobble" turns up: type, speed, destination, fade / parameter, shape */
    uint8_t vol, oct;                   /* its level; its octave (2: as played) */
    uint8_t num[4];
} pt_tone_t;
#define PT_VIB LT_WOBBLE, 92, 64, 36, 0                  /* 5.6 Hz, fading in over the first second */
#define PT_GRAIN CT_SAMPLER, 52, 96                      /* fewer bits, a lower rate */
static const pt_tone_t PT_TONES[PT_NTONE] = {
    {"PIANO", EG_KNIT, {104, 8, 1, 0}, {76, 22, 0, 0}, 0, 0, 74, 0, 84, 4, PT_GRAIN, PT_VIB, 105, 2, {6, 6, 0, 0}},
    {"MUSIC BOX", EG_RAYON, {40, 113, 0, 66}, {40, 8, 40, 0}, 0, 0, 64, 0, 64, 0, CT_OFF, 64, 64, PT_VIB, 97, 3, {8, 6, 0, 2}},
    {"ORGAN", EG_BELLOWS, {2, 1, 2, 5}, {0, 0, 0, 0}, 0, 124, 64, 0, 64, 0, PT_GRAIN, PT_VIB, 98, 2, {6, 1, 0, 0}},
    {"ACCORDION", EG_KNIT, {92, 34, 2, 24}, {64, 0, 0, 3}, 42, 122, 64, 0, 64, 6, PT_GRAIN, PT_VIB, 61, 2, {6, 2, 2, 0}},
    {"FLUTE", EG_JACQUARD, {0, 22, 0, 0}, {0, 0, 0, 0}, 54, 118, 64, 0, 64, 0, PT_GRAIN, PT_VIB, 106, 2, {5, 3, 3, 0}},
    {"CLARINET", EG_KNIT, {64, 0, 1, 0}, {64, 0, 0, 2}, 44, 122, 64, 0, 64, 0, PT_GRAIN, PT_VIB, 73, 2, {4, 2, 1, 0}},
    {"STRINGS", EG_KNIT, {0, 24, 3, 50}, {64, 0, 0, 0}, 70, 122, 64, 0, 64, 0, PT_GRAIN, PT_VIB, 80, 2, {5, 5, 4, 0}},
    {"TRUMPET", EG_JACQUARD, {1, 26, 0, 0}, {0, 0, 0, 0}, 38, 114, 82, 74, 88, 6, PT_GRAIN, PT_VIB, 102, 2, {4, 2, 2, 0}},
    {"GUITAR", EG_KNIT, {116, 6, 1, 0}, {64, 0, 0, 0}, 0, 0, 62, 0, 96, 10, PT_GRAIN, PT_VIB, 108, 2, {4, 6, 0, 1}},
    {"BELLS", EG_RAYON, {56, 110, 0, 34}, {92, 18, 56, 0}, 0, 0, 64, 0, 64, 0, CT_OFF, 64, 64, PT_VIB, 88, 2, {9, 8, 0, 1}},
    {"ROBOT", EG_JACQUARD, {3, 40, 0, 0}, {0, 0, 0, 0}, 20, 122, 64, 0, 64, 10, CT_RING, 46, 24, LT_WAVE, 82, LD_SYNTH, 1, 0, 106, 1,
     {7, 2, 6, 0}},
    {"FROG", EG_KNIT, {112, 0, 1, 0}, {64, 0, 0, 0}, 30, 0, 60, 0, 40, 84, PT_GRAIN, LT_WOBBLE, 120, 127, 64, 3, 104, 1, {3, 5, 3, 0}},
};
/* the band's own three: the bass, the chords, the tinkling line over them */
static const pt_tone_t PT_BAND[3] = {
    {"bass", EG_KNIT, {70, 0, 1, 0}, {64, 0, 34, 0}, 0, 84, 66, 20, 84, 4, PT_GRAIN, PT_VIB, 100, 2, {2, 1, 0, 0}},
    {"chords", EG_KNIT, {58, 16, 2, 40}, {64, 0, 0, 0}, 4, 104, 70, 40, 74, 4, PT_GRAIN, PT_VIB, 64, 2, {4, 1, 0, 0}},
    {"tinkle", EG_KNIT, {110, 0, 1, 0}, {64, 0, 0, 0}, 0, 0, 60, 0, 84, 0, PT_GRAIN, PT_VIB, 100, 2, {6, 3, 0, 1}},
};
/* the four digits, 0..9 */
static const uint8_t PT_CUT[10] = {52, 60, 68, 75, 82, 89, 96, 104, 114, 127};       /* 580 Hz .. open */
static const uint8_t PT_LONG[10] = {56, 66, 74, 81, 88, 95, 102, 108, 114, 122};     /* 60 ms .. 7 s to silence */
static const uint8_t PT_REL[10] = {28, 44, 54, 63, 71, 79, 87, 94, 101, 110};        /* 20 ms .. 3 s */
static const uint8_t PT_WOB[10] = {0, 6, 9, 13, 17, 22, 28, 36, 46, 63};             /* up to a semitone either way */
static const uint8_t PT_ECHO[10] = {0, 16, 26, 36, 46, 56, 68, 82, 98, 120};

/* the drums: short blips and puffs of noise, on LOOM-8's x models (tools/gen_kits.py's key_bytes: the model, its eight
 * knobs, volume, pan, mode, decay; then the key's own filter, its cutoff and type). The hats cut each other off */
static const uint8_t PT_KIT[DL_NSOUND][15] = {
    {11, 41, 38, 57, 46, 6, 0, 13, 0, 86, 64, 0, 127, 127, DF_OFF},             /* k kick: a sine that drops */
    {12, 56, 53, 97, 51, 94, 0, 23, 0, 86, 64, 0, 127, 127, DF_OFF},            /* s snare */
    {18, 119, 18, 23, 0, 0, 0, 0, 0, 94, 64, PM_CHOKE1, 127, 97, DF_HP},        /* h hat: a tick of noise */
    {18, 119, 46, 23, 0, 0, 0, 0, 0, 86, 64, PM_CHOKE1, 127, 97, DF_HP},        /* H open hat */
    {14, 99, 36, 23, 0, 0, 0, 0, 0, 91, 64, 0, 127, 127, DF_OFF},               /* c clap */
    {15, 46, 46, 70, 38, 0, 0, 23, 0, 84, 64, 0, 127, 127, DF_OFF},             /* l low tom */
    {15, 55, 39, 70, 38, 0, 0, 23, 0, 81, 64, 0, 127, 127, DF_OFF},             /* t high tom */
    {16, 79, 20, 114, 0, 0, 23, 0, 0, 81, 64, 0, 127, 127, DF_OFF},             /* b block */
    {18, 112, 19, 23, 0, 0, 0, 0, 0, 86, 64, 0, 127, 87, DF_HP},                /* z shaker */
    {18, 119, 76, 23, 0, 0, 0, 0, 0, 76, 64, 0, 127, 93, DF_HP},                /* y cymbal */
    {17, 84, 30, 97, 13, 0, 25, 23, 0, 68, 64, 0, 127, 127, DF_OFF},            /* p pip */
};

/* ---- the beats --------------------------------------------------------------------------------------------------- */

/* A beat: rows of steps (a sixteenth each, one or two bars), its row's letter first:
 *   the drums   k kick, s snare, h hat, H open hat, c clap, l low tom, t high tom, b block, z shaker, y cymbal, p pip:
 *               X loud, x, o soft
 *   B the bass  r root, t third, F fifth (above or below, the nearer), R the root an octave up
 *   C the chord X, x, o
 *   T the tinkling line: r t f the chord's notes, R T an octave up
 * '-' holds the note before. feel 1: swung eighths, the off-beat ones written on the last sixteenth of the beat;
 * feel 2: the off-beat sixteenths a little late. deep: the bass an octave down */
typedef struct { const char *name, *rows; uint8_t bpm, bar, feel, deep; } pt_beat_t;
static const char PT_DID[] = "kshHcltbzyp";
static const pt_beat_t PT_BEATS[PT_NBEAT] = {
    {"ROCK", "kx.......x.x.....|s....x.......x...|hx.x.x.x.x.x.x.x.|Br-r-r-r-r-r-r-r-r-r-r-r-F-F-t-t-|Cx-----x-x-------", 118, 16, 0, 0},
    {"DISCO", "kx...x...x...x...|s....x.......x...|c....x.......x...|ho...o...o...o...|H..x...x...x...x.|Br.R.r.R.r.R.r.R.|"
              "C..x-..x-..x-..x-|Tr.f.R.f.t.f.R.f.", 120, 16, 0, 0},
    {"WALTZ", "kx...........|z....x...x...|s....o...o...|Br---........F---........|C....x-..x-..", 132, 12, 0, 0},
    {"SWING", "yx...x..xx...x..x|h....x.......x...|ko...o...o...o...|Br---t---F---R---F---t---r---F---|Cx-.....x-.......", 138, 16, 1, 0},
    {"SAMBA", "kx..xx..xx..xx..x|lo...x...o...x...|zxoxoxoxoxoxoxoxo|bx.x.xx.x.x.xx.x.|Br--rF--Fr--rF--F|Cx.x..x..x.x..x..", 102, 16, 0, 0},
    {"BOSSA", "kx.....x.x.....x.|hx.x.x.x.x.x.x.x.|bx.....x.....x.......x.....x.....|Br-----F-F-----r-|"
              "Cx--...x--...x--.....x--...x--...", 126, 16, 0, 0},
    {"MARCH", "kx.......x.......|s....x..x....x.xx|Br---....F---....|C....x-......x-..", 108, 16, 0, 0},
    {"TRAIN", "kx...x...x...x...|zxoxoxoxoxoxoxoxo|s..x...x...x...xo|Br---F---r---F---|C..x-..x-..x-..x-", 126, 16, 0, 0},
    {"LULLABY", "zo...o...o...|Br-----------|Cx-----------|Tr.t.f.R.f.t.", 88, 12, 0, 0},
    {"HIP HOP", "kx..x...x..x.....|s....x.......x...|c....x.......x...|hx.x.x.x.x.x.xxx.|Br--r....R.r.F---|Cx---......x-....", 90, 16, 2, 1},
    {"REGGAE", "k........x.......|b........x.......|hx.x.x.x.x.x.x.x.|Br--.r.t.F---....r--.r.t.R.F.F---|C..x...x...x...x.", 76, 16, 0, 1},
    {"DIGITAL", "kx.....x...x.....|s....x.......x...|c....x.......x...|H..x...x...x...x.|Br..r..R...r.F.t.r..r..F...F.t.F.|"
                "C..x...x...x...x.|T................R.f.R.....R.f.t.", 92, 16, 0, 1},
};
/* the fill SEQ holds: a drum a beat, sixteenths, down the toms */
static const char PT_FILL16[] = "kx...x...x...x...|sxxxx........x.xx|t....xxxx........|l........xxxx....";
static const char PT_FILL12[] = "kx...x...x...|sxxxx........|t....xxxx....|l........xxxx";

/* ---- the tunes --------------------------------------------------------------------------------------------------- */

/* A tune: its notes as ABC writes them (C the C in the middle of the keys, c the one above, C, the one below; a number:
 * so many eighths, a slash: half of one; z a rest), its chords in quotes where they change. All on white keys. */
typedef struct { const char *name, *abc; uint8_t beat, bpm; } pt_tune_t;
enum { BT_ROCK, BT_DISCO, BT_WALTZ, BT_SWING, BT_SAMBA, BT_BOSSA, BT_MARCH, BT_TRAIN, BT_LULLABY, BT_HIPHOP, BT_REGGAE, BT_DIGITAL };
static const pt_tune_t PT_TUNES[PT_NTUNE] = {
    {"TWINKLE TWINKLE",
     "\"C\"C2C2G2G2|\"F\"A2A2\"C\"G4|\"F\"F2F2\"C\"E2E2|\"G7\"D2D2\"C\"C4|G2G2\"F\"F2F2|\"C\"E2E2\"G7\"D4|\"C\"G2G2\"F\"F2F2|"
     "\"C\"E2E2\"G7\"D4|\"C\"C2C2G2G2|\"F\"A2A2\"C\"G4|\"F\"F2F2\"C\"E2E2|\"G7\"D2D2\"C\"C4|", BT_MARCH, 104},
    {"HAPPY BIRTHDAY",
     "z4G,G,|\"C\"A,2G,2C2|\"G7\"B,4G,G,|A,2G,2D2|\"C\"C4G,G,|G2E2C2|\"F\"B,2A,2FF|\"C\"E2C2\"G7\"D2|\"C\"C6|", BT_WALTZ, 116},
    {"FRERE JACQUES",
     "\"C\"C2D2E2C2|C2D2E2C2|E2F2G4|E2F2G4|GAGFE2C2|GAGFE2C2|C2\"G7\"G,2\"C\"C4|C2\"G7\"G,2\"C\"C4|", BT_ROCK, 112},
    {"LITTLE LAMB", "\"C\"E2D2C2D2|E2E2E4|\"G7\"D2D2D4|\"C\"E2G2G4|E2D2C2D2|E2E2E2E2|\"G7\"D2D2E2D2|\"C\"C8|", BT_TRAIN, 116},
    {"ROW YOUR BOAT",
     "\"C\"C6|C6|C4D2|E6|E4D2|E4F2|G12|c2c2c2|G2G2G2|E2E2E2|C2C2C2|\"G7\"G4F2|E4D2|\"C\"C12|", BT_WALTZ, 184},
    {"LONDON BRIDGE", "\"C\"G3AG2F2|E2F2G4|\"G7\"D2E2F4|\"C\"E2F2G4|G3AG2F2|E2F2G4|\"G7\"D4G4|\"C\"E2C6|", BT_MARCH, 112},
    {"OLD MACDONALD",
     "\"G\"G2G2G2D2|\"C\"E2E2\"G\"D4|B2B2\"D7\"A2A2|\"G\"G6D2|G2G2G2D2|\"C\"E2E2\"G\"D4|B2B2\"D7\"A2A2|\"G\"G6DD|G2G2G2DD|"
     "G2G2G4|GGG2GGG2|GGGGG2G2|G2G2G2D2|\"C\"E2E2\"G\"D4|B2B2\"D7\"A2A2|\"G\"G8|", BT_TRAIN, 124},
    {"AU CLAIR DE LA LUNE",
     "\"C\"C2C2C2D2|E4\"G7\"D4|\"C\"C2E2\"G7\"D2D2|\"C\"C8|C2C2C2D2|E4\"G7\"D4|\"C\"C2E2\"G7\"D2D2|\"C\"C8|\"G\"D2D2D2D2|\"Dm\"A,4A,4|"
     "\"G\"D2C2B,2A,2|G,8|\"C\"C2C2C2D2|E4\"G7\"D4|\"C\"C2E2\"G7\"D2D2|\"C\"C8|", BT_BOSSA, 112},
    {"ODE TO JOY",
     "\"C\"E2E2F2G2|\"G\"G2F2E2D2|\"C\"C2C2D2E2|E3D\"G7\"D4|\"C\"E2E2F2G2|\"G\"G2F2E2D2|\"C\"C2C2D2E2|\"G7\"D3C\"C\"C4|\"G\"D2D2\"C\"E2C2|"
     "\"G\"D2EF\"C\"E2C2|\"G\"D2EF\"C\"E2D2|\"Am\"C2D2\"G7\"G,4|\"C\"E2E2F2G2|\"G\"G2F2E2D2|\"C\"C2C2D2E2|\"G7\"D3C\"C\"C4|", BT_DISCO, 116},
    {"JINGLE BELLS",
     "\"C\"E2E2E4|E2E2E4|E2G2C3D|E8|\"F\"F2F2F3F|\"C\"F2E2E2EE|\"D7\"E2D2D2E2|\"G7\"D4G4|\"C\"E2E2E4|E2E2E4|E2G2C3D|E8|\"F\"F2F2F3F|"
     "\"C\"F2E2E2EE|\"G7\"G2G2F2D2|\"C\"C8|", BT_SWING, 176},
    {"WALTZING MATILDA",
     "\"C\"EEEE\"G\"D2D2|\"Am\"C2EC\"F\"A,B,C2|\"C\"G,2CEG2GG|\"Am\"A2GE\"G7\"D2CD|\"C\"EE/E/EE\"G\"D2D2|\"Am\"C2E2\"F\"A,B,C2|\"C\"G,2CEG2FE|"
     "\"G7\"D2DD\"C\"C4|G2GGG2E2|\"F\"c2ccB2A2|\"C\"G2GG\"F\"A2GG|\"C\"G2FE\"G7\"D2CD|\"C\"EE/E/EE\"G\"D2D2|\"Am\"C2E2\"F\"A,B,C2|"
     "\"C\"G,2CEG2FE|\"G7\"D2DD\"C\"C4|", BT_MARCH, 108},
    {"MY TUNE", 0, BT_ROCK, 118},
};

/* ---- the state --------------------------------------------------------------------------------------------------- */

enum { CH_MAJ, CH_MIN, CH_DIM, CH_7, CH_M7 };            /* a chord: its root (0..11) + 12 x one of these */
typedef struct { const char *p; uint8_t i; } pt_cur_t;   /* a place in a tune: in its ABC, or a note of the child's */
typedef struct { uint8_t note, len, ch; } pt_ev_t;       /* a note (0: a rest), sixteenths, a chord from here (+ 1) */

static struct {
    uint8_t tone, beat, tune;           /* the sound, the beat, the tune: 0..11 */
    uint8_t num[PT_NTONE][4];           /* each sound's number */
    uint8_t chords, tunes, demo;        /* one-finger chords; any key plays the tune; the tune plays itself */
    int8_t oct;                         /* the keys' octave, -2..2 */
    uint8_t ch, ch_on;                  /* the band's chord; its keys held sound it (the beat stopped) */
    uint8_t fill, crash;                /* SEQ held; the step a cymbal waits on + 1 */
    uint8_t rec, rn, rlead;             /* recording; its notes so far; where in the bar it began */
    uint32_t rt0;                       /* the recording's start, ms */
    uint16_t rpos;                      /* the last note's place, sixteenths */
    uint8_t rch;                        /* the chord last noted */
    uint32_t keys, btn;                 /* the panel as last seen */
    uint8_t kn[NKEYS];                  /* the note each key held sounds (0 none) */
    uint8_t shown, shown_ch;            /* the note whose name shows (0: none played yet); the chord's instead */
    pt_cur_t cur;                       /* the tune's place: past nx */
    pt_ev_t nx;                         /* the note the next key plays */
    uint8_t end;                        /* the tune has just come to its end */
    /* the tune playing itself */
    pt_cur_t dcur;
    uint8_t dhalf, dend;                /* the half of the two-bar patterns playing (0xFF: not yet); all of it written */
    uint8_t dbars, out;                 /* its bars written and not yet begun; the half that is the band's ending (+ 1) */
    int16_t dat;                        /* where the next note falls in the next bar to write (past it: a note held over) */
    uint8_t was_tone, was_tunes, was_beat;   /* before GLO or HOME went down (both together: the grown-ups' menu) */
    uint16_t was_bpm;
    const char *msg, *msg2;             /* said on the screen for a moment */
    uint32_t msg_t, num_t;              /* since when; a digit last turned */
    uint32_t sig[2];                    /* the screen's halves as drawn */
    uint8_t half;                       /* the half drawn last */
} pt;

static const char *const PT_TYPE_NAME[5] = {"", "m", "dim", "7", "m7"};    /* CH_* after a root's name */

static void pt_say(const char *a, const char *b)
{
    pt.msg = a;
    pt.msg2 = b;
    pt.msg_t = plat_ms();
}
static const pt_beat_t *pt_b(void) { return &PT_BEATS[pt.beat]; }

/* ---- the sounds into the tracks ----------------------------------------------------------------------------------- */

static void pt_digit(int t, const pt_tone_t *n, int k, int d, int now)   /* digit k (0..3) of a sound's number */
{
    uint8_t *p = proj.trk[t].par;
    int a = k == 0 ? TP_CUT : k == 1 ? TP_R : k == 2 ? TP_LAMT : TP_SEND1;
    int v = k == 0 ? PT_CUT[d] : k == 1 ? PT_REL[d] : k == 2 ? 64 + PT_WOB[d] : PT_ECHO[d];
    if (k == 1 && !n->s) {               /* struck or plucked: the decay, and the key let go rings on for a part of it */
        p[TP_D] = PT_LONG[d];
        v = PT_LONG[d] - 14;
        if (now)
            engine_set(t, TP_D, p[TP_D]);
    }
    p[a] = (uint8_t)v;
    if (now)
        engine_set(t, a, v);
}
static void pt_voice(int t, const pt_tone_t *n, const uint8_t *num)   /* a sound onto track t (its mix stays) */
{
    uint8_t *p = proj.trk[t].par, def[NTP];
    sound_default(def, n->eng);
    for (int i = 0; i < NTP_SOUND; i++)
        p[i] = def[i];
    for (int i = 0; i < 4; i++) {
        p[TP_E1 + i] = n->e[i];
        p[TP_X1 + i] = n->x[i];
    }
    p[TP_O2FINE] = 64;
    p[TP_VMODE] = VM_POLY;
    p[TP_VOLUME] = n->vol;
    p[TP_OCT] = n->oct;
    p[TP_A] = n->a;
    p[TP_D] = 70;
    p[TP_S] = n->s;
    p[TP_FA] = 0;
    p[TP_FD] = n->fd;
    p[TP_FS] = n->fs;
    p[TP_FR] = 64;
    p[TP_RES] = n->res;
    p[TP_FENV] = n->fenv;
    p[TP_KTRK] = 72;
    p[TP_FTYPE] = FT_LP12;
    p[TP_CTYPE] = n->ct;
    p[TP_CAMT] = n->ca;
    p[TP_CTONE] = n->ctn;
    p[TP_CMIX] = 127;
    p[TP_LTYPE] = n->lt;
    p[TP_LSPEED] = n->lsp;
    p[TP_LDEST] = n->ldst;
    p[TP_LX] = n->lx;
    p[TP_LX2] = n->lx2;
    p[TP_SEND2] = 0;
    for (int k = 0; k < 4; k++)
        pt_digit(t, n, k, num[k], 0);
    set_name(&proj.trk[t], n->name);
}
static void pt_tone_set(int k)           /* sound k on the keys, and on the tune that plays itself */
{
    pt.tone = (uint8_t)k;
    engine_keys_off(PT_KEYS);
    for (int i = 0; i < NKEYS; i++)
        pt.kn[i] = 0;
    pt_voice(PT_KEYS, &PT_TONES[k], pt.num[k]);
    pt_voice(PT_TUNE, &PT_TONES[k], pt.num[k]);
    engine_set_all(PT_KEYS);
    engine_set_all(PT_TUNE);
    pt.msg = 0;
    mark_dirty();
}
static void pt_num_turn(int k, int d)
{
    uint8_t *n = &pt.num[pt.tone][k];
    int v = clampi((int)*n + d, 0, 9);
    pt.num_t = plat_ms() | 1u;
    pt.msg = 0;
    if (v == *n)
        return;
    *n = (uint8_t)v;
    pt_digit(PT_KEYS, &PT_TONES[pt.tone], k, v, 1);
    pt_digit(PT_TUNE, &PT_TONES[pt.tone], k, v, 1);
    mark_dirty();
}

/* ---- the band ------------------------------------------------------------------------------------------------------ */

static const char *pt_row(const char *r, char id, int *n)   /* a beat's row (its steps after the letter), 0 none */
{
    while (*r) {
        const char *e = r;
        while (*e && *e != '|')
            e++;
        if (*r == id) {
            *n = (int)(e - r) - 1;
            return r + 1;
        }
        r = *e ? e + 1 : e;
    }
    return 0;
}
static int pt_nudge(int s)               /* a step's place in the beat's feel, ticks */
{
    int f = pt_b()->feel;
    return f == 1 && s % 4 == 3 ? -8 : f == 2 && (s & 1) ? 5 : 0;
}
static int pt_loud(char c) { return c == 'X' ? 120 : c == 'x' ? 100 : c == 'o' ? 66 : 0; }
static int pt_ending(int s)              /* 1: step s is in the ending (the band's one last hit, on its first step) */
{
    return pt.out && s / pt_b()->bar == pt.out - 1;
}
/* the drums' two bars: the beat's rows, or the fill's while SEQ is held; a cymbal where a fill came to its bar line, and
 * on the ending. Each step written at once, so the sequencer never finds one half made */
static void pt_drums(void)
{
    const pt_beat_t *b = pt_b();
    const char *rows = pt.fill ? (b->bar == 12 ? PT_FILL12 : PT_FILL16) : b->rows, *row[DL_NSOUND];
    tpat_t *tp = spr_pat(PT_DRUM);
    int n[DL_NSOUND] = {0};
    for (int k = 0; k < DL_NSOUND; k++)
        row[k] = pt_row(rows, PT_DID[k], &n[k]);
    for (int s = 0; s < 2 * b->bar; s++) {
        step_t *st = &tp->st[s];
        uint32_t m = 0;
        int vel = 0;
        for (int k = 0; k < DL_NSOUND && !pt_ending(s); k++) {
            int v = row[k] ? pt_loud(row[k][s % n[k]]) : 0;
            if (v)
                m |= 1u << k;
            if (v > vel)
                vel = v;
        }
        if (pt.crash == s + 1 || (pt_ending(s) && s % b->bar == 0)) {
            m |= 1u << 9 | (pt_ending(s) ? 1u : 0u);
            vel = 112;
        }
        st->vel = (uint8_t)vel;
        st->nudge = (int8_t)pt_nudge(s);
        st->note[0] = (uint8_t)m;
        st->note[1] = (uint8_t)(m >> 8);
    }
    tp->len = (uint8_t)(2 * b->bar);
}
/* a letter of the bass's, the chords' or the tinkling line's rows as a degree (C the root, D the third, E the fifth) */
static int pt_degree(int t, char c)
{
    static const char L[] = "rtFfRT";
    static const uint8_t LOW[6] = {48, 50, 52, 52, 60, 62}, HIGH[6] = {72, 74, 76, 76, 84, 86};
    for (int i = 0; i < 6; i++)
        if (c == L[i])
            return t == PT_BASS ? LOW[i] : HIGH[i];
    return 0;
}
static void pt_part(int t, char id)      /* the bass's, the chords' or the tinkling line's two bars */
{
    tpat_t *tp = spr_pat(t);
    int n = 0, len = 2 * pt_b()->bar;
    const char *row = pt_row(pt_b()->rows, id, &n);
    for (int s = 0; s < len; s++) {
        step_t *st = &tp->st[s];
        int end = pt_ending(s), l = end ? 4 : 1, n0;
        char c = end ? (s % pt_b()->bar || t == PT_TINK ? '.' : t == PT_BASS ? 'r' : 'x') : row ? row[s % n] : '.';
        n0 = t == PT_CHRD ? (pt_loud(c) ? 62 : 0) : pt_degree(t, c);
        while (n0 && !end && s + l < len && row[(s + l) % n] == '-')
            l++;
        st->vel = (uint8_t)(t == PT_CHRD ? pt_loud(c) : t == PT_BASS ? 106 : 84);
        st->len = (uint8_t)step_len_code(l * 4 - 1);
        st->nudge = (int8_t)pt_nudge(s);
        st->note[1] = (uint8_t)(t == PT_CHRD && n0 ? 64 : 0);    /* the chord: its third, its fifth, its root or seventh */
        st->note[2] = (uint8_t)(t == PT_CHRD && n0 ? 65 : 0);
        st->note[0] = (uint8_t)n0;
    }
    tp->len = (uint8_t)len;
}
static void pt_band(void)                /* the beat chosen, onto its tracks */
{
    pt_drums();
    pt_part(PT_BASS, 'B');
    pt_part(PT_CHRD, 'C');
    pt_part(PT_TINK, 'T');
    spr_pat(PT_TUNE)->len = spr_pat(AUX_BRAIN)->len = (uint8_t)(2 * pt_b()->bar);
    proj.trk[PT_BASS].par[TP_OCT] = (uint8_t)(pt_b()->deep ? 1 : 2);
    engine_set(PT_BASS, TP_OCT, proj.trk[PT_BASS].par[TP_OCT]);
}
static void pt_mutes(void)               /* the bass and the chords play with the chords on, or under a tune */
{
    uint16_t m = (uint16_t)(pt.chords || pt.tunes || pt.demo ? 0 : 1u << PT_BASS | 1u << PT_CHRD | 1u << PT_TINK);
    seq.mute = m;
    pats.scene[cur_scene()].mute = m;
}
static void pt_beat_set(int k, int bpm)
{
    pt.beat = (uint8_t)k;
    pt.crash = 0;
    pt_band();
    set_tempo_x10(bpm * 10);
    pt.msg = 0;
}
static int pt_chord_notes(int ch, uint8_t *nt)   /* a chord's notes from its root up (the root F2..E3) */
{
    static const uint8_t IV[5][3] = {{4, 7, 0}, {3, 7, 0}, {3, 6, 0}, {4, 7, 10}, {3, 7, 10}};
    const uint8_t *v = IV[ch / 12 % 5];
    int root = 41 + (ch % 12 + 7) % 12, n = 0;
    nt[n++] = (uint8_t)root;
    for (int i = 0; i < 3; i++)
        if (v[i])
            nt[n++] = (uint8_t)(root + v[i]);
    return n;
}
static void pt_chord(int ch)             /* the band's chord, told to the conductor as keys held */
{
    uint8_t nt[4];
    int n;
    if (ch == pt.ch)
        return;
    n = pt.ch != 0xFF ? pt_chord_notes(pt.ch, nt) : 0;
    for (int i = 0; i < n; i++)
        engine_brain_key(nt[i], 0);
    n = pt_chord_notes(ch, nt);
    for (int i = 0; i < n; i++)
        engine_brain_key(nt[i], 1);
    pt.ch = (uint8_t)ch;
}
static void pt_chord_sound(int on)       /* the chord held on the band's own sounds (the beat stopped) */
{
    static const uint8_t DEG[3] = {62, 64, 65};
    if (on == pt.ch_on)
        return;
    pt.ch_on = (uint8_t)on;
    for (int i = 0; i < 3; i++)
        engine_key(PT_CHRD, DEG[i], on, on ? 92 : 0);
    engine_key(PT_BASS, 48, on, on ? 96 : 0);
}
static void pt_chord_keys(uint32_t held, uint32_t down)   /* the chord keys: the lowest is the root */
{
    static const uint8_t ON_WHITE[12] = {CH_MAJ, 0, CH_MIN, 0, CH_MIN, CH_MAJ, 0, CH_MAJ, 0, CH_MIN, 0, CH_DIM};
    if (down) {
        int root = (KEY_BASE + __builtin_ctz(held)) % 12, n = __builtin_popcount(held);
        int type = spr_black(root) ? CH_MAJ : ON_WHITE[root];
        if (n == 2)
            type = type == CH_MAJ ? CH_MIN : CH_MAJ;
        else if (n > 2)
            type = CH_7;
        if (!playing())
            pt_chord_sound(0);
        pt.shown_ch = 1;
        pt_chord(root + 12 * type);
        if (!playing())
            pt_chord_sound(1);
    } else if (!held)
        pt_chord_sound(0);
}

/* ---- reading a tune ------------------------------------------------------------------------------------------------ */

static void pt_cur_start(pt_cur_t *c)
{
    c->p = PT_TUNES[pt.tune].abc;
    c->i = 0;
}
static step_t *pt_mine(int i) { return &pats.pat[PT_MEM][7].st[i]; }   /* note i of the child's own tune */
static int pt_mine_n(void)
{
    int n = 0;
    while (n < NSTEP && pt_mine(n)->note[0])
        n++;
    return n;
}
static int pt_abc_chord(const char **pp) /* after the opening quote: a chord's name; past the closing one */
{
    static const uint8_t PC[7] = {9, 11, 0, 2, 4, 5, 7};
    const char *p = *pp;
    int root = PC[(*p++ - 'A') % 7], type = CH_MAJ;
    for (; *p && *p != '"'; p++)
        type = *p == 'm' ? CH_MIN : *p == '7' ? (type == CH_MIN ? CH_M7 : CH_7) : type;
    *pp = *p ? p + 1 : p;
    return root + 12 * type;
}
static int pt_read(pt_cur_t *c, pt_ev_t *e)   /* the tune's next note (or rest), 0 at its end */
{
    static const uint8_t PC[7] = {69, 71, 60, 62, 64, 65, 67};
    e->ch = 0;
    if (!c->p) {
        const step_t *st = pt_mine(c->i);
        if (c->i >= NSTEP || !st->note[0])
            return 0;
        e->note = st->note[0];
        e->ch = st->note[1];
        e->len = st->len;
        c->i++;
        return 1;
    }
    for (;;) {
        char k = *c->p;
        int low = k >= 'a' && k <= 'g', n = 0, v;
        if (!k)
            return 0;
        c->p++;
        if (k == '"')
            e->ch = (uint8_t)(pt_abc_chord(&c->p) + 1);
        if (k != 'z' && !low && !(k >= 'A' && k <= 'G'))
            continue;                   /* (a bar line) */
        v = k == 'z' ? 0 : low ? PC[k - 'a'] + 12 : PC[k - 'A'];
        if (*c->p == ',')
            v -= 12, c->p++;
        while (*c->p >= '0' && *c->p <= '9')
            n = n * 10 + (*c->p++ - '0');
        n = n ? n * 2 : 2;
        if (*c->p == '/')
            n /= 2, c->p++;
        e->note = (uint8_t)v;
        e->len = (uint8_t)n;
        return 1;
    }
}
static int pt_read_note(pt_cur_t *c, pt_ev_t *e)   /* the same, past the rests (a chord on one kept) */
{
    int ch = 0, r;
    while ((r = pt_read(c, e)) != 0) {
        if (e->ch)
            ch = e->ch;
        if (e->note)
            break;
    }
    e->ch = (uint8_t)ch;
    return r;
}
static void pt_tune_top(void)            /* any key plays the tune's first note next */
{
    pt_cur_start(&pt.cur);
    if (!pt_read_note(&pt.cur, &pt.nx))
        pt.nx.note = 0;
}
static int pt_tune_beat(int *bpm)        /* the beat the tune goes with, and its tempo */
{
    const pt_tune_t *tn = &PT_TUNES[pt.tune];
    *bpm = tn->bpm;
    if (pt.tune == PT_MINE && pt_mine(0)->note[3]) {
        *bpm = pt_mine(1)->note[2] * 2 + pt_mine(1)->note[3];
        return (pt_mine(0)->note[3] - 1) % PT_NBEAT;
    }
    return tn->beat;
}
static void pt_tune_set(int k)           /* tune k at its start, with its own beat */
{
    int b, bpm;
    pt.tune = (uint8_t)k;
    pt.end = 0;
    b = pt_tune_beat(&bpm);
    pt_beat_set(b, bpm);
    pt_tune_top();
    if (pt.nx.ch)                        /* (the band waits on its first chord) */
        pt_chord(pt.nx.ch - 1);
    mark_dirty();
}
static void pt_tune_step(int d)          /* the tune before or after (the child's own only if there is one) */
{
    int k = (pt.tune + d + PT_NTUNE) % PT_NTUNE;
    if (k == PT_MINE && !pt_mine_n())
        k = (k + d + PT_NTUNE) % PT_NTUNE;
    pt_tune_set(k);
}

/* ---- the tune plays itself ----------------------------------------------------------------------------------------- */

static void pt_demo_clear(int half)      /* half of T5's and the conductor's two bars, empty */
{
    int bar = pt_b()->bar;
    for (int s = half * bar; s < (half + 1) * bar; s++) {
        spr_notes(PT_TUNE, s, 0, 0, 0, 0, 4);
        spr_notes(AUX_BRAIN, s, 0, 0, 0, 0, 4);
        spr_pat(PT_TUNE)->st[s].nudge = 0;
    }
}
static void pt_demo_bar(int half)        /* the tune's next bar onto half of the patterns, if there is one */
{
    int bar = pt_b()->bar, at = half * bar;
    pt_cur_t peek;
    pt_ev_t e;
    pt_demo_clear(half);
    if (pt.dend && pt.dat <= 0)
        return;
    pt.dbars++;
    while (!pt.dend && pt.dat < bar) {
        int s = at + pt.dat;
        if (!pt_read(&pt.dcur, &e))
            break;
        if (e.ch) {
            uint8_t nt[4] = {0, 0, 0, 0};
            (void)pt_chord_notes(e.ch - 1, nt);
            spr_notes(AUX_BRAIN, s, nt[0], nt[1], nt[2], 100, 4);
            spr_pat(AUX_BRAIN)->st[s].note[3] = nt[3];
        }
        if (e.note) {
            int sw = pt_b()->feel == 1 && s % 4 == 2 && e.len > 1;   /* (a swung eighth: as the beat's) */
            spr_notes(PT_TUNE, s + sw, e.note, 0, 0, PT_VEL, e.len * 4 - 1);
            spr_pat(PT_TUNE)->st[s + sw].nudge = (int8_t)(sw ? -8 : 0);
        }
        pt.dat = (int16_t)(pt.dat + e.len);
    }
    pt.dat = (int16_t)(pt.dat - bar);
    peek = pt.dcur;
    pt.dend = (uint8_t)!pt_read(&peek, &e);
}
static void pt_stop(void)
{
    engine_transport(0);
    if (pt.demo) {
        int ch = pt.ch;
        for (int h = 0; h < 2; h++)
            pt_demo_clear(h);
        pt.ch = 0xFF;                    /* (the conductor heard the tune's chords: told its own again) */
        pt_chord(ch);
    }
    pt.demo = pt.crash = 0;
    if (pt.out) {
        pt.out = 0;
        pt_band();
    }
    pt_mutes();
}
static void pt_demo_start(void)
{
    if (playing() || pt.demo)
        pt_stop();
    pt_chord_sound(0);
    pt.demo = 1;
    pt.end = 0;
    pt_cur_start(&pt.dcur);
    pt.dend = pt.dbars = 0;
    pt.dat = (int16_t)(pt.tune == PT_MINE ? pt_mine(0)->note[2] % pt_b()->bar : 0);
    pt.dhalf = 0xFF;
    pt_demo_clear(1);
    pt_demo_bar(0);
    pt_mutes();
    engine_transport(3);
}
/* at each bar line the next bar written; past the tune's last one, the band's ending: one hit, and all stops */
static void pt_demo_follow(void)
{
    int bar = pt_b()->bar, s = eng_step[PT_TUNE] % (2 * bar), half = s >= bar;
    if (!playing())
        return;
    if (pt.out == half + 1) {
        pt.dhalf = (uint8_t)half;
        if (s % bar >= 6) {
            pt_stop();
            pt.end = 1;
        }
        return;
    }
    if (half == pt.dhalf)
        return;
    pt.dhalf = (uint8_t)half;
    pt.dbars--;
    pt_demo_bar(!half);
    if (!pt.dbars) {
        pt.out = (uint8_t)(1 + !half);
        pt_band();
    }
}
static int pt_demo_note(void)            /* the note the tune is on (0 none) */
{
    int len = 2 * pt_b()->bar, s = eng_step[PT_TUNE] % len;
    for (int i = 0; i < len; i++) {
        const step_t *st = &spr_pat(PT_TUNE)->st[(s - i + len) % len];
        if (st->note[0])
            return i * 4 < step_len_q(st->len) ? st->note[0] : 0;
    }
    return 0;
}

/* ---- the child's own tune ------------------------------------------------------------------------------------------ */

static float pt_sixteenths(uint32_t ms) { return (float)ms * (float)proj.tempo_x10 * (4.0f / 600000.0f); }
static int pt_rec_pos(void) { return (int)(pt_sixteenths(plat_ms() - pt.rt0) + 0.5f); }
static void pt_rec_len(void)             /* the last note kept lasts until now */
{
    int l = pt_rec_pos() - pt.rpos;
    if (pt.rn)
        pt_mine(pt.rn - 1)->len = (uint8_t)clampi(l, 1, 48);
}
/* a tune played with the chords off: the band finds its own. For each bar the chord of the key with the most of the
 * bar's notes in it (the first beat's count double; C where it is as good, and for the last bar if it fits at all), told
 * on the bar's first note */
static void pt_rec_chords(void)
{
    static const uint8_t CH[6] = {0, 5, 7 + 12 * CH_7, 9 + 12 * CH_MIN, 2 + 12 * CH_MIN, 4 + 12 * CH_MIN};   /* C F G7 Am Dm Em */
    static const uint8_t IN[6][4] = {{0, 4, 7, 0}, {5, 9, 0, 5}, {7, 11, 2, 5}, {9, 0, 4, 9}, {2, 5, 9, 2}, {4, 7, 11, 4}};
    int bar = pt_b()->bar, pos = pt.rlead, first = 0, was = -1;
    uint16_t w[12] = {0};
    for (int i = 0; i < pt.rn; i++)
        if (pt_mine(i)->note[1])
            return;                     /* (its own chords, played with it) */
    for (int i = 0; i < pt.rn; i++) {
        int l = pt_mine(i)->len, last = i == pt.rn - 1, best = 0, top = -1;
        w[pt_mine(i)->note[0] % 12] = (uint16_t)(w[pt_mine(i)->note[0] % 12] + (pos % bar < 4 ? 2 * l : l));
        if (!last && (pos + l) / bar == pos / bar) {
            pos += l;
            continue;
        }
        for (int c = 0; c < 6; c++) {
            int s = 0;
            for (int k = 0; k < (c == 2 ? 4 : 3); k++)
                s += w[IN[c][k]];
            s = 4 * s + (c == 0 ? 1 + (last && s ? 1000 : 0) : 0);
            if (s > top)
                top = s, best = c;
        }
        if (best != was)
            pt_mine(first)->note[1] = (uint8_t)(CH[best] + 1);
        was = best;
        pos += l;
        first = i + 1;
        for (int k = 0; k < 12; k++)
            w[k] = 0;
    }
}
static void pt_rec_stop(void)
{
    pt.rec = 0;
    if (!pt.rn) {
        pt.msg = 0;
        return;
    }
    if (pt_mine(pt.rn - 1)->len == 0)   /* (its key still down) */
        pt_rec_len();
    pt_mine(0)->note[2] = pt.rlead;
    pt_mine(0)->note[3] = (uint8_t)(pt.beat + 1);
    pt_mine(1)->note[2] = (uint8_t)(proj.tempo_x10 / 20);
    pt_mine(1)->note[3] = (uint8_t)(proj.tempo_x10 / 10 & 1);
    pt_rec_chords();
    pt.tunes = 1;
    pt.tune = PT_MINE;
    pt.end = 0;
    pt_tune_top();
    pt_mutes();
    pt_say("KEPT: MY TUNE", "any key plays it, SAVE all of it");
    mark_dirty();
}
static void pt_rec_start(void)
{
    if (pt.demo)
        pt_stop();
    pt.tunes = pt.end = 0;
    pt.rec = 1;
    pt.rn = 0;
    pt.rch = 0;
    pt_mutes();
    pt_say("RECORDING", "play a tune, then REC again");
}
static void pt_rec_note(int note)        /* a note played while recording */
{
    step_t *st;
    int pos;
    if (!pt.rn) {                        /* the first: the tune begins here, on the nearest sixteenth of the beat */
        float in = 0.0f;
        for (int i = 0; i < NSTEP; i++) {
            step_t *m = pt_mine(i);
            m->note[0] = m->note[1] = m->note[2] = m->note[3] = 0;
            m->vel = 100;
            m->len = 0;
        }
        pt.rt0 = plat_ms();
        pt.rlead = 0;
        if (playing()) {
            float six = 44100.0f * 150.0f / (float)proj.tempo_x10 * 256.0f;          /* a sixteenth, samples x 256 */
            uint32_t n, left;
            do {                         /* (both the sequencer's, as they stood together) */
                n = *(volatile uint32_t *)&seq.step_tick;
                left = *(volatile uint32_t *)&seq.six_to_next;
            } while (n != *(volatile uint32_t *)&seq.step_tick);
            in = 1.0f - (float)left / six;                                           /* how far into sixteenth n - 1 */
            pt.rlead = (uint8_t)((n + (in > 0.5f ? 0u : (uint32_t)pt_b()->bar - 1u)) % pt_b()->bar);
            in -= in > 0.5f ? 1.0f : 0.0f;
            pt.rt0 -= (uint32_t)(int32_t)(in * 150000.0f / (float)proj.tempo_x10);
        }
        pos = 0;
    } else {
        pos = pt_rec_pos();
        if (pos <= pt.rpos)
            pos = pt.rpos + 1;           /* (two keys at once: one after the other) */
        pt_mine(pt.rn - 1)->len = (uint8_t)clampi(pos - pt.rpos, 1, 48);
    }
    if (pos - pt.rpos > 48)
        pt.rt0 = plat_ms() - (uint32_t)((float)pt.rpos * 150000.0f / (float)proj.tempo_x10) -
                 (uint32_t)(48.0f * 150000.0f / (float)proj.tempo_x10), pos = pt.rpos + 48;   /* (a long think: three bars) */
    st = pt_mine(pt.rn);
    st->note[0] = (uint8_t)note;
    st->note[1] = (uint8_t)(pt.chords && pt.rch != pt.ch + 1 ? pt.ch + 1 : 0);
    st->len = 0;
    if (pt.chords)
        pt.rch = (uint8_t)(pt.ch + 1);
    pt.rpos = (uint16_t)pos;
    pt.msg = 0;
    if (++pt.rn == NSTEP)
        pt_rec_stop();
}

/* ---- the keys and the buttons -------------------------------------------------------------------------------------- */

static int pt_split(void) { return pt.chords && !pt.tunes && !pt.demo; }
static void pt_key_off(int k)
{
    if (pt.kn[k])
        engine_key(PT_KEYS, pt.kn[k], 0, 0);
    pt.kn[k] = 0;
    if (pt.rec && pt.rn && pt_mine(pt.rn - 1)->len == 0)
        pt_rec_len();
}
static void pt_key_on(int k, int note)
{
    note = clampi(note, 1, 127);
    engine_key(PT_KEYS, note, 1, PT_VEL);
    pt.kn[k] = pt.shown = (uint8_t)note;
    pt.end = pt.shown_ch = 0;
}
static void pt_any_key(int k)            /* the tunes: whichever key, the tune's next note */
{
    if (!pt.nx.note)
        return;
    for (int i = 0; i < NKEYS; i++)
        pt_key_off(i);                  /* (one note at a time) */
    if (pt.nx.ch)
        pt_chord(pt.nx.ch - 1);
    pt_key_on(k, pt.nx.note);
    if (!pt_read_note(&pt.cur, &pt.nx)) {
        pt.end = 1;                     /* (its last note: the next key starts it again) */
        pt_tune_top();
    }
}
static void pt_keys(uint32_t keys, uint32_t ch)
{
    uint32_t low = pt_split() ? (1u << PT_SPLIT) - 1u : 0u;
    if (ch & low)
        pt_chord_keys(keys & low, ch & keys & low);
    for (int k = 0; k < NKEYS; k++)
        if ((ch & ~keys) >> k & 1u)
            pt_key_off(k);
    for (int k = 0; k < NKEYS; k++)
        if ((ch & keys & ~low) >> k & 1u) {
            if (pt.tunes && !pt.demo)
                pt_any_key(k);
            else {
                pt_key_on(k, KEY_BASE + k + 12 * pt.oct);
                if (pt.rec)
                    pt_rec_note(pt.kn[k]);
            }
        }
}
static void pt_buttons(uint32_t b, uint32_t dn, uint32_t up)
{
    static const uint8_t FAM[6] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO};
    const uint32_t two = 1u << B_GLO | 1u << B_HOME;
    if (dn & two) {
        if ((b & two) == two) {          /* the grown-ups' two buttons: what the first one did, undone */
            if (pt.tone != pt.was_tone)
                pt_tone_set(pt.was_tone);
            if (pt.tunes != pt.was_tunes) {
                pt.tunes = pt.was_tunes;
                pt_mutes();
                pt_beat_set(pt.was_beat, pt.was_bpm / 10);
            }
            return;
        }
        pt.was_tone = pt.tone;
        pt.was_tunes = pt.tunes;
        pt.was_beat = pt.beat;
        pt.was_bpm = proj.tempo_x10;
    }
    for (int i = 0; i < 6; i++)
        if (dn >> FAM[i] & 1u)
            pt_tone_set(pt.tone / 2 == i ? pt.tone ^ 1 : 2 * i);
    if (dn >> B_PLAY & 1u) {
        pt_chord_sound(0);
        if (playing())
            pt_stop();
        else
            engine_transport(3);
    }
    if (dn & (1u << B_OCTDN | 1u << B_OCTUP)) {
        int d = dn >> B_OCTUP & 1u ? 1 : -1;
        if (pt.tunes || pt.demo) {
            pt_tune_step(d);
            if (pt.demo)
                pt_demo_start();
        } else {
            pt.oct = (int8_t)clampi(pt.oct + d, -2, 2);
            pt_say(pt.oct ? (pt.oct > 0 ? "HIGHER" : "LOWER") : "MIDDLE", "OCT- lower, OCT+ higher");
            mark_dirty();
        }
    }
    if (spr.few)
        return;
    if (dn >> B_ARP & 1u) {
        pt_chord_sound(0);
        pt.chords ^= 1u;
        pt_mutes();
        if (pt.chords)
            pt_say("CHORDS ON", "one finger on the low keys");
        else
            pt_say("CHORDS OFF", "every key plays its note");
        mark_dirty();
    }
    if (dn >> B_HOME & 1u) {
        pt_chord_sound(0);
        if (pt.demo)
            pt_stop();
        if (pt.rec)
            pt_rec_stop();
        pt.tunes ^= 1u;
        pt.end = 0;
        if (pt.tunes)
            pt_tune_set(pt.tune);
        else
            pt_say("TUNES OFF", "every key plays its note");
        pt_mutes();
    }
    if (dn >> B_SAVE & 1u) {
        if (pt.rec)
            pt_rec_stop();
        if (pt.demo)
            pt_stop();
        else {
            if (!pt.tunes)
                pt_tune_set(pt.tune);
            pt_demo_start();
        }
    }
    if (dn >> B_REC & 1u) {
        if (pt.rec)
            pt_rec_stop();
        else
            pt_rec_start();
    }
    if (dn >> B_SEQ & 1u) {
        pt.fill = 1;
        pt_drums();
        if (!playing()) {
            pt_chord_sound(0);
            engine_transport(3);
        }
    } else if (up >> B_SEQ & 1u) {       /* let go: the beat again, a cymbal on the next bar line */
        pt.fill = 0;
        pt.crash = (uint8_t)(1 + (eng_step[PT_DRUM] < pt_b()->bar ? pt_b()->bar : 0));
        pt_drums();
    }
}
static void pt_input(void)               /* the keys and the buttons: each frame, and between frames */
{
    uint32_t keys = plat_keys() & ((1u << NKEYS) - 1u), b = plat_buttons(), ch = keys ^ pt.keys, dn = b & ~pt.btn, up = pt.btn & ~b;
    pt.keys = keys;
    pt.btn = b;
    if (ch)
        pt_keys(keys, ch);
    if (dn | up)
        pt_buttons(b, dn, up);
    if (keys | b | ch)
        ui.act_t = plat_ms();
}
static void pt_beat_turn(int d)          /* the next beat; under a tune, the next with as many beats to the bar */
{
    int k = pt.beat, bar = pt_b()->bar;
    do
        k = (k + d + PT_NBEAT) % PT_NBEAT;
    while ((pt.tunes || pt.demo) && PT_BEATS[k].bar != bar);
    if (k != pt.beat)
        pt_beat_set(k, PT_BEATS[k].bpm);
}

/* ---- the project --------------------------------------------------------------------------------------------------- */

static void pt_keep(void)                /* the choices into the project's spare steps (every value + 1: 0 is none) */
{
    step_t *st = pats.pat[PT_MEM][6].st;
    for (int i = 0; i < PT_NTONE; i++)
        for (int k = 0; k < 4; k++)
            st[i].note[k] = (uint8_t)(pt.num[i][k] + 1);
    st[PT_NTONE].note[0] = (uint8_t)(pt.tone + 1);
    st[PT_NTONE].note[1] = (uint8_t)(pt.beat + 1);
    st[PT_NTONE].note[2] = (uint8_t)(pt.tune + 1);
    st[PT_NTONE].note[3] = (uint8_t)(pt.oct + 3);
    st[PT_NTONE + 1].note[0] = (uint8_t)(1 + pt.chords);
}
static int pt_back(int v, int n, int def) { return v >= 1 && v <= n ? v - 1 : def; }
static void pt_make(int fresh)           /* the project in RAM made PIPTONE's: its choices back, its band from the tables */
{
    const step_t *st = pats.pat[PT_MEM][6].st;
    uint8_t *p;
    memset(&pt, 0, sizeof pt);
    pt.ch = 0xFF;
    pt.dhalf = 0xFF;
    for (int i = 0; i < PT_NTONE; i++)
        for (int k = 0; k < 4; k++)
            pt.num[i][k] = (uint8_t)pt_back(fresh ? 0 : st[i].note[k], 10, PT_TONES[i].num[k]);
    if (!fresh) {
        pt.tone = (uint8_t)pt_back(st[PT_NTONE].note[0], PT_NTONE, 0);
        pt.beat = (uint8_t)pt_back(st[PT_NTONE].note[1], PT_NBEAT, 0);
        pt.tune = (uint8_t)pt_back(st[PT_NTONE].note[2], PT_NTUNE, 0);
        pt.oct = (int8_t)(pt_back(st[PT_NTONE].note[3], 5, 2) - 2);
        pt.chords = (uint8_t)pt_back(st[PT_NTONE + 1].note[0], 2, 0);
    } else
        proj.tempo_x10 = (uint16_t)(PT_BEATS[0].bpm * 10);
    if (pt.tune == PT_MINE && !pt_mine_n())
        pt.tune = 0;
    spr_quiet_tracks();
    proj.groove = GR_SWING;
    p = proj.trk[PT_DRUM].par;
    sound_default(p, EG_DRUMLINE);
    for (int k = 0; k < DL_NSOUND; k++) {
        const uint8_t *g = PT_KIT[k];
        p[TP_DRUM(k, DP_MODEL)] = g[0];
        for (int j = 0; j < 4; j++) {
            p[TP_DRUM(k, DP_K1 + j)] = g[1 + j];
            p[TP_DRUMX(k, j)] = g[5 + j];
        }
        p[TP_DRUM(k, DP_VOLUME)] = g[9];
        p[TP_DRUM(k, DP_PAN)] = g[10];
        p[TP_DRUM(k, DP_MODE)] = g[11];
        p[TP_DRUM(k, DP_DECAY)] = g[12];
        p[TP_DRUM(k, DP_CUT)] = g[13];
        p[TP_DRUM(k, DP_FTYPE)] = g[14];
        p[TP_DRUM(k, DP_SEND1)] = p[TP_DRUM(k, DP_SEND2)] = 0;
    }
    set_name(&proj.trk[PT_DRUM], "drums");
    for (int t = PT_BASS; t <= PT_MEM; t++) {
        const pt_tone_t *n = t == PT_BASS ? &PT_BAND[0] : t == PT_CHRD ? &PT_BAND[1] : t == PT_TINK ? &PT_BAND[2]
                                                                                             : &PT_TONES[pt.tone];
        pt_voice(t, n, t == PT_KEYS || t == PT_TUNE ? pt.num[pt.tone] : n->num);
        proj.trk[t].par[TP_BRAIN] = (uint8_t)(t == PT_BASS || t == PT_CHRD || t == PT_TINK ? BM_DEGREE : BM_NO);
    }
    {
        static const uint8_t LV[NTRK] = {90, 99, 77, 106, 106, 86, 100, 100};   /* (the tune over the band) */
        for (int t = 0; t < NTRK; t++)
            proj.trk[t].par[TP_LEVEL] = LV[t];
    }
    p = proj.trk[AUX_FX1].par;           /* the echo: a dotted eighth, a few repeats, dull ones */
    p[TP_ENGINE] = FXT_DELAY;
    p[TP_E1] = 88;
    p[TP_E1 + 1] = 40;
    p[TP_E1 + 2] = 62;
    p[TP_E1 + 3] = 64;
    p[TP_FENV] = 40;
    p[TP_LEVEL] = 104;
    pats.scene[0].brain_key = 0;
    pats.scene[0].brain_scale = BS_MAJOR;
    for (int t = 0; t <= AUX_BRAIN; t++)
        spr_fresh(t, 32);                /* (the conductor's own steps were quarters: sixteenths too) */
    pt_band();
    pt_tune_top();
    proj.rsv[1] = 0;
    proj.rsv[9] = PIP_MAGIC;
}
static void pt_leave(void)               /* the grown-ups' menu over it: nothing held goes on sounding */
{
    for (int k = 0; k < NKEYS; k++)
        pt_key_off(k);
    pt_chord_sound(0);
    if (pt.fill) {
        pt.fill = 0;
        pt_drums();
    }
}
static void pt_enter(void)               /* (back) to it: what is held now is not a press */
{
    if (spr.few && (pt.chords || pt.tunes || pt.demo || pt.rec)) {   /* (their buttons do nothing now: all of them off) */
        if (pt.demo)
            pt_stop();
        pt.chords = pt.tunes = pt.rec = 0;
    }
    pt_mutes();
    pt.keys = plat_keys() & ((1u << NKEYS) - 1u);
    pt.btn = plat_buttons();
    pt.sig[0] = pt.sig[1] = 0;
    pt.msg = 0;
}

/* ---- the screen ----------------------------------------------------------------------------------------------------- */

#define PT_BODY RGB(241, 229, 207)
#define PT_PRINT RGB(72, 58, 46)
#define PT_RIM RGB(112, 100, 82)
#define PT_LCD RGB(189, 203, 170)
#define PT_GHOST RGB(178, 192, 159)
#define PT_SEG RGB(36, 47, 36)
#define PT_HALF RGB(96, 110, 88)
#define PT_CLAY RGB(200, 104, 74)

/* a segment of a display's digit: a bar with pointed ends */
static void pt_hseg(int32_t x, int32_t y, int32_t len, int32_t t, uint16_t c)
{
    for (int32_t i = 0; i < t; i++) {
        int32_t d = 2 * i - (t - 1);
        d = (d < 0 ? -d : d) / 2;
        cv_rect(x + d, y + i, len - 2 * d, 1, c);
    }
}
static void pt_vseg(int32_t x, int32_t y, int32_t len, int32_t t, uint16_t c)
{
    for (int32_t i = 0; i < t; i++) {
        int32_t d = 2 * i - (t - 1);
        d = (d < 0 ? -d : d) / 2;
        cv_rect(x + i, y + d, 1, len - 2 * d, c);
    }
}
static void pt_seven(int32_t x, int32_t y, int32_t w, int32_t h, int32_t t, int v)   /* a digit; its dark segments faint */
{
    static const uint8_t M[11] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0};
    uint32_t m = M[v < 0 || v > 9 ? 10 : v];
    int32_t hl = w - t, vl = (h - t) / 2, o = t / 2;
#define PT_ON(b) (m >> (b) & 1u ? PT_SEG : PT_GHOST)
    pt_hseg(x + o, y, hl, t, PT_ON(0));
    pt_vseg(x + w - t, y + o + 1, vl - 1, t, PT_ON(1));
    pt_vseg(x + w - t, y + vl + o + 1, vl - 1, t, PT_ON(2));
    pt_hseg(x + o, y + 2 * vl, hl, t, PT_ON(3));
    pt_vseg(x, y + vl + o + 1, vl - 1, t, PT_ON(4));
    pt_vseg(x, y + o + 1, vl - 1, t, PT_ON(5));
    pt_hseg(x + o, y + vl, hl, t, PT_ON(6));
#undef PT_ON
}
static void pt_number(int32_t x, int32_t y, int32_t w, int32_t h, int32_t t, int v, int digits)   /* leading ones dark */
{
    for (int i = digits - 1, first = 1; i >= 0; i--, first = 0) {
        pt_seven(x + i * (w + t), y, w, h, t, v || first ? v % 10 : -1);
        v /= 10;
    }
}
/* Pip, a seed with two leaves: standing on (cx, by) or in the air over it; a ghost where it could be */
static void pt_pip(float cx, float by, float s, int up, int asleep, uint16_t c)
{
    float y = by - (up ? 7.0f * s : 0.0f);
    cv_dotf(cx, y - 8.5f * s, 7.0f * s, c);
    cv_dotf(cx, y - 13.0f * s, 5.0f * s, c);
    spr_leaf(cx, y - 17.0f * s, cx - 8.0f * s, y - 23.0f * s, 2.9f * s, c);
    spr_leaf(cx, y - 17.0f * s, cx + 8.0f * s, y - 24.0f * s, 2.9f * s, c);
    cv_dotf(cx - (up ? 5.0f : 3.6f) * s, y - (up ? 1.5f : 0.6f) * s, 1.8f * s, c);
    cv_dotf(cx + (up ? 5.0f : 3.6f) * s, y - (up ? 1.5f : 0.6f) * s, 1.8f * s, c);
    if (c == PT_GHOST)
        return;
    for (int i = -1; i <= 1; i += 2) {
        float ex = cx + 2.8f * s * (float)i, ey = y - 11.0f * s;
        if (asleep)
            cv_linef(ex - 1.4f * s, ey, ex + 1.4f * s, ey, PT_LCD, 1.1f * s);
        else
            cv_dotf(ex, ey, 1.25f * s, PT_LCD);
    }
}
static const char *pt_name(int note) { return spr.names == NM_SOLFA ? SP_SOL[note % 12] : SP_LET[note % 12]; }
static char *pt_chord_name(int ch, char *b)
{
    s_cat(s_cat(b, SP_LET[ch % 12]), PT_TYPE_NAME[ch / 12 % 5]);
    return b;
}
static int pt_said(void) { return pt.msg && plat_ms() - pt.msg_t < 1900u; }
static int pt_tuning(void) { return (pt.tunes || pt.demo) && !(pt.num_t && plat_ms() - pt.num_t < 1500u); }
static void pt_rim(int32_t y)            /* the display's window, 230 x 148 from y */
{
    cv_round(4, y - 1, 232, 150, 9, PT_RIM);
    cv_round(5, y, 230, 148, 8, PT_LCD);
}
/* the top half: the name on the body; the sound, its number (or the tune's coming notes), the note played */
static void pt_draw_top(void)
{
    static const char *const KN[4] = {"bright", "long", "wobble", "echo"};
    int note = pt.demo ? pt_demo_note() : pt.shown, said = pt_said(), tuning = pt_tuning(), held = 0, chord = pt.shown_ch && pt_split();
    char b[16];
    uint32_t h;
    if (pt.demo && !note)
        note = pt.shown;
    else if (pt.demo)
        pt.shown = (uint8_t)note;
    for (int k = 0; k < NKEYS; k++)
        held |= pt.kn[k] != 0;
    held |= pt.demo;
    if (chord) {                         /* a chord key last: its root's name, whatever the note before it was */
        note = 60 + pt.ch % 12;
        held = (pt.keys & ((1u << PT_SPLIT) - 1u)) != 0;
    }
    h = hash_u(hash_u(2166136261u, (uint32_t)pt.tone | (uint32_t)note << 8 | (uint32_t)held << 16 | (uint32_t)said << 17 |
                                       (uint32_t)tuning << 18 | (uint32_t)pt.rec << 19 | (uint32_t)spr.names << 20 |
                                       (uint32_t)pt.end << 22 | (uint32_t)pt.chords << 23),
               (uint32_t)pt.ch | (uint32_t)pt.rn << 8 | (uint32_t)pt.tune << 16 | (uint32_t)(pt.nx.note) << 20);
    h = hash_u(h, (uint32_t)(uintptr_t)(said ? pt.msg : 0) ^ (uint32_t)(uintptr_t)pt.cur.p ^ (uint32_t)pt.cur.i << 24);
    for (int k = 0; k < 4; k++)
        h = hash_u(h, pt.num[pt.tone][k]);
    if (h == pt.sig[0])
        return;
    pt.sig[0] = h;
    cv_begin(240, 120, PT_BODY);
    cv_text(8, 1, &FONT_B, "PIPTONE", PT_PRINT);
    for (int i = 0; i < 3; i++)
        cv_rect(74, 6 + 4 * i, 158, 2, i == 0 ? SP_SAGE_D : i == 1 ? SP_OCHRE : PT_CLAY);
    pt_rim(22);
    pt_number(12, 29, 11, 19, 3, pt.tone + 1, 2);
    {   /* (a long name smaller: the note's sharp comes that far) */
        const char *nm = PT_TONES[pt.tone].name;
        int big = text_w(&FONT_M, nm) <= 102;
        cv_text(42, big ? 26 : 30, big ? &FONT_M : &FONT_B, nm, PT_SEG);
    }
    if (said) {
        cv_text(12, 62, &FONT_B, pt.msg, PT_SEG);
        cv_text(12, 82, &FONT_XS, pt.msg2, PT_HALF);
    } else if (pt.rec) {
        cv_dotf(19.0f, 71.0f, 6.0f, PT_SEG);
        pt_number(34, 60, 13, 23, 3, pt.rn, 2);
        cv_text(72, 64, &FONT_B, "notes", PT_SEG);
        cv_text(12, 92, &FONT_XS, "REC when it is done", PT_HALF);
    } else if (tuning) {
        pt_cur_t c = pt.cur;
        pt_ev_t e = pt.nx;
        int32_t x = 12;
        cv_text(12, 56, &FONT_B, PT_TUNES[pt.tune].name, PT_SEG);
        if (pt.demo)
            cv_text(12, 80, &FONT_XS, "playing by itself", PT_HALF);
        for (int i = 0; !pt.demo && e.note; i++) {   /* the notes to come, the next one in a box */
            const char *nm = spr.names == NM_HIDDEN ? "o" : pt_name(e.note);
            int32_t w = text_w(&FONT_B, nm);
            if (x + w > 142)
                break;
            if (!i)
                cv_round(x - 4, 78, w + 8, 20, 4, PT_SEG);
            cv_text(x, 80, &FONT_B, nm, i ? PT_HALF : PT_LCD);
            x += w + (i ? 9 : 12);
            if (!pt_read_note(&c, &e))
                break;
        }
    } else
        for (int k = 0; k < 4; k++) {
            pt_seven(14 + 34 * k, 58, 18, 31, 4, pt.num[pt.tone][k]);
            text_c(24 + 34 * k, 94, &FONT_XS, KN[k], PT_HALF);
        }
    if (!note || spr.names == NM_HIDDEN || (pt.end && !held))    /* (a tune come to its end: Pip is pleased) */
        pt_pip(189.0f, 100.0f, 2.3f, held || pt.end, 0, PT_SEG);
    else {
        text_c(189, 21, &LFONT_G, pt_name(note), held ? PT_SEG : PT_HALF);
        if (pt.chords || pt.tunes) {
            if (pt.ch != 0xFF && !pt.demo) {
                (void)pt_chord_name(pt.ch, b);
                s_cat(b + s_len(b), " chord");
                text_c(189, 100, &FONT_B, b, PT_HALF);
            }
        } else
            text_c(189, 100, &FONT_B, note < 60 ? "low" : note < 72 ? "middle" : "high", PT_HALF);
    }
    cv_blit(0, 0);
}
/* the bottom half: the beat, its count with Pip on it, and the keys */
static void pt_draw_bottom(void)
{
    const pt_beat_t *b = pt_b();
    int s = playing() ? eng_step[PT_DRUM] % b->bar : -1, beats = b->bar / 4, at = s < 0 ? 0 : s / 4, up = s >= 0 && s % 4 >= 2;
    uint32_t lit = pt.keys, h;
    int next = pt.tunes && !pt.demo && pt.nx.note ? pt.nx.note - KEY_BASE : -1, note = pt.demo ? pt_demo_note() : 0;
    if (pt.tunes && !pt.demo) {          /* the tune's note lights where it lives, whichever key played it */
        lit = 0;
        for (int k = 0; k < NKEYS; k++)
            if (pt.kn[k] >= KEY_BASE && pt.kn[k] < KEY_BASE + NKEYS)
                lit |= 1u << (pt.kn[k] - KEY_BASE);
    }
    if (note >= KEY_BASE && note < KEY_BASE + NKEYS)
        lit |= 1u << (note - KEY_BASE);
    h = hash_u(hash_u(2166136261u, lit),
               (uint32_t)pt.beat | (uint32_t)at << 4 | (uint32_t)up << 6 | (uint32_t)(s >= 0) << 7 | (uint32_t)(next + 1) << 8 |
                   (uint32_t)pt_split() << 14 | (uint32_t)proj.tempo_x10 << 15);
    if (h == pt.sig[1])
        return;
    pt.sig[1] = h;
    cv_begin(240, 120, PT_BODY);
    pt_rim(-98);
    cv_rect(12, 0, 216, 1, PT_GHOST);
    pt_number(12, 7, 9, 15, 2, pt.beat + 1, 2);
    cv_text(38, 5, &FONT_B, b->name, PT_SEG);
    cv_dotf(16.0f, 42.0f, 2.8f, PT_HALF);  /* the tempo, a note before it */
    cv_linef(18.2f, 42.0f, 18.2f, 31.0f, PT_HALF, 1.3f);
    pt_number(26, 29, 9, 15, 2, proj.tempo_x10 / 10, 3);
    for (int i = 0; i < beats; i++) {    /* the count: a mound a beat, Pip where the beat is */
        float x = (beats == 3 ? 130.0f : 114.0f) + (float)i * 30.0f;
        for (int j = -2; j <= 2; j++)
            cv_dotf(x + 3.4f * (float)j, 43.0f + 0.35f * (float)(j * j), i ? 2.4f : 3.2f, i ? SP_OCHRE : PT_CLAY);
        if (i != at || up)
            pt_pip(x, 38.0f, 1.0f, 0, 0, PT_GHOST);
        if (i == at)
            pt_pip(x + (up ? 15.0f : 0.0f), 38.0f, 1.0f, up, s < 0, PT_SEG);
    }
    {   /* the keys: the held lit; the tune's next marked; the chord keys under a bar of their own */
        const int32_t x0 = 8, ww = 14, bw = 9, y = 60, kh = 54, bh = 32;
        int wi = 0;
        for (int k = 0; k < NKEYS; k++) {
            int32_t x = x0 + wi * ww;
            if (spr_black(KEY_BASE + k))
                continue;
            cv_round(x, y, ww - 1, kh, 2, lit >> k & 1u ? SP_SAGE : SP_WKEY);
            if (k == next && !(lit >> k & 1u))
                cv_dotf((float)x + 6.0f, (float)(y + kh - 9), 3.6f, PT_CLAY);
            wi++;
        }
        wi = 0;
        for (int k = 0; k < NKEYS; k++) {
            int32_t x = x0 + wi * ww - bw / 2 - 1;
            if (!spr_black(KEY_BASE + k)) {
                wi++;
                continue;
            }
            cv_round(x, y, bw, bh, 2, lit >> k & 1u ? SP_SAGE_D : PT_PRINT);
        }
        if (pt_split()) {                /* F3..E4: seven white keys */
            cv_round(x0, y + kh + 2, 7 * ww - 1, 3, 1, SP_OCHRE);
            cv_round(x0 + 7 * ww, y + kh + 2, 9 * ww - 1, 3, 1, SP_SAGE_D);
        }
    }
    cv_blit(0, 120);
}

/* ---- the frame ------------------------------------------------------------------------------------------------------ */

static void pt_lights(void)
{
    static const uint8_t FAM[6] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO};
    uint32_t b = 1u << FAM[pt.tone / 2], usable = 0x3Fu << B_FX | 1u << B_PLAY | 1u << B_OCTDN | 1u << B_OCTUP, mid = 0, keys = pt.keys;
    int s = playing() ? eng_step[PT_DRUM] : -1, note = pt.demo ? pt_demo_note() : 0;
    if (!spr.few)
        usable |= 1u << B_HOME | 1u << B_SAVE | 1u << B_ARP | 1u << B_SEQ | 1u << B_REC;
    b |= pt.chords ? 1u << B_ARP : 0u;
    b |= pt.tunes ? 1u << B_HOME : 0u;
    b |= pt.demo ? 1u << B_SAVE : 0u;
    b |= pt.rec ? 1u << B_REC : 0u;
    b |= pt.fill ? 1u << B_SEQ : 0u;
    b |= pt.oct > 0 && !pt.tunes ? 1u << B_OCTUP : pt.oct < 0 && !pt.tunes ? 1u << B_OCTDN : 0u;
    if (s >= 0 && s % 4 < 2)
        b |= LED_PLAY_GREEN;             /* on the beat */
    if (note >= KEY_BASE && note < KEY_BASE + NKEYS)
        keys |= 1u << (note - KEY_BASE);
    if (pt.tunes && !pt.demo && pt.nx.note >= KEY_BASE && pt.nx.note < KEY_BASE + NKEYS)
        mid = 1u << (pt.nx.note - KEY_BASE);
    plat_lights(b, keys, usable, pt_split() ? (1u << PT_SPLIT) - 1u : 0u, 1);
    plat_lights_mid(0, mid);
}
static void pt_frame(void)
{
    int32_t e;
    pt_input();
    if ((e = plat_enc(EN_SELECT)) != 0)
        set_tempo_x10(((int)proj.tempo_x10 + 5) / 10 * 10 + accel(EN_SELECT, e) * 10);
    if ((e = plat_enc(EN_ALGO)) != 0)
        pt_beat_turn(e > 0 ? 1 : -1);
    if ((e = plat_enc(EN_PRESET)) != 0)
        pt_tone_set((pt.tone + (e > 0 ? 1 : PT_NTONE - 1)) % PT_NTONE);
    for (int k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            pt_num_turn(k, e > 0 ? 1 : -1);
    if (pt.demo)
        pt_demo_follow();
    if (pt.crash && !pt.fill && eng_step[PT_DRUM] >= pt.crash && eng_step[PT_DRUM] < pt.crash + 4) {
        pt.crash = 0;                    /* (it has sounded: the beat's own bar line again) */
        pt_drums();
    }
    pt_lights();
    if (ui.dirty && proj_slot < NPROJ && !playing() && !pt.rec && !(pt.keys | pt.btn) && eng_voices == 0 &&
        eng_quiet >= AUTOSAVE_QUIET && plat_ms() - ui.act_t >= AUTOSAVE_MS && !(proj.rsv[2] & AUTOSAVE_OFF)) {
        pt_keep();
        if (project_save(proj_slot) == 0)
            ui.dirty = 0;
    }
    pt.half ^= 1u;                       /* a half a frame: the keys are read between them */
    if (pt.half)
        pt_draw_top();
    else
        pt_draw_bottom();
}
