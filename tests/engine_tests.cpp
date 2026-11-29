// Checks the engine against the figures in the Rogue service manual.
#include "../dsp/Presets.h"

#include <cstdio>
#include <cstdlib>
#include <vector>

using rogue::Engine;
using rogue::Params;

static int failures = 0;

static void check (bool ok, const char* what, double got, double lo, double hi)
{
    std::printf ("%s  %-58s got %10.4f  (want %.4f .. %.4f)\n", ok ? "ok  " : "FAIL", what, got, lo, hi);
    if (! ok) ++failures;
}
static void within (const char* what, double got, double lo, double hi) { check (got >= lo && got <= hi, what, got, lo, hi); }

static std::vector<float> run (Engine& e, double seconds, double fs)
{
    std::vector<float> buf ((size_t) (seconds * fs));
    e.process (buf.data(), (int) buf.size());
    return buf;
}

// Fundamental frequency from interpolated zero crossings of a low-passed copy.
static double measureHz (const std::vector<float>& x, double fs, double expected)
{
    const double a = 1.0 - std::exp (-2.0 * 3.141592653589793 * expected * 1.2 / fs);
    double z1 = 0, z2 = 0, z3 = 0, prev = 0, first = -1, last = -1;
    int count = 0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        z1 += (x[i] - z1) * a; z2 += (z1 - z2) * a; z3 += (z2 - z3) * a;
        const double v = z3;
        if (i > x.size() / 8 && prev <= 0.0 && v > 0.0)
        {
            const double t = (double) i - v / (v - prev);
            if (first < 0) first = t; else ++count;
            last = t;
        }
        prev = v;
    }
    return count > 0 ? count * fs / (last - first) : 0.0;
}

static double rms (const std::vector<float>& x, size_t from = 0)
{
    double s = 0; for (size_t i = from; i < x.size(); ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) (x.size() - from));
}
static double peak (const std::vector<float>& x)
{
    double p = 0; for (float v : x) p = std::max (p, (double) std::fabs (v)); return p;
}
static double cents (double f, double ref) { return 1200.0 * std::log2 (f / ref); }

static Params plainSaw()
{
    Params p;
    p.osc1Level = 0.4f; p.osc2Level = 0.0f; p.noiseLevel = 0.0f;
    p.cutoff = 1.0f; p.emphasis = 0.0f; p.contourAmt = 0.0f; p.kbdTrack = 0.0f;
    p.vcaMode = 2; p.masterVolume = 1.0f;
    return p;
}

