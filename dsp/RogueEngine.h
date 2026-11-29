// Circuit-level model of the Rogue (model 342A) monophonic synthesizer.
// Plain C++17, no framework dependencies. Component references (R129, C24...)
// are from the service schematic; see docs/circuit-notes.md.
#pragma once

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <vector>

namespace rogue
{

struct Params
{
    // Controllers
    float tune = 0.5f;        // 0..1  -> -3..+3 semitones
    float glide = 0.0f;       // 0..1  -> 5 ms .. 2.3 s
    float pitchWheel = 0.0f;  // -1..1 -> -7..+7 semitones
    float modWheel = 0.0f;    // 0..1
    // Modulation
    float lfoRate = 0.55f;    // 0..1  -> 0.3..31 Hz
    int lfoShape = 0;         // 0 triangle, 1 square, 2 sample & hold
    bool oscMod = false;
    bool vcfMod = false;
    bool autoTrig = false;
    // Oscillators
    int octave = 1;           // 0 = 32', 1 = 16', 2 = 8'
    int waveform = 0;         // 0 sawtooth, 1 square (osc 1) / pulse (osc 2)
    int sync = 0;             // 0 off, 1 on, 2 contoured
    float interval = 0.125f;  // 0..1  -> -2..+14 semitones (unison at 0.125)
    // Contour generator
    float attack = 0.0f;      // 0..1  -> 4 ms .. 6 s
    float decay = 0.45f;      // 0..1  -> 10 ms .. 20 s
    bool sustain = true;
    int vcaMode = 0;          // 0 contour, 1 keyed, 2 bypass
    // Filter
    float cutoff = 0.5f;
    float emphasis = 0.0f;
    float contourAmt = 0.4f;
    float kbdTrack = 0.5f;
    // Mixer
    float osc1Level = 0.5f;
    float osc2Level = 0.5f;
    float noiseLevel = 0.0f;
    // Output
    float masterVolume = 0.9f;
    // Additions (not on the instrument; defaults leave it as the hardware)
    float bendRange = 7.0f;   // semitones each way at full pitch wheel
    float drift = 1.0f / 3.0f; // 0..1 -> oscillator wander up to about 3 cents (1/3: about a cent, the hardware)
    float velToLoudness = 0.0f; // 0..1: how much softer a soft note plays
    float velToFilter = 0.0f;   // 0..1: how much lower the cutoff for a soft note, up to 4 octaves
};

namespace detail
{
constexpr double kPi = 3.14159265358979323846;

inline double clampd (double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Audio (log) taper pot: 10% of the track at half rotation.
inline double audioTaper (double p)
{
    p = clampd (p, 0.0, 1.0);
    return (std::exp (p * 4.394449154672439) - 1.0) / 80.0; // 81^p
}

// tanh, accurate to ~1e-6 over the range the ladder uses.
inline double fastTanh (double x)
{
    if (x > 4.97) return 0.9999;
    if (x < -4.97) return -0.9999;
    const double x2 = x * x;
    return x * (135135.0 + x2 * (17325.0 + x2 * (378.0 + x2)))
             / (135135.0 + x2 * (62370.0 + x2 * (3150.0 + x2 * 28.0)));
}

inline double softplus (double v, double s)
{
    const double z = v / s;
    if (z > 30.0) return v;
    if (z < -30.0) return 0.0;
    return s * std::log1p (std::exp (z));
}

// Op-amp output stage running into the rails (4558 on +/-12 V).
inline double opampClip (double v)
{
    constexpr double lim = 10.6, knee = 0.5;
    const double a = std::fabs (v);
    if (a <= lim - knee) return v;
    if (a >= lim + knee) return v < 0 ? -lim : lim;
    const double d = a - (lim - knee);
    const double y = a - d * d / (4.0 * knee);
    return v < 0 ? -y : y;
}

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    double uniform() { return (next() >> 8) * (1.0 / 16777216.0); }          // 0..1
    double bipolar() { return uniform() * 2.0 - 1.0; }
    double gaussish() { return (uniform() + uniform() + uniform() - 1.5) * 2.0; } // sd ~1
};

struct OnePole // y += (x - y) * a
{
    double a = 1.0, z = 0.0;
    void setCutoff (double hz, double fs) { a = 1.0 - std::exp (-2.0 * kPi * hz / fs); }
    void setTime (double seconds, double fs) { a = 1.0 - std::exp (-1.0 / (std::max (1e-6, seconds) * fs)); }
    double lp (double x) { z += (x - z) * a; return z; }
    double hp (double x) { z += (x - z) * a; return x - z; }
};

// Kaiser-windowed sinc decimator.
class Decimator
{
public:
    void prepare (int factor)
    {
        os = factor;
        const int n = 32 * factor;
        taps.assign ((size_t) n, 0.0);
        const double fc = 0.46 / factor; // cycles per oversampled sample
        const double beta = 8.0;
        double sum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double m = i - (n - 1) * 0.5;
            const double sinc = (std::fabs (m) < 1e-9) ? 2.0 * fc : std::sin (2.0 * kPi * fc * m) / (kPi * m);
            const double r = 2.0 * i / (n - 1) - 1.0;
            const double w = bessel0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / bessel0 (beta);
            taps[(size_t) i] = sinc * w;
            sum += taps[(size_t) i];
        }
        for (auto& t : taps) t /= sum;
        buf.assign ((size_t) n * 2, 0.0);
        pos = 0;
    }
    void push (double x)
    {
        const size_t n = taps.size();
        buf[pos] = x;
        buf[pos + n] = x;
        pos = (pos + 1) % n;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0); pos = 0; }
    double read() const
    {
        const size_t n = taps.size();
        const double* b = buf.data() + pos;
        double acc = 0.0;
        for (size_t i = 0; i < n; ++i) acc += b[i] * taps[i];
        return acc;
    }
private:
    static double bessel0 (double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
        return sum;
    }
    int os = 1;
    std::vector<double> taps, buf;
    size_t pos = 0;
};
} // namespace detail

