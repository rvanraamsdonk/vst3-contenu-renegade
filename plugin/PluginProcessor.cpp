#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
using FloatParam = juce::AudioParameterFloat;
using Attr = juce::AudioParameterFloatAttributes;

std::unique_ptr<FloatParam> pot (const char* id, const char* name, float def,
                                 std::function<juce::String (float)> text = nullptr,
                                 float lo = 0.0f, float hi = 1.0f)
{
    Attr attr;
    if (text != nullptr)
        attr = attr.withStringFromValueFunction ([text] (float v, int) { return text (v); });
    else
        attr = attr.withStringFromValueFunction ([] (float v, int) { return juce::String (v * 10.0f, 1); });
    return std::make_unique<FloatParam> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi), def, attr);
}

juce::String seconds (double s)
{
    return s < 1.0 ? juce::String (s * 1000.0, s < 0.1 ? 1 : 0) + " ms" : juce::String (s, 2) + " s";
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout RenegadeProcessor::createLayout()
{
    using rogue::detail::audioTaper;
    const rogue::Params d;
    Layout l;

    l.add (pot (ids::tune, "Tune", d.tune, [] (float v) { return juce::String ((v - 0.5f) * 6.0f, 2) + " st"; }));
    l.add (pot (ids::glide, "Glide", d.glide, [] (float v) { return seconds (2.3 * (0.001 + audioTaper (v))); }));
    l.add (pot (ids::bend, "Pitch Wheel", 0.0f, [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }, -1.0f, 1.0f));
    l.add (pot (ids::mod, "Mod Wheel", d.modWheel));
    l.add (pot (ids::rate, "Mod Rate", d.lfoRate, [] (float v) { return juce::String (31.0 * 9.1 / (9.1 + 1000.0 * audioTaper (1.0 - v)), 2) + " Hz"; }));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ids::shape, 1 }, "Mod Shape", juce::StringArray { "Triangle", "Square", "Sample & Hold" }, d.lfoShape));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ids::oscMod, 1 }, "Osc Modulation", d.oscMod));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ids::vcfMod, 1 }, "VCF Modulation", d.vcfMod));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ids::autoTrig, 1 }, "Auto Trigger", d.autoTrig));

    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ids::octave, 1 }, "Octave", juce::StringArray { "32'", "16'", "8'" }, d.octave));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ids::waveform, 1 }, "Waveform", juce::StringArray { "Sawtooth", "Square / Pulse" }, d.waveform));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ids::sync, 1 }, "Sync Osc 2 to Osc 1", juce::StringArray { "Off", "On", "Contoured" }, d.sync));
    l.add (pot (ids::interval, "Osc 2 Interval", d.interval, [] (float v) { return juce::String (-2.0f + 16.0f * v, 2) + " st"; }));

    l.add (pot (ids::attack, "Attack", d.attack, [] (float v) { return seconds (0.54 * (0.0074 + 11.1 * audioTaper (v))); }));
    l.add (pot (ids::decay, "Decay", d.decay, [] (float v) { return seconds (2.9 * (0.0034 + 6.8 * audioTaper (v))); }));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ids::sustain, 1 }, "Sustain", d.sustain));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ids::vcaMode, 1 }, "VCA Mode", juce::StringArray { "Contour", "Keyed", "Bypass" }, d.vcaMode));

    l.add (pot (ids::cutoff, "Filter Cutoff", d.cutoff, [] (float v)
    {
        const double hz = rogue::Engine::kCutoffCentreHz * std::exp2 ((v - 0.5) * 11.0);
        return hz < 1000.0 ? juce::String (hz, 0) + " Hz" : juce::String (hz / 1000.0, 2) + " kHz";
    }));
    l.add (pot (ids::emphasis, "Filter Emphasis", d.emphasis));
    l.add (pot (ids::contourAmt, "Filter Contour Amount", d.contourAmt));
    l.add (pot (ids::kbdTrack, "Keyboard Track", d.kbdTrack, [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }));

    l.add (pot (ids::osc1, "Osc 1 Level", d.osc1Level));
    l.add (pot (ids::osc2, "Osc 2 Level", d.osc2Level));
    l.add (pot (ids::noise, "Noise Level", d.noiseLevel));
    l.add (pot (ids::volume, "Master Volume", d.masterVolume));

    // settings sheet: what the instrument does not have
    auto percent = [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; };
    l.add (pot (ids::velToLoudness, "Velocity to Loudness", d.velToLoudness, percent));
    l.add (pot (ids::velToFilter, "Velocity to Filter", d.velToFilter, percent));
    l.add (std::make_unique<FloatParam> (juce::ParameterID { ids::bendRange, 1 }, "Bend Range", juce::NormalisableRange<float> (0.0f, 24.0f, 1.0f), d.bendRange,
                                         juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " st"; })));
    l.add (pot (ids::drift, "Drift", d.drift, percent));
    return l;
}