static void testTuning (double fs)
{
    std::printf ("\n-- tuning @ %.0f Hz\n", fs);
    Engine e; e.prepare (fs);
    Params p = plainSaw();

    p.octave = 0; e.setParams (p); e.reset(); e.noteOn (41); // low F at 32'
    within ("low F, 32' (spec 43.65 Hz), cents", cents (measureHz (run (e, 2.0, fs), fs, 43.65), 43.65), -4, 4);
    e.noteOff (41); e.noteOn (45);                            // low A at 32'
    within ("low A, 32' (alignment: 55 Hz), cents", cents (measureHz (run (e, 2.0, fs), fs, 55.0), 55.0), -4, 4);
    e.noteOff (45); e.noteOn (69);                            // high A at 32'
    within ("high A, 32' (alignment: 220 Hz), cents", cents (measureHz (run (e, 1.0, fs), fs, 220.0), 220.0), -4, 4);
    p.octave = 2; e.setParams (p);
    within ("high A, 8' (alignment: 880 Hz), cents", cents (measureHz (run (e, 1.0, fs), fs, 880.0), 880.0), -4, 4);

    // Oscillator 2 interval and controller ranges
    p = plainSaw(); p.osc1Level = 0.0f; p.osc2Level = 0.4f; p.octave = 1;
    p.interval = 0.125f; e.setParams (p); e.reset(); e.noteOn (57);
    within ("osc 2 at UNISON, cents", cents (measureHz (run (e, 1.0, fs), fs, 220.0), 220.0), -4, 4);
    p.interval = 0.875f; e.setParams (p);
    within ("osc 2 at OCTAVE, cents", cents (measureHz (run (e, 1.0, fs), fs, 440.0), 440.0), -4, 4);
    p.interval = 1.0f; e.setParams (p); run (e, 0.2, fs);
    const double top = e.osc2Hz();
    p.interval = 0.0f; e.setParams (p); run (e, 0.2, fs);
    within ("interval range (spec 16 semitones)", 12.0 * std::log2 (top / e.osc2Hz()), 15.8, 16.2);

    p = plainSaw(); p.pitchWheel = 1.0f; e.setParams (p); e.reset(); e.noteOn (57); run (e, 0.2, fs);
    within ("pitch wheel up (spec +7 semitones)", 12.0 * std::log2 (e.osc1Hz() / 220.0), 6.9, 7.1);
    p.pitchWheel = 0.0f; p.tune = 1.0f; e.setParams (p); run (e, 0.2, fs);
    within ("tune max (spec +3 semitones)", 12.0 * std::log2 (e.osc1Hz() / 220.0), 2.9, 3.1);

    // settings sheet: bend range, velocity to filter (defaults leave the hardware as it is)
    p = plainSaw(); p.pitchWheel = 1.0f; p.bendRange = 12.0f; e.setParams (p); e.reset(); e.noteOn (57); run (e, 0.2, fs);
    within ("bend range 12, wheel up, semitones", 12.0 * std::log2 (e.osc1Hz() / 220.0), 11.9, 12.1);
    p = plainSaw(); p.kbdTrack = 0.0f; e.setParams (p); e.reset(); e.noteOn (57, 1.0f); run (e, 0.3, fs);
    const double loud = e.cutoffHz();
    p.velToFilter = 1.0f; e.setParams (p); e.reset(); e.noteOn (57, 0.0f); run (e, 0.3, fs);
    within ("velocity to filter at full, softest note, octaves down", std::log2 (loud / e.cutoffHz()), 3.9, 4.1);
}

static void testContour (double fs)
{
    std::printf ("\n-- contour generator @ %.0f Hz\n", fs);
    auto attackTime = [fs] (float setting)
    {
        Engine e; e.prepare (fs);
        Params p; p.attack = setting; p.sustain = true; e.setParams (p); e.reset(); e.noteOn (60);
        float s; int n = 0;
        while (e.contourVolts() < 4.79 && n < (int) (fs * 20)) { e.process (&s, 1); ++n; }
        return n / fs;
    };
    within ("attack minimum (spec 4 ms), seconds", attackTime (0.0f), 0.003, 0.006);
    within ("attack maximum (spec 6 s), seconds", attackTime (1.0f), 5.0, 7.0);

    auto decayTime = [fs] (float setting) // time until the VCA has closed
    {
        Engine e; e.prepare (fs);
        Params p; p.attack = 0.0f; p.decay = setting; p.sustain = true; e.setParams (p); e.reset(); e.noteOn (60);
        run (e, 0.1, fs);
        e.noteOff (60);
        float s; int n = 0;
        while (e.contourVolts() > 0.3 && n < (int) (fs * 40)) { e.process (&s, 1); ++n; }
        return n / fs;
    };
    within ("decay minimum (spec 10 ms), seconds", decayTime (0.0f), 0.005, 0.015);
    within ("decay maximum (spec 20 s), seconds", decayTime (1.0f), 12.0, 22.0);

    Engine e; e.prepare (fs);
    Params p; p.sustain = true; e.setParams (p); e.reset(); e.noteOn (60); run (e, 0.5, fs);
    within ("sustain level, key down, SUSTAIN in (spec 4.8 V)", e.contourVolts(), 4.75, 4.85);
    p.sustain = false; p.decay = 0.2f; e.setParams (p); e.reset(); e.noteOn (60); run (e, 3.0, fs);
    within ("SUSTAIN out: contour falls while key held, volts", e.contourVolts(), -0.6, 0.2);

    // Single trigger, low-note priority
    p = Params(); p.sustain = false; p.decay = 0.3f; e.setParams (p); e.reset();
    e.noteOn (60); run (e, 1.0, fs);
    const double before = e.contourVolts();
    e.noteOn (64); run (e, 0.01, fs);
    within ("legato does not retrigger", e.contourVolts() - before, -0.2, 0.01);
    within ("lowest key wins (kbd volts for C above low F)", e.keyboardVolts(), 1.58, 1.59);
    e.noteOn (48); run (e, 0.05, fs);
    within ("lower key takes over", e.keyboardVolts(), 0.58, 0.59);
}