// Transistor ladder: four differential stages with tanh transconductors, states
// normalised to 2*Vt. Trapezoidal integration, solved with Newton's method so the
// feedback path has no unit delay.
struct Ladder
{
    double u[4] = { 0, 0, 0, 0 }, S[4] = { 0, 0, 0, 0 }, fbLp = 0;

    void reset() { for (auto& v : u) v = 0.0; for (auto& v : S) v = 0.0; fbLp = 0.0; }

    // x: differential input / 2Vt, g: tan(pi*fc/fs), k: loop gain, fbHpA: feedback coupling-cap coefficient
    double process (double x, double g, double k, double fbHpA)
    {
        using detail::fastTanh;
        double v[4] = { u[0], u[1], u[2], u[3] };
        for (int it = 0; it < 4; ++it)
        {
            const double u0 = x - k * (v[3] - fbLp);
            const double t0 = fastTanh (u0);
            double t[4], d[4], F[4];
            for (int i = 0; i < 4; ++i) { t[i] = fastTanh (v[i]); d[i] = 1.0 - t[i] * t[i]; }
            const double dIn = 1.0 - t0 * t0;
            F[0] = v[0] - S[0] - g * (t0 - t[0]);
            for (int i = 1; i < 4; ++i) F[i] = v[i] - S[i] - g * (t[i - 1] - t[i]);

            double p = 0.0, q = 1.0;
            double pp[4] = { 0, 0, 0, 0 }, qq[4] = { 1, 0, 0, 0 };
            for (int i = 1; i < 4; ++i)
            {
                const double a = 1.0 + g * d[i], b = g * d[i - 1];
                p = (-F[i] + b * p) / a;
                q = b * q / a;
                pp[i] = p; qq[i] = q;
            }
            const double a1 = 1.0 + g * d[0], c = g * k * dIn;
            const double delta1 = (-F[0] - c * pp[3]) / (a1 + c * qq[3]);
            double err = 0.0;
            for (int i = 0; i < 4; ++i)
            {
                const double dv = pp[i] + qq[i] * delta1;
                v[i] += dv;
                err += std::fabs (dv);
            }
            if (err < 1e-9) break;
        }
        const double u0 = x - k * (v[3] - fbLp);
        double prev = fastTanh (u0);
        for (int i = 0; i < 4; ++i)
        {
            const double ti = fastTanh (v[i]);
            S[i] = v[i] + g * (prev - ti);
            u[i] = v[i];
            prev = ti;
        }
        fbLp += (u[3] - fbLp) * fbHpA;
        return u[3];
    }
};

