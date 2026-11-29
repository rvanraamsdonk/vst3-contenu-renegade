// Factory programs. The hardware has no memory; these are starting points.
// The "Rogue manual" group takes its names from the sound charts in the owner's manual (Part Two);
// the settings are programmed by ear for this engine, not copied from the charts.
#pragma once

#include "RogueEngine.h"

namespace rogue
{

struct Preset
{
    const char* name;
    Params params;
};

inline const Preset* factoryPresets (int& count)
{
    static Preset presets[32];
    static bool built = false;
    if (! built)
    {
        built = true;
        int i = 0;
        {
            Preset& p = presets[i++]; p.name = "Init Saw";
        }
        {
            Preset& p = presets[i++]; p.name = "Renegade Bass";
            Params& q = p.params;
            q.octave = 0; q.waveform = 0; q.interval = 0.128f;
            q.osc1Level = 0.55f; q.osc2Level = 0.55f;
            q.cutoff = 0.36f; q.emphasis = 0.45f; q.contourAmt = 0.55f; q.kbdTrack = 0.4f;
            q.attack = 0.0f; q.decay = 0.42f; q.sustain = false;
        }
        {
            Preset& p = presets[i++]; p.name = "Overdrive Fifth";
            Params& q = p.params;
            q.octave = 1; q.waveform = 0; q.interval = 0.5625f; // +7 semitones
            q.osc1Level = 1.0f; q.osc2Level = 1.0f;
            q.cutoff = 0.6f; q.emphasis = 0.3f; q.contourAmt = 0.35f; q.kbdTrack = 0.6f;
            q.attack = 0.0f; q.decay = 0.5f; q.sustain = true; q.glide = 0.25f;
        }
        {
            Preset& p = presets[i++]; p.name = "Sync Sweep Lead";
            Params& q = p.params;
            q.octave = 1; q.waveform = 0; q.sync = 2; q.interval = 0.2f;
            q.osc1Level = 0.0f; q.osc2Level = 0.6f;
            q.cutoff = 0.78f; q.emphasis = 0.1f; q.contourAmt = 0.6f; q.kbdTrack = 0.5f;
            q.attack = 0.02f; q.decay = 0.62f; q.sustain = false; q.vcaMode = 1;
            q.modWheel = 0.12f; q.oscMod = true; q.lfoRate = 0.66f;
        }
        {
            Preset& p = presets[i++]; p.name = "Square Hollow";
            Params& q = p.params;
            q.octave = 2; q.waveform = 1; q.interval = 0.125f;
            q.osc1Level = 0.5f; q.osc2Level = 0.0f;
            q.cutoff = 0.52f; q.emphasis = 0.2f; q.contourAmt = 0.3f; q.kbdTrack = 0.8f;
            q.attack = 0.25f; q.decay = 0.55f; q.sustain = true; q.glide = 0.3f;
            q.modWheel = 0.1f; q.oscMod = true; q.lfoRate = 0.68f;
        }
        {
            Preset& p = presets[i++]; p.name = "Resonant Zap";
            Params& q = p.params;
            q.octave = 1; q.waveform = 1; q.interval = 0.875f;
            q.osc1Level = 0.45f; q.osc2Level = 0.3f;
            q.cutoff = 0.3f; q.emphasis = 0.78f; q.contourAmt = 0.9f; q.kbdTrack = 0.5f;
            q.attack = 0.0f; q.decay = 0.35f; q.sustain = false;
        }
        {
            Preset& p = presets[i++]; p.name = "Sample+Hold Filter";
            Params& q = p.params;
            q.octave = 1; q.waveform = 0; q.interval = 0.13f;
            q.osc1Level = 0.5f; q.osc2Level = 0.5f;
            q.cutoff = 0.42f; q.emphasis = 0.7f; q.contourAmt = 0.2f; q.kbdTrack = 0.5f;
            q.attack = 0.0f; q.decay = 0.3f; q.sustain = false; q.autoTrig = true;
            q.lfoShape = 2; q.lfoRate = 0.78f; q.vcfMod = true; q.modWheel = 0.7f;
        }
        {
            Preset& p = presets[i++]; p.name = "Noise Wind";
            Params& q = p.params;
            q.osc1Level = 0.0f; q.osc2Level = 0.0f; q.noiseLevel = 0.3f;
            q.cutoff = 0.5f; q.emphasis = 0.74f; q.contourAmt = 0.0f; q.kbdTrack = 1.0f;
            q.attack = 0.55f; q.decay = 0.6f; q.sustain = true;
            q.lfoShape = 0; q.lfoRate = 0.2f; q.vcfMod = true; q.modWheel = 0.4f;
        }

        auto add = [&i] (const char* name) -> Params& { Preset& p = presets[i++]; p.name = name; return p.params; };
        const float unison = 0.125f, detuned = 0.13f, fifth = 0.5625f, octaveUp = 0.875f;

        // ---- names from the owner's manual sound charts
        {
            Params& q = add ("That Classic Sound");
            q.interval = detuned; q.osc1Level = 0.6f; q.osc2Level = 0.6f;
            q.cutoff = 0.4f; q.emphasis = 0.3f; q.contourAmt = 0.6f;
            q.decay = 0.5f; q.glide = 0.15f;
        }
        {
            Params& q = add ("Electric Guitar");
            q.interval = octaveUp; q.osc1Level = 0.9f; q.osc2Level = 0.8f;
            q.cutoff = 0.45f; q.emphasis = 0.35f; q.contourAmt = 0.5f; q.kbdTrack = 0.6f;
            q.decay = 0.55f; q.sustain = false;
        }
        {
            Params& q = add ("Electric Piano");
            q.octave = 2; q.waveform = 1; q.interval = octaveUp; q.osc1Level = 0.45f; q.osc2Level = 0.2f;
            q.cutoff = 0.38f; q.emphasis = 0.1f; q.contourAmt = 0.45f; q.kbdTrack = 0.7f;
            q.decay = 0.5f; q.sustain = false;
        }
        {
            Params& q = add ("Harpsichord");
            q.octave = 2; q.waveform = 1; q.interval = octaveUp; q.osc1Level = 0.2f; q.osc2Level = 0.5f;
            q.cutoff = 0.6f; q.emphasis = 0.25f; q.contourAmt = 0.4f; q.kbdTrack = 0.9f;
            q.decay = 0.42f; q.sustain = false;
        }
        {
            Params& q = add ("The Good Sound");
            q.interval = detuned; q.osc1Level = 0.5f; q.osc2Level = 0.5f;
            q.cutoff = 0.55f; q.emphasis = 0.2f; q.contourAmt = 0.45f;
            q.attack = 0.1f; q.decay = 0.55f;
            q.modWheel = 0.08f; q.oscMod = true; q.lfoRate = 0.66f;
        }
        {
            Params& q = add ("Bass I (Acoustic)");
            q.octave = 0; q.osc1Level = 0.5f; q.osc2Level = 0.0f;
            q.cutoff = 0.3f; q.emphasis = 0.1f; q.contourAmt = 0.4f;
            q.decay = 0.45f; q.sustain = false;
        }
        {
            Params& q = add ("Bass II (Powerbass)");
            q.octave = 0; q.interval = detuned; q.osc1Level = 0.9f; q.osc2Level = 0.9f;
            q.cutoff = 0.34f; q.emphasis = 0.35f; q.contourAmt = 0.6f; q.kbdTrack = 0.4f;
            q.decay = 0.45f;
        }
        {
            Params& q = add ("Bass III (Tuba)");
            q.octave = 0; q.osc1Level = 0.5f; q.osc2Level = 0.0f;
            q.cutoff = 0.28f; q.emphasis = 0.15f; q.contourAmt = 0.35f;
            q.attack = 0.22f; q.decay = 0.4f;
        }
        {
            Params& q = add ("Frankenfunk");
            q.octave = 0; q.waveform = 1; q.interval = octaveUp; q.osc1Level = 0.5f; q.osc2Level = 0.5f;
            q.cutoff = 0.25f; q.emphasis = 0.7f; q.contourAmt = 0.8f;
            q.decay = 0.38f; q.sustain = false;
        }
        {
            Params& q = add ("Tympani");
            q.octave = 0; q.waveform = 1; q.osc1Level = 0.5f; q.osc2Level = 0.0f; q.noiseLevel = 0.15f;
            q.cutoff = 0.2f; q.emphasis = 0.3f; q.contourAmt = 0.45f; q.kbdTrack = 0.3f;
            q.decay = 0.5f; q.sustain = false;
        }
        {
            Params& q = add ("Violin");
            q.octave = 2; q.osc1Level = 0.5f; q.osc2Level = 0.0f;
            q.cutoff = 0.55f; q.emphasis = 0.3f; q.contourAmt = 0.2f; q.kbdTrack = 0.8f;
            q.attack = 0.35f; q.decay = 0.4f; q.glide = 0.1f;
            q.modWheel = 0.1f; q.oscMod = true; q.lfoRate = 0.65f;
        }
        {
            Params& q = add ("Bassoon");
            q.waveform = 1; q.osc1Level = 0.0f; q.osc2Level = 0.5f; q.interval = unison;
            q.cutoff = 0.42f; q.emphasis = 0.35f; q.contourAmt = 0.2f;
            q.attack = 0.2f; q.decay = 0.35f;
        }
        {
            Params& q = add ("Flute");
            q.octave = 2; q.waveform = 1; q.osc1Level = 0.4f; q.osc2Level = 0.0f; q.noiseLevel = 0.04f;
            q.cutoff = 0.45f; q.emphasis = 0.15f; q.contourAmt = 0.25f; q.kbdTrack = 0.9f;
            q.attack = 0.3f; q.decay = 0.35f;
            q.modWheel = 0.06f; q.oscMod = true; q.lfoRate = 0.64f;
        }
        {
            Params& q = add ("Steel Drums");
            q.octave = 2; q.waveform = 1; q.interval = fifth; q.osc1Level = 0.5f; q.osc2Level = 0.4f;
            q.cutoff = 0.5f; q.emphasis = 0.3f; q.contourAmt = 0.4f; q.kbdTrack = 0.8f;
            q.decay = 0.42f; q.sustain = false;
        }
        {
            Params& q = add ("Warp Two");
            q.sync = 2; q.interval = 0.6f; q.osc1Level = 0.3f; q.osc2Level = 0.6f;
            q.cutoff = 0.7f; q.emphasis = 0.3f; q.contourAmt = 0.5f;
            q.attack = 0.45f; q.decay = 0.65f; q.sustain = false; q.glide = 0.4f;
            q.lfoShape = 1; q.lfoRate = 0.3f; q.oscMod = true; q.modWheel = 0.3f;
        }
        {
            Params& q = add ("Thunder");
            q.osc1Level = 0.0f; q.osc2Level = 0.0f; q.noiseLevel = 0.6f;
            q.cutoff = 0.15f; q.emphasis = 0.3f; q.contourAmt = 0.5f; q.kbdTrack = 0.0f;
            q.attack = 0.3f; q.decay = 0.75f; q.sustain = false;
            q.lfoShape = 2; q.lfoRate = 0.7f; q.vcfMod = true; q.modWheel = 0.6f;
        }

        // ---- more
        {
            Params& q = add ("Pedal Bass");
            q.octave = 0; q.interval = 0.132f; q.osc1Level = 0.8f; q.osc2Level = 0.8f;
            q.cutoff = 0.27f; q.emphasis = 0.2f; q.contourAmt = 0.45f; q.kbdTrack = 0.3f;
            q.attack = 0.05f; q.decay = 0.6f;
        }
        {
            Params& q = add ("Acid Squelch");
            q.osc1Level = 0.55f; q.osc2Level = 0.0f;
            q.cutoff = 0.3f; q.emphasis = 0.8f; q.contourAmt = 0.7f;
            q.decay = 0.36f; q.sustain = false; q.glide = 0.2f;
        }
        {
            Params& q = add ("Octave Lead");
            q.octave = 2; q.interval = octaveUp; q.osc1Level = 0.55f; q.osc2Level = 0.45f;
            q.cutoff = 0.62f; q.emphasis = 0.25f; q.contourAmt = 0.4f; q.kbdTrack = 0.7f;
            q.decay = 0.5f; q.glide = 0.2f;
            q.modWheel = 0.1f; q.oscMod = true; q.lfoRate = 0.66f;
        }
        {
            Params& q = add ("Pulse Lead");
            q.octave = 2; q.waveform = 1; q.interval = detuned; q.osc1Level = 0.35f; q.osc2Level = 0.55f;
            q.cutoff = 0.58f; q.emphasis = 0.4f; q.contourAmt = 0.45f; q.kbdTrack = 0.8f;
            q.decay = 0.5f; q.glide = 0.12f;
        }
        {
            Params& q = add ("Wobble Bass");
            q.octave = 0; q.interval = detuned; q.osc1Level = 0.7f; q.osc2Level = 0.7f;
            q.cutoff = 0.36f; q.emphasis = 0.5f; q.contourAmt = 0.2f;
            q.vcaMode = 1; q.lfoRate = 0.45f; q.vcfMod = true; q.modWheel = 0.7f;
        }
        {
            Params& q = add ("Sync Growl");
            q.sync = 1; q.interval = 0.7f; q.osc1Level = 0.8f; q.osc2Level = 0.9f;
            q.cutoff = 0.5f; q.emphasis = 0.3f; q.contourAmt = 0.55f;
            q.decay = 0.5f; q.glide = 0.1f;
        }
        {
            Params& q = add ("Seashore");
            q.osc1Level = 0.0f; q.osc2Level = 0.0f; q.noiseLevel = 0.5f;
            q.cutoff = 0.42f; q.emphasis = 0.2f; q.contourAmt = 0.0f; q.kbdTrack = 0.0f;
            q.attack = 0.6f; q.decay = 0.65f;
            q.lfoRate = 0.0f; q.vcfMod = true; q.modWheel = 0.8f;
        }
        {
            Params& q = add ("Siren (drones)");
            q.octave = 2; q.osc1Level = 0.5f; q.osc2Level = 0.0f;
            q.cutoff = 0.6f; q.emphasis = 0.3f; q.contourAmt = 0.0f;
            q.vcaMode = 2; q.lfoRate = 0.22f; q.oscMod = true; q.modWheel = 1.0f;
        }
    }
    count = 32;
    return presets;
}

// Menu heading for the group of programs that starts at `index`, or nullptr.
inline const char* presetGroupStartingAt (int index)
{
    return index == 0 ? "Starting points" : index == 8 ? "Rogue manual sound charts" : index == 24 ? "More" : nullptr;
}

} // namespace rogue