static void testFilter (double fs)
{
    std::printf ("\n-- filter @ %.0f Hz\n", fs);
    Engine e; e.prepare (fs);
    Params p;
    p.osc1Level = p.osc2Level = p.noiseLevel = 0.0f;
    p.cutoff = 0.5f; p.emphasis = 1.0f; p.contourAmt = 0.0f; p.kbdTrack = 0.0f; p.vcaMode = 2; p.masterVolume = 1.0f;
    e.setParams (p); e.reset();
    auto buf = run (e, 2.0, fs);
    within ("regeneration frequency, cutoff centred (spec 740 Hz)", measureHz (buf, fs, 740.0), 690.0, 760.0);
    within ("self-oscillation level, volts peak", peak (buf) / Engine::kVoltsToFullScale, 0.5, 2.8);

    p.cutoff = 1.0f; e.setParams (p); run (e, 0.2, fs); const double hi = e.cutoffHz();
    p.cutoff = 0.0f; e.setParams (p); run (e, 0.2, fs); const double lo = e.cutoffHz();
    within ("cutoff control range (spec 11 octaves)", std::log2 (hi / lo), 10.3, 11.1);

    p.cutoff = 0.3f; p.contourAmt = 1.0f; p.sustain = true; e.setParams (p); e.reset(); run (e, 0.3, fs);
    const double rest = e.cutoffHz();
    e.noteOn (41); run (e, 0.3, fs);
    within ("contour amount range (spec 6.3 octaves)", std::log2 (e.cutoffHz() / rest), 6.2, 7.1);

    p.contourAmt = 0.0f; p.kbdTrack = 1.0f; p.cutoff = 0.4f; e.setParams (p); e.reset(); e.noteOn (41); run (e, 0.3, fs);
    const double f0 = e.cutoffHz();
    e.noteOff (41); e.noteOn (65); run (e, 0.3, fs);
    within ("keyboard tracking at max (spec 100%), octaves over 2", std::log2 (e.cutoffHz() / f0), 1.98, 2.02);

    // No emphasis: the filter must not ring on its own.
    p = Params(); p.osc1Level = p.osc2Level = 0.0f; p.emphasis = 0.6f; p.vcaMode = 2; p.masterVolume = 1.0f;
    e.setParams (p); e.reset();
    within ("stable below the oscillation threshold, dBFS", 20.0 * std::log10 (rms (run (e, 1.0, fs)) + 1e-12), -300, -70);
}

static void testModulation (double fs)
{
    std::printf ("\n-- modulation and glide @ %.0f Hz\n", fs);
    Engine e; e.prepare (fs);
    Params p; p.lfoRate = 0.0f; e.setParams (p); e.reset(); run (e, 0.1, fs);
    within ("modulation rate minimum (spec 0.3 Hz)", e.lfoHz(), 0.25, 0.35);
    p.lfoRate = 1.0f; e.setParams (p); run (e, 0.1, fs);
    within ("modulation rate maximum (spec 31 Hz)", e.lfoHz(), 30.0, 32.0);

    p = plainSaw(); p.oscMod = true; p.modWheel = 1.0f; p.lfoRate = 0.6f; e.setParams (p); e.reset(); e.noteOn (57); run (e, 0.2, fs);
    double lo = 1e9, hi = 0; float s;
    for (int i = 0; i < (int) fs; ++i) { e.process (&s, 1); lo = std::min (lo, e.osc1Hz()); hi = std::max (hi, e.osc1Hz()); }
    within ("osc modulation depth (spec 18 semitones)", 12.0 * std::log2 (hi / lo), 17.0, 18.5);

    p = plainSaw(); p.vcfMod = true; p.modWheel = 1.0f; p.lfoRate = 0.6f; p.cutoff = 0.5f; e.setParams (p); e.reset();
    lo = 1e9; hi = 0;
    for (int i = 0; i < (int) fs; ++i) { e.process (&s, 1); lo = std::min (lo, e.cutoffHz()); hi = std::max (hi, e.cutoffHz()); }
    within ("filter modulation depth (spec 4 octaves)", std::log2 (hi / lo), 3.8, 4.2);

    auto glideTime = [fs] (float setting)
    {
        Engine e; e.prepare (fs);
        Params p; p.glide = setting; e.setParams (p); e.reset();
        e.noteOn (41); run (e, 8.0 * setting + 0.2, fs);
        e.noteOff (41); e.noteOn (53);
        float s; int n = 0;
        while (e.keyboardVolts() < 0.9 && n < (int) (fs * 10)) { e.process (&s, 1); ++n; }
        return n / fs;
    };
    within ("glide minimum (spec 5 ms), seconds", glideTime (0.0f), 0.001, 0.006);
    within ("glide maximum (spec 2.3 s), seconds", glideTime (1.0f), 2.1, 2.5);
}

