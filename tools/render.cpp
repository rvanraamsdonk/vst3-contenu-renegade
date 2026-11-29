// Renders short demo phrases of the factory programs to WAV files.
// usage: render <output-dir>
#include "../dsp/Presets.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

using rogue::Engine;
using rogue::Params;

struct Note { double start, length; int key; };

static void writeWav (const std::string& path, const std::vector<float>& x, int fs)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) { std::printf ("cannot write %s\n", path.c_str()); return; }
    const uint32_t dataBytes = (uint32_t) x.size() * 2;
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (1); u32 ((uint32_t) fs); u32 ((uint32_t) fs * 2); u16 (2); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);
    for (float v : x)
    {
        const int s = (int) std::lrint (std::clamp (v, -1.0f, 1.0f) * 32767.0f);
        u16 ((uint16_t) (int16_t) s);
    }
    std::fclose (f);
}

// Plays a phrase; `automate` may move controls over time (t in seconds).
template <typename Fn>
static std::vector<float> play (Params p, const std::vector<Note>& notes, double seconds, int fs, Fn automate)
{
    Engine e; e.prepare (fs); e.setParams (p); e.reset();
    std::vector<float> out ((size_t) (seconds * fs));
    const int block = 32;
    for (size_t pos = 0; pos < out.size(); pos += block)
    {
        const double t0 = (double) pos / fs, t1 = (double) (pos + block) / fs;
        for (const auto& n : notes)
        {
            if (n.start >= t0 && n.start < t1) e.noteOn (n.key);
            const double off = n.start + n.length;
            if (off >= t0 && off < t1) e.noteOff (n.key);
        }
        automate (p, t0);
        e.setParams (p);
        e.process (out.data() + pos, (int) std::min<size_t> (block, out.size() - pos));
    }
    return out;
}

static std::vector<Note> riff (const std::vector<int>& keys, double step, double gateFraction, double start = 0.1)
{
    std::vector<Note> n;
    for (size_t i = 0; i < keys.size(); ++i)
        if (keys[i] > 0) n.push_back ({ start + (double) i * step, step * gateFraction, keys[i] });
    return n;
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    const int fs = 48000;
    int count = 0; const rogue::Preset* presets = rogue::factoryPresets (count);
    auto none = [] (Params&, double) {};
    auto save = [&] (const char* name, const std::vector<float>& x) { writeWav (dir + "/" + name + ".wav", x, fs); std::printf ("wrote %s.wav (%.1f s)\n", name, x.size() / (double) fs); };

    const auto t0 = std::chrono::steady_clock::now();
    double rendered = 0;

    // 1. Bass line
    {
        auto x = play (presets[1].params, riff ({ 41, 41, 53, 41, 44, 41, 51, 53, 41, 41, 53, 41, 48, 46, 44, 39 }, 0.2, 0.7), 4.0, fs, none);
        save ("01-bass-line", x); rendered += 4.0;
    }
    // 2. Two oscillators a fifth apart with the mixer overdriven, glide
    {
        auto x = play (presets[2].params, riff ({ 45, 0, 52, 0, 57, 0, 55, 52, 50, 0, 45, 0 }, 0.33, 1.6), 5.0, fs, none);
        save ("02-overdrive-fifth", x); rendered += 5.0;
    }
    // 3. Contoured sync lead
    {
        auto x = play (presets[3].params, riff ({ 57, 60, 64, 69, 67, 64, 60, 62, 57, 0 }, 0.4, 0.9), 5.0, fs, none);
        save ("03-sync-sweep-lead", x); rendered += 5.0;
    }
    // 4. Filter sweep by hand: cutoff from closed to open at high emphasis
    {
        Params p = presets[0].params; p.emphasis = 0.72f; p.contourAmt = 0.0f; p.osc1Level = 0.5f; p.osc2Level = 0.5f; p.interval = 0.13f; p.octave = 0;
        auto x = play (p, { { 0.1, 6.5, 45 } }, 7.0, fs, [] (Params& q, double t) { q.cutoff = (float) (0.15 + 0.7 * std::min (1.0, t / 6.0)); });
        save ("04-filter-sweep", x); rendered += 7.0;
    }
    // 5. Emphasis from zero to self-oscillation, then the filter alone as a sine source
    {
        Params p = presets[0].params; p.cutoff = 0.5f; p.contourAmt = 0.0f; p.kbdTrack = 1.0f; p.osc1Level = 0.45f; p.osc2Level = 0.0f;
        auto x = play (p, riff ({ 41, 48, 53, 60, 53, 48, 41, 48, 53, 60, 65, 60 }, 0.5, 0.95), 6.5, fs,
                       [] (Params& q, double t) { q.emphasis = (float) std::min (1.0, t / 4.0); if (t > 4.0) q.osc1Level = 0.0f; });
        save ("05-emphasis-to-self-oscillation", x); rendered += 6.5;
    }
    // 6. Sample & hold on the filter with auto trigger (no keys held after the first)
    {
        auto x = play (presets[6].params, { { 0.1, 0.3, 48 } }, 5.0, fs, none);
        save ("06-sample-hold-auto-trigger", x); rendered += 5.0;
    }
    // 7. Square wave with vibrato and glide
    {
        auto x = play (presets[4].params, riff ({ 60, 0, 64, 0, 67, 0, 72, 0, 0, 67, 0, 0 }, 0.4, 1.9), 5.5, fs, none);
        save ("07-square-vibrato", x); rendered += 5.5;
    }
    // 8. Resonant zap and noise
    {
        auto x = play (presets[5].params, riff ({ 53, 53, 60, 53, 65, 53, 60, 48 }, 0.3, 0.6), 3.0, fs, none);
        save ("08-resonant-zap", x); rendered += 3.0;
        auto y = play (presets[7].params, { { 0.1, 4.0, 60 } }, 6.0, fs, none);
        save ("09-noise-wind", y); rendered += 6.0;
    }

    const double elapsed = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    std::printf ("rendered %.1f s of audio in %.2f s (%.1fx real time, %.1f%% of one core)\n", rendered, elapsed, rendered / elapsed, 100.0 * elapsed / rendered);
    return 0;
}