RenegadeProcessor::RenegadeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "state", createLayout())
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    raw = { get (ids::tune), get (ids::glide), get (ids::bend), get (ids::mod), get (ids::rate), get (ids::shape),
            get (ids::oscMod), get (ids::vcfMod), get (ids::autoTrig), get (ids::octave), get (ids::waveform),
            get (ids::sync), get (ids::interval), get (ids::attack), get (ids::decay), get (ids::sustain),
            get (ids::vcaMode), get (ids::cutoff), get (ids::emphasis), get (ids::contourAmt), get (ids::kbdTrack),
            get (ids::osc1), get (ids::osc2), get (ids::noise), get (ids::volume),
            get (ids::velToLoudness), get (ids::velToFilter), get (ids::bendRange), get (ids::drift) };
}

rogue::Params RenegadeProcessor::readParams() const
{
    auto f = [] (const std::atomic<float>* p) { return p->load (std::memory_order_relaxed); };
    auto i = [&f] (const std::atomic<float>* p) { return juce::roundToInt (f (p)); };
    auto b = [&f] (const std::atomic<float>* p) { return f (p) > 0.5f; };
    rogue::Params p;
    p.tune = f (raw.tune); p.glide = f (raw.glide);
    p.pitchWheel = juce::jlimit (-1.0f, 1.0f, f (raw.bend) + midiBend.load (std::memory_order_relaxed));
    p.modWheel = juce::jlimit (0.0f, 1.0f, f (raw.mod) + midiMod.load (std::memory_order_relaxed));
    p.lfoRate = f (raw.rate); p.lfoShape = i (raw.shape);
    p.oscMod = b (raw.oscMod); p.vcfMod = b (raw.vcfMod); p.autoTrig = b (raw.autoTrig);
    p.octave = i (raw.octave); p.waveform = i (raw.waveform); p.sync = i (raw.sync); p.interval = f (raw.interval);
    p.attack = f (raw.attack); p.decay = f (raw.decay); p.sustain = b (raw.sustain); p.vcaMode = i (raw.vcaMode);
    p.cutoff = f (raw.cutoff); p.emphasis = f (raw.emphasis); p.contourAmt = f (raw.contourAmt); p.kbdTrack = f (raw.kbdTrack);
    p.osc1Level = f (raw.osc1); p.osc2Level = f (raw.osc2); p.noiseLevel = f (raw.noise); p.masterVolume = f (raw.volume);
    p.velToLoudness = f (raw.velToLoudness); p.velToFilter = f (raw.velToFilter); p.bendRange = f (raw.bendRange); p.drift = f (raw.drift);
    return p;
}

void RenegadeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate);
    mono.assign ((size_t) juce::jmax (16, samplesPerBlock), 0.0f);
    keyboardState.reset();
}

bool RenegadeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void RenegadeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if ((int) mono.size() < numSamples)
        mono.resize ((size_t) numSamples);

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    auto render = [this] (int from, int to)
    {
        if (to > from)
        {
            engine.setParams (readParams());
            engine.process (mono.data() + from, to - from);
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, numSamples, meta.samplePosition);
        render (pos, at);
        pos = at;
        const auto m = meta.getMessage();
        if (m.isNoteOn())                         engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())                   engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel())                midiBend.store ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isController() && m.getControllerNumber() == 1)
                                                  midiMod.store ((float) m.getControllerValue() / 127.0f);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    render (pos, numSamples);
    contourLevel.store ((float) juce::jlimit (0.0, 1.0, engine.contourVolts() / 4.8));

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, mono.data(), numSamples);
}

int RenegadeProcessor::getNumPrograms()
{
    int n = 0; rogue::factoryPresets (n); return n;
}

const juce::String RenegadeProcessor::getProgramName (int index)
{
    int n = 0; const auto* presets = rogue::factoryPresets (n);
    return juce::isPositiveAndBelow (index, n) ? juce::String (presets[index].name) : juce::String();
}

