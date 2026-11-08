// =============================================================================
//  Sunsetter: Multi Band Reverb
//  A rebuild of Jeremy Clark's Imagine Plugins design in Faust.
//
//  Signal flow (same as the original patch):
//    Stereo In -> 4-band split (200 / 700 / 2000 Hz, 12 dB/oct)
//              -> one reverb per band (L: Hall, LM: Lush, HM: Shimmer, H: Hall)
//              -> sum -> Harmonic saturation (Drive / Gain / Mix) -> Stereo Out
//
//  Paste this whole file into https://faustide.grame.fr to hear it, then use
//  the IDE's Export button to build an Audio Unit (see README).
// =============================================================================

declare name        "Sunsetter";
declare description "Multi Band Reverb";
declare author      "Jeremy Clark";
declare version     "1.0";
declare license     "GPL";   // jpverb (used below) is GPL2+

import("stdfaust.lib");

// ---------------------------------------------------------------- settings --
// Crossover points from the original Band Split block. Edit freely.
SPLIT1 = 200;
SPLIT2 = 700;
SPLIT3 = 2000;

MAX_PREDELAY_MS = 500;

// ------------------------------------------------------------ band splitter --
// 12 dB/oct Linkwitz-Riley (LR2) crossovers arranged as a tree with allpass
// compensation, so that with every band at 100% dry the four bands sum back
// to a flat (phase-shifted only) signal.
lp2(f) = fi.lowpass(1, f)  : fi.lowpass(1, f);
hp2(f) = fi.highpass(1, f) : fi.highpass(1, f);
ap2(f) = _ <: lp2(f), hp2(f) : -;          // LR2 lowpass - highpass = allpass
inv    = *(-1);                            // LR2 needs one leg inverted

split4 = _ <: lowGroup, highGroup
with {
    lowGroup  = lp2(SPLIT2)       <: (lp2(SPLIT1), (hp2(SPLIT1) : inv)) : par(i, 2, ap2(SPLIT3));
    highGroup = hp2(SPLIT2) : inv <: (lp2(SPLIT3), (hp2(SPLIT3) : inv)) : par(i, 2, ap2(SPLIT1));
};

// L,R in -> (L-band, R-band) pairs for bands 0..3 (band-major order)
stereoSplit = (split4, split4)
            : route(8, 8, (1,1), (5,2), (2,3), (6,4), (3,5), (7,6), (4,7), (8,8));

// ------------------------------------------------------------ reverb types --
//  index:          0 Room  1 Plate  2 Hall  3 Lush  4 Shimmer

pick(t, a, b, c, d, e) = ba.selectn(5, t, a, b, c, d, e) : si.smoo;

sizeMul(t)  = pick(t, 0.55, 0.80, 1.20, 1.40, 1.30);
decayMul(t) = pick(t, 0.40, 0.80, 1.00, 1.30, 1.40);
damp(t)     = pick(t, 0.30, 0.00, 0.20, 0.15, 0.10);
diffuse(t)  = pick(t, 0.707, 0.85, 0.707, 0.75, 0.75);
modDepth(t) = pick(t, 0.05, 0.10, 0.10, 0.60, 0.30);
modFreq(t)  = pick(t, 1.00, 2.00, 1.50, 0.80, 0.50);
lowMul(t)   = pick(t, 1.00, 0.70, 1.00, 1.00, 1.00);
highMul(t)  = pick(t, 0.60, 1.00, 0.70, 0.80, 0.90);
shimmer(t)  = pick(t, 0, 0, 0, 0, 0.35);    // octave-up feedback amount

// jpverb's delay lengths are in samples, tuned at 44.1 kHz. Scale so the
// size and decay knobs mean the same thing at 48 / 88.2 / 96 kHz.
srScale = ma.SR / 44100;

// One reverb engine; "Type" reshapes it rather than switching engines,
// which keeps CPU low and makes type changes click-free.
reverb(t, sizeKnob, decayKnob) = (si.bus(4) :> si.bus(2) : verb) ~ shimmerLoop
with {
    t60  = 0.3 * pow(40, decayKnob) * decayMul(t);          // 0.3 s .. 12 s
    size = (0.6 + 1.6 * sizeKnob) * sizeMul(t) * srScale : max(0.5) : min(5);
    verb = re.jpverb(t60 * srScale, damp(t), size, diffuse(t),
                     modDepth(t), modFreq(t),
                     lowMul(t), 1, highMul(t), 500, 4000);
    // Shimmer: pitch the tail up an octave and feed it back in.
    shimmerLoop = par(i, 2, ef.transpose(4096, 1024, 12)
                          : fi.highpass(1, 150) : fi.lowpass(2, 7000)
                          : *(shimmer(t)) : ma.tanh);
};

// ---------------------------------------------------------------- one band --
band(defaultType) = si.bus(2) <: (dryPath, wetPath) :> si.bus(2)
with {
    t     = nentry("[0]Type [style:menu{'Room':0;'Plate':1;'Hall':2;'Lush':3;'Shimmer':4}]", defaultType, 0, 4, 1);
    pre   = hslider("[1]Pre-Delay [style:knob][unit:ms]", 0, 0, MAX_PREDELAY_MS, 1);
    sz    = hslider("[2]Size [style:knob][unit:%]",  50, 0, 100, 1) / 100;
    dec   = hslider("[3]Decay [style:knob][unit:%]", 50, 0, 100, 1) / 100;
    dry   = hslider("[4]Dry [style:knob][unit:%]",  100, 0, 100, 1) / 100 : si.smoo;
    wet   = hslider("[5]Wet [style:knob][unit:%]",  100, 0, 100, 1) / 100 : si.smoo;

    preSamps = pre * ma.SR / 1000 : si.smoo;
    preDelay = de.fdelay(131072, preSamps);

    dryPath = par(i, 2, *(dry));
    wetPath = par(i, 2, preDelay) : reverb(t, sz, dec) : par(i, 2, *(wet));
};

bands = hgroup("[0]Bands", (
          vgroup("[0]L",  band(2)),     // Hall
          vgroup("[1]LM", band(3)),     // Lush
          vgroup("[2]HM", band(4)),     // Shimmer
          vgroup("[3]H",  band(2))))    // Hall
        :> si.bus(2);

// --------------------------------------------------------------- harmonic --
// Asymmetric tanh: the small bias adds even (2nd) harmonics on top of the
// odd harmonics of plain tanh, for a warmer "analog" character.
harmonic = vgroup("[1]Harmonic", si.bus(2) <: (par(i, 2, sat), par(i, 2, *(1 - mix))) :> si.bus(2))
with {
    drive = hslider("[0]Harmonic Drive [style:knob][unit:%]", 40, 0, 100, 1) / 100;
    gain  = hslider("[1]Harmonic Gain [style:knob][unit:dB]", -10.8, -24, 12, 0.1);
    mix   = hslider("[2]Harmonic Mix [style:knob][unit:%]", 100, 0, 100, 1) / 100 : si.smoo;

    pre   = ba.db2linear(drive * 24) : si.smoo;   // 0..+24 dB into the shaper
    post  = ba.db2linear(gain) : si.smoo;
    bias  = 0.15;
    sat(x) = (ma.tanh(x * pre + bias) - ma.tanh(bias)) : fi.dcblocker : *(post) : *(mix);
};

// ------------------------------------------------------------------ main --
process = hgroup("Sunsetter", stereoSplit : bands : harmonic);