class Engine
{
public:
    // Output scaling: volts at the AUDIO OUT jack -> digital full scale.
    static constexpr double kVoltsToFullScale = 0.6;
    static constexpr int kLowestKey = 41; // low F of the 32-note keyboard
    // Small-signal cutoff with the slider centred. Chosen so that the filter regenerates
    // at the manual's 740 Hz at full emphasis, where saturation pulls the pitch down.
    static constexpr double kCutoffCentreHz = 783.0;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        os = sampleRate < 70000.0 ? 4 : (sampleRate < 140000.0 ? 2 : 1);
        fsOs = fs * os;
        decim.prepare (os);
        setupNoiseFilter();
        mixHp.setCutoff (1.5, fsOs);       // C26 into the summing node
        ladderInHp.setCutoff (3.7, fsOs);  // C27 / R124
        outHp.setCutoff (16.0, fs);        // C36 / R149
        keyedRc.setTime (0.00055, fs);     // R114 || R115 with C25
        paramSmooth = 1.0 - std::exp (-1.0 / (0.004 * fs));
        reset();
    }

    void reset()
    {
        sm = target;
        decim.clear();
        p1 = 0.13; p2 = 0.57;
        bl1 = bl2 = 0.0;
        ladder.reset();
        mixHp.z = ladderInHp.z = outHp.z = 0.0;
        keyedRc.z = 0.0;
        nz1 = nz2 = 0.0;
        env = 0.0; envStage = EnvDecay;
        gate = false;
        keys.reset(); heldCount = 0;
        keyCv = targetCv = 0.0;
        lfoPhase = 0.0; shValue = 1.0 / 1.5;
        drift1 = drift2 = 0.0;
    }

    void setParams (const Params& p) { target = p; }
    const Params& getParams() const { return target; }

    void noteOn (int note, float vel = 1.0f)
    {
        note = std::clamp (note, 0, 127);
        velocity = std::clamp ((double) vel, 0.0, 1.0);
        if (! keys.test ((size_t) note)) { keys.set ((size_t) note); ++heldCount; }
        updateKeyCv();
    }
    void noteOff (int note)
    {
        note = std::clamp (note, 0, 127);
        if (keys.test ((size_t) note)) { keys.reset ((size_t) note); --heldCount; }
        updateKeyCv();
    }
    void allNotesOff() { keys.reset(); heldCount = 0; }

    // Probes (tests, UI meters)
    double contourVolts() const { return env; }
    double lfoHz() const { return lfoFreq; }
    double keyboardVolts() const { return keyCv; }
    double cutoffHz() const { return lastCutoff; }
    double osc1Hz() const { return lastF1; }
    double osc2Hz() const { return lastF2; }
    int oversampling() const { return os; }

    void process (float* out, int numSamples)
    {
        using namespace detail;
        for (int n = 0; n < numSamples; ++n)
        {
            smoothParams();

            // ---- Modulation oscillator (U5A): triangle rises while the square is high.
            lfoFreq = 31.0 * 9.1 / (9.1 + 1000.0 * audioTaper (1.0 - sm.lfoRate));
            lfoPhase += lfoFreq / fs;
            bool lfoEdge = false;
            if (lfoPhase >= 1.0) { lfoPhase -= 1.0; lfoEdge = true; }
            const bool lfoHigh = lfoPhase < 0.5;
            if (lfoEdge) // sample & hold strobe (C11, Q4)
                shValue = clampd (1.0 + 0.75 * rng.gaussish(), -0.5, 2.5) / 1.5;
            double lfo;
            if (target.lfoShape == 0)      lfo = 1.0 - 4.0 * std::fabs (lfoPhase - 0.5);
            else if (target.lfoShape == 1) lfo = lfoHigh ? 1.0 : -1.0;
            else                           lfo = shValue;
            const double mod = lfo * sm.modWheel;

            // ---- Trigger and contour generator (U12A, U13, C24)
            const bool newGate = target.autoTrig ? lfoHigh : (heldCount > 0);
            if (newGate && ! gate) envStage = EnvAttack;
            if (! newGate && gate) envStage = EnvDecay;
            gate = newGate;
            tickEnvelope();

            // ---- Keyboard voltage with glide (R13, C3)
            {
                const double tau = 0.001 + 1.0 * audioTaper (sm.glide);
                keyCv += (targetCv - keyCv) * (1.0 - std::exp (-1.0 / (tau * fs)));
            }

            // ---- VCA control current (Q15 into the 3080)
            double vcaSrc, vcaR;
            const double keyed = keyedRc.lp ((target.vcaMode == 2 || gate) ? 5.45 : 0.0);
            if (target.vcaMode == 0) { vcaSrc = env;   vcaR = 17.1; }
            else                     { vcaSrc = keyed; vcaR = 17.45; }
            const double iAbc = softplus (vcaSrc - 0.58, 0.04) / vcaR; // mA

            // ---- Oscillator pitches
            updateDrift();
            const double contour01 = env / 4.8;
            const double octave = (double) (target.octave - 1) * 12.0;
            double semis = keyCv * 12.0 + octave + (sm.tune - 0.5) * 6.0 + sm.pitchWheel * (double) target.bendRange;
            if (target.oscMod) semis += mod * 9.0;
            double semis2;
            if (target.sync == 1)      semis2 = 6.0 + (sm.interval - 0.5) * 48.0;
            else                       semis2 = -2.0 + 16.0 * sm.interval;
            if (target.sync == 2)      semis2 += contour01 * sm.contourAmt * 48.0;
            const double f1 = std::min (20000.0, 87.30705785825097 * std::exp2 ((semis + drift1 * 0.01) / 12.0));
            const double f2 = std::min (20000.0, 87.30705785825097 * std::exp2 ((semis + semis2 + drift2 * 0.01) / 12.0));
            lastF1 = f1; lastF2 = f2;
            const double d1 = f1 / fsOs, d2 = f2 / fsOs;

            // ---- Filter cutoff (exponential converter U7C/D)
            double oct = (sm.cutoff - 0.5) * 11.0 + contour01 * sm.contourAmt * 6.3 + sm.kbdTrack * keyCv
                         - (double) target.velToFilter * (1.0 - velocity) * 4.0;
            if (target.vcfMod) oct += mod * 2.0;
            const double fc = clampd (kCutoffCentreHz * std::exp2 (oct), 4.0, 0.32 * fsOs);
            lastCutoff = fc;
            const double g = std::tan (kPi * fc / fsOs);

            // ---- Emphasis: R129 as a rheostat into R128
            const double rEmph = 50.0 * audioTaper (1.0 - sm.emphasis);       // kOhm
            const double kFb = 7.5 / (1.0 + rEmph);
            const double fbHpA = 1.0 - std::exp (-2.0 * kPi * (15.9 / (1.0 + rEmph)) / fsOs); // C29

            // ---- Mixer gains (10k sliders into R117/R119/R121, R123 feedback)
            auto sliderGain = [] (double x, double rIn) { return 300.0 * x / (rIn + 10.0 * x * (1.0 - x)); };
            const double g1 = sliderGain (sm.osc1Level, 100.0);
            const double g2 = sliderGain (sm.osc2Level, 100.0);
            const double gN = sliderGain (sm.noiseLevel, 51.0);

            const bool square = target.waveform == 1;
            const bool sync = target.sync != 0;

            double vcaOut = 0.0;
            for (int k = 0; k < os; ++k)
            {
                // -- Oscillators (falling ramp 12 V -> 0 V, reset by Q7 / Q6)
                double c1Prev = 0, c1Cur = 0, c2Prev = 0, c2Cur = 0;
                const double w1 = 0.5, w2 = 0.17;
                auto level = [] (double ph, double w, bool sq) -> double
                {
                    if (! sq) return 6.0 - 12.0 * ph;
                    return ph < w ? 10.9 * (1.0 - w) : -10.9 * w;
                };
                auto blep = [] (double h, double x, double& prev, double& cur)
                {
                    prev += h * x * x * 0.5;
                    cur -= h * (1.0 - x) * (1.0 - x) * 0.5;
                };

                const double p1Old = p1;
                p1 += d1;
                bool wrapped1 = false; double x1 = 0.0;
                if (p1 >= 1.0)
                {
                    p1 -= 1.0; wrapped1 = true; x1 = p1 / d1;
                    blep (square ? 10.9 : 12.0, x1, c1Prev, c1Cur);
                }
                else if (square && p1Old < w1 && p1 >= w1)
                    blep (-10.9, (p1 - w1) / d1, c1Prev, c1Cur);

                const double p2Old = p2;
                if (sync && wrapped1)
                {
                    double pr = p2Old + d2 * (1.0 - x1); // phase at the instant of the sync pulse
                    if (pr >= 1.0)
                    {
                        pr -= 1.0;
                        blep (square ? 10.9 : 12.0, std::min (1.0, pr / d2 + x1), c2Prev, c2Cur);
                    }
                    else if (square && p2Old < w2 && pr >= w2)
                        blep (-10.9, std::min (1.0, (pr - w2) / d2 + x1), c2Prev, c2Cur);
                    const double before = level (pr, w2, square);
                    blep (level (0.0, w2, square) - before, x1, c2Prev, c2Cur);
                    p2 = x1 * d2;
                }
                else
                {
                    p2 += d2;
                    if (p2 >= 1.0)
                    {
                        p2 -= 1.0;
                        blep (square ? 10.9 : 12.0, p2 / d2, c2Prev, c2Cur);
                    }
                    else if (square && p2Old < w2 && p2 >= w2)
                        blep (-10.9, (p2 - w2) / d2, c2Prev, c2Cur);
                }

                const double o1 = bl1 + c1Prev; bl1 = level (p1, w1, square) + c1Cur;
                const double o2 = bl2 + c2Prev; bl2 = level (p2, w2, square) + c2Cur;

                // -- Noise: 5837 binary sequence through the pinking network into U4A
                const double white = (rng.next() & 0x80000000u) ? noiseAmp : -noiseAmp;
                const double nz = nb0 * white + nz1;
                nz1 = nb1 * white - na1 * nz + nz2;
                nz2 = nb2 * white - na2 * nz;

                // -- Mixer U4B: gain of 3 per oscillator, clips into the rails
                double mix = -(g1 * o1 + g2 * o2 + gN * nz);
                mix = opampClip (mixHp.hp (mix));

                // -- Transistor ladder (Q9-Q14, U14), normalised to 2*Vt
                const double xin = ladderInHp.hp (mix) * (1.0 / 431.0) / twoVt + 2e-5 * rng.bipolar();
                const double u4 = ladder.process (xin, g, kFb, fbHpA);

                // -- VCA (3080) into the 10k volume pot
                vcaOut = 10.0 * iAbc * fastTanh (u4);
                decim.push (vcaOut);
            }

            const double y = os > 1 ? decim.read() : vcaOut;
            velGain += (1.0 - (double) target.velToLoudness * (1.0 - velocity) - velGain) * 0.002;
            const double vol = audioTaper (sm.masterVolume) * velGain;
            out[n] = (float) (outHp.hp (y) * vol * kVoltsToFullScale);
        }
    }