void RenegadeProcessor::setCurrentProgram (int index)
{
    int n = 0; const auto* presets = rogue::factoryPresets (n);
    if (! juce::isPositiveAndBelow (index, n))
        return;
    currentProgram = index;
    currentUserPreset.clear();
    const rogue::Params& p = presets[index].params;

    auto set = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };
    set (ids::tune, p.tune); set (ids::glide, p.glide); set (ids::bend, 0.0f); set (ids::mod, p.modWheel);
    set (ids::rate, p.lfoRate); set (ids::shape, (float) p.lfoShape);
    set (ids::oscMod, p.oscMod ? 1.0f : 0.0f); set (ids::vcfMod, p.vcfMod ? 1.0f : 0.0f); set (ids::autoTrig, p.autoTrig ? 1.0f : 0.0f);
    set (ids::octave, (float) p.octave); set (ids::waveform, (float) p.waveform); set (ids::sync, (float) p.sync); set (ids::interval, p.interval);
    set (ids::attack, p.attack); set (ids::decay, p.decay); set (ids::sustain, p.sustain ? 1.0f : 0.0f); set (ids::vcaMode, (float) p.vcaMode);
    set (ids::cutoff, p.cutoff); set (ids::emphasis, p.emphasis); set (ids::contourAmt, p.contourAmt); set (ids::kbdTrack, p.kbdTrack);
    set (ids::osc1, p.osc1Level); set (ids::osc2, p.osc2Level); set (ids::noise, p.noiseLevel); set (ids::volume, p.masterVolume);
    set (ids::velToLoudness, p.velToLoudness); set (ids::velToFilter, p.velToFilter);
}

void RenegadeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    state.setProperty ("showKeyboard", showKeyboard.load(), nullptr);
    state.setProperty ("userPreset", currentUserPreset, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void RenegadeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            currentProgram = state.getProperty ("program", 0);
            editorWidth.store (juce::jlimit (660, 2200, (int) state.getProperty ("editorWidth", 1100)));
            showKeyboard.store ((bool) state.getProperty ("showKeyboard", false));
            currentUserPreset = state.getProperty ("userPreset", juce::String()).toString();
            apvts.replaceState (state);
        }
    }
}

//==============================================================================
juce::File RenegadeProcessor::userPresetFolder()
{
    const auto appData = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
    const auto folder = appData.getChildFile ("Contenu").getChildFile ("Renegade").getChildFile ("Presets");

    // Before 1.0 the product was called Scoundrel: bring its user presets over once.
    const auto old = appData.getChildFile ("Scoundrel").getChildFile ("Presets");
    if (! folder.isDirectory() && old.isDirectory() && folder.createDirectory())
        for (const auto& f : old.findChildFiles (juce::File::findFiles, false, "*.scoundrel"))
            f.copyFileTo (folder.getChildFile (f.getFileNameWithoutExtension() + ".renegade"));
    return folder;
}

juce::StringArray RenegadeProcessor::userPresetNames()
{
    juce::StringArray names;
    for (const auto& file : userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.renegade"))
        names.add (file.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

bool RenegadeProcessor::saveUserPreset (const juce::String& name)
{
    const auto safe = juce::File::createLegalFileName (name.trim());
    if (safe.isEmpty() || ! userPresetFolder().createDirectory())
        return false;

    juce::XmlElement xml ("RenegadePreset");
    xml.setAttribute ("name", safe);
    for (auto* p : getParameters())
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (param->paramID != ids::bend && ! ids::isInstrumentSetting (param->paramID))
                xml.setAttribute (param->paramID, (double) param->getValue());

    if (! xml.writeTo (userPresetFolder().getChildFile (safe + ".renegade")))
        return false;
    currentUserPreset = safe;
    return true;
}

bool RenegadeProcessor::loadUserPreset (const juce::String& name)
{
    const auto xml = juce::parseXML (userPresetFolder().getChildFile (name + ".renegade"));
    if (xml == nullptr || ! xml->hasTagName ("RenegadePreset"))
        return false;

    for (auto* p : getParameters())
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (param->paramID != ids::bend && ! ids::isInstrumentSetting (param->paramID))
                param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (float) xml->getDoubleAttribute (param->paramID, param->getDefaultValue())));
    currentUserPreset = name;
    return true;
}

bool RenegadeProcessor::deleteUserPreset (const juce::String& name)
{
    if (currentUserPreset == name)
        currentUserPreset.clear();
    return userPresetFolder().getChildFile (name + ".renegade").deleteFile();
}

juce::AudioProcessorEditor* RenegadeProcessor::createEditor() { return new RenegadeEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RenegadeProcessor(); }
