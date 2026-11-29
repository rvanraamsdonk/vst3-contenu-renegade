#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "../dsp/Presets.h"

namespace ids
{
    inline constexpr const char* tune = "tune";
    inline constexpr const char* glide = "glide";
    inline constexpr const char* bend = "bend";
    inline constexpr const char* mod = "mod";
    inline constexpr const char* rate = "rate";
    inline constexpr const char* shape = "shape";
    inline constexpr const char* oscMod = "oscMod";
    inline constexpr const char* vcfMod = "vcfMod";
    inline constexpr const char* autoTrig = "autoTrig";
    inline constexpr const char* octave = "octave";
    inline constexpr const char* waveform = "waveform";
    inline constexpr const char* sync = "sync";
    inline constexpr const char* interval = "interval";
    inline constexpr const char* attack = "attack";
    inline constexpr const char* decay = "decay";
    inline constexpr const char* sustain = "sustain";
    inline constexpr const char* vcaMode = "vcaMode";
    inline constexpr const char* cutoff = "cutoff";
    inline constexpr const char* emphasis = "emphasis";
    inline constexpr const char* contourAmt = "contourAmt";
    inline constexpr const char* kbdTrack = "kbdTrack";
    inline constexpr const char* osc1 = "osc1";
    inline constexpr const char* osc2 = "osc2";
    inline constexpr const char* noise = "noise";
    inline constexpr const char* volume = "volume";
    // settings sheet (not on the panel)
    inline constexpr const char* velToLoudness = "velToLoudness";
    inline constexpr const char* velToFilter = "velToFilter";
    inline constexpr const char* bendRange = "bendRange";
    inline constexpr const char* drift = "drift";
    // instrument settings: saved with the project, not in presets
    inline bool isInstrumentSetting (const juce::String& id) { return id == bendRange || id == drift; }
}

class RenegadeProcessor : public juce::AudioProcessor
{
public:
    RenegadeProcessor();
    ~RenegadeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Renegade"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Your own presets: one small file each in the user's application data folder.
    static juce::File userPresetFolder();
    static juce::StringArray userPresetNames();
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);
    juce::String currentUserPreset; // empty while a factory program is selected

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // For the editor's wheels and lamp
    std::atomic<float> midiBend { 0.0f }, midiMod { 0.0f }, contourLevel { 0.0f };
    std::atomic<int> editorWidth { 1100 };
    std::atomic<bool> showKeyboard { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    rogue::Params readParams() const;

    rogue::Engine engine;
    std::vector<float> mono;
    int currentProgram = 0;

    struct Raw
    {
        std::atomic<float>* tune, *glide, *bend, *mod, *rate, *shape, *oscMod, *vcfMod, *autoTrig,
            *octave, *waveform, *sync, *interval, *attack, *decay, *sustain, *vcaMode,
            *cutoff, *emphasis, *contourAmt, *kbdTrack, *osc1, *osc2, *noise, *volume,
            *velToLoudness, *velToFilter, *bendRange, *drift;
    } raw {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RenegadeProcessor)
};