private:
    enum { EnvAttack, EnvSustain, EnvDecay };
    static constexpr double twoVt = 0.0517;

    void updateKeyCv()
    {
        // Resistor-string keyboard: the lowest held key wins; C3 holds the last voltage.
        for (int i = 0; i < 128; ++i)
            if (keys.test ((size_t) i)) { targetCv = (i - kLowestKey) / 12.0; return; }
    }

    void smoothParams()
    {
        const double a = paramSmooth;
        auto s = [a] (float& z, float t) { z += (float) ((t - z) * a); };
        s (sm.tune, target.tune);           s (sm.glide, target.glide);
        s (sm.pitchWheel, target.pitchWheel); s (sm.modWheel, target.modWheel);
        s (sm.lfoRate, target.lfoRate);     s (sm.interval, target.interval);
        s (sm.attack, target.attack);       s (sm.decay, target.decay);
        s (sm.cutoff, target.cutoff);       s (sm.emphasis, target.emphasis);
        s (sm.contourAmt, target.contourAmt); s (sm.kbdTrack, target.kbdTrack);
        s (sm.osc1Level, target.osc1Level); s (sm.osc2Level, target.osc2Level);
        s (sm.noiseLevel, target.noiseLevel); s (sm.masterVolume, target.masterVolume);
    }

    void tickEnvelope()
    {
        using namespace detail;
        switch (envStage)
        {
            case EnvAttack:
            {
                // C24 charges towards the comparator's +11.5 V; the attack ends at 4.8 V.
                const double tau = 0.0074 + 11.1 * audioTaper (sm.attack);
                env += (11.5 - env) * (1.0 - std::exp (-1.0 / (tau * fs)));
                if (env >= 4.8)
                {
                    env = 4.8;
                    envStage = (target.sustain && gate) ? EnvSustain : EnvDecay;
                }
                break;
            }
            case EnvSustain:
                env = 4.8;
                if (! target.sustain) envStage = EnvDecay;
                break;
            default:
            {
                const double tau = 0.0034 + 6.8 * audioTaper (sm.decay);
                env += (-0.5 - env) * (1.0 - std::exp (-1.0 / (tau * fs)));
                break;
            }
        }
    }

    void updateDrift()
    {
        // Slow wander of the exponential converters, about a cent each way.
        const double a = 1.0 / (4.0 * fs);
        const double sd = 3.9 * (double) target.drift * std::sqrt (2.0 * a);
        drift1 += -drift1 * a + sd * rng.gaussish();
        drift2 += -drift2 * a + sd * rng.gaussish();
    }

    void setupNoiseFilter()
    {
        using namespace detail;
        // H(s) = 1 / (1 + R29 * Y(s)), Y = 1/R30 + sC8/(1+sR31C8) + sC9/(1+sR32C9)
        const double R = 10e3, g0 = 1.0 / 100e3, C8 = 0.033e-6, C9 = 0.12e-6;
        const double t1 = 220.0 * C8, t2 = 3.3e3 * C9;
        // numerator (1+s t1)(1+s t2), denominator coefficients in s
        const double n0 = 1.0, n1 = t1 + t2, n2 = t1 * t2;
        const double k0 = 1.0 + R * g0;
        const double d0 = k0, d1 = k0 * (t1 + t2) + R * C8 + R * C9, d2 = k0 * t1 * t2 + R * C8 * t2 + R * C9 * t1;
        const double c = 2.0 * fsOs;
        const double A0 = d0 + d1 * c + d2 * c * c;
        nb0 = (n0 + n1 * c + n2 * c * c) / A0;
        nb1 = (2.0 * n0 - 2.0 * n2 * c * c) / A0;
        nb2 = (n0 - n1 * c + n2 * c * c) / A0;
        na1 = (2.0 * d0 - 2.0 * d2 * c * c) / A0;
        na2 = (d0 - d1 * c + d2 * c * c) / A0;
        // Calibrate the source so U4A puts out about 2.5 V rms (schematic: +5 V / -7 V peaks).
        double z1 = 0, z2 = 0, energy = 0;
        for (int i = 0; i < (int) fsOs; ++i)
        {
            const double x = i == 0 ? 1.0 : 0.0;
            const double y = nb0 * x + z1;
            z1 = nb1 * x - na1 * y + z2;
            z2 = nb2 * x - na2 * y;
            energy += y * y;
        }
        noiseAmp = 2.5 / std::sqrt (energy);
    }

    double fs = 48000.0, fsOs = 192000.0;
    int os = 4;
    Params target, sm;
    double paramSmooth = 1.0;

    detail::Rng rng;
    detail::Decimator decim;
    detail::OnePole mixHp, ladderInHp, outHp, keyedRc;

    // oscillators
    double p1 = 0, p2 = 0, bl1 = 0, bl2 = 0;
    double drift1 = 0, drift2 = 0, velocity = 1.0, velGain = 1.0;
    double lastF1 = 0, lastF2 = 0;
    // noise
    double nb0 = 1, nb1 = 0, nb2 = 0, na1 = 0, na2 = 0, nz1 = 0, nz2 = 0, noiseAmp = 1;
    Ladder ladder;
    double lastCutoff = 740.0;
    // contour
    double env = 0.0; int envStage = EnvDecay; bool gate = false;
    // keyboard
    std::bitset<128> keys; int heldCount = 0;
    double keyCv = 0.0, targetCv = 0.0;
    // modulation oscillator
    double lfoPhase = 0.0, lfoFreq = 3.0, shValue = 0.0;
};

} // namespace rogue