static void testLevels (double fs)
{
    std::printf ("\n-- levels and robustness @ %.0f Hz\n", fs);
    Engine e; e.prepare (fs);
    Params p = plainSaw(); p.osc1Level = 1.0f; e.setParams (p); e.reset(); e.noteOn (57);
    auto buf = run (e, 1.0, fs);
    const double vrms = rms (buf, buf.size() / 4) / Engine::kVoltsToFullScale;
    within ("osc 1 sawtooth at AUDIO OUT (spec -2 dBm), dBm", 20.0 * std::log10 (vrms / 0.7746), -5.0, 1.0);

    // Idle in contour mode is silent.
    p = Params(); e.setParams (p); e.reset(); e.noteOn (60); run (e, 0.2, fs); e.noteOff (60); run (e, 8.0, fs);
    within ("silent after the contour closes, dBFS", 20.0 * std::log10 (rms (run (e, 0.5, fs)) + 1e-12), -300, -90);

    // Every factory program, plus a sweep of random settings, stays finite and within full scale.
    int count = 0; const rogue::Preset* presets = rogue::factoryPresets (count);
    double worst = 0; bool finite = true;
    uint32_t seed = 12345;
    auto rnd = [&seed] { seed = seed * 1664525u + 1013904223u; return (float) ((seed >> 8) * (1.0 / 16777216.0)); };
    for (int i = 0; i < count + 60; ++i)
    {
        Params q;
        if (i < count) q = presets[i].params;
        else
        {
            q.tune = rnd(); q.glide = rnd() * 0.3f; q.pitchWheel = rnd() * 2 - 1; q.modWheel = rnd();
            q.lfoRate = rnd(); q.lfoShape = (int) (rnd() * 2.99f); q.oscMod = rnd() > 0.5f; q.vcfMod = rnd() > 0.5f; q.autoTrig = rnd() > 0.5f;
            q.octave = (int) (rnd() * 2.99f); q.waveform = (int) (rnd() * 1.99f); q.sync = (int) (rnd() * 2.99f); q.interval = rnd();
            q.attack = rnd() * 0.3f; q.decay = rnd() * 0.5f; q.sustain = rnd() > 0.5f; q.vcaMode = (int) (rnd() * 2.99f);
            q.cutoff = rnd(); q.emphasis = rnd(); q.contourAmt = rnd(); q.kbdTrack = rnd();
            q.osc1Level = rnd(); q.osc2Level = rnd(); q.noiseLevel = rnd(); q.masterVolume = 1.0f;
        }
        e.setParams (q); e.reset();
        e.noteOn (36 + (i * 7) % 60);
        auto b = run (e, 0.4, fs);
        e.noteOff (36 + (i * 7) % 60);
        auto c = run (e, 0.1, fs);
        for (float v : b) if (! std::isfinite (v)) finite = false;
        worst = std::max ({ worst, peak (b), peak (c) });
    }
    check (finite, "all outputs finite", finite ? 1 : 0, 1, 1);
    within ("worst-case peak over presets and random settings, FS", worst, 0.0, 0.95);
}

int main()
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        testTuning (fs);
        testContour (fs);
        testFilter (fs);
        testModulation (fs);
        testLevels (fs);
    }
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
