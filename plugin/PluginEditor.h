#pragma once

#include "PluginProcessor.h"
#include "contenu/ui/Brand.h"
#include "contenu/ui/Standalone.h"

// The house typefaces (Inter, Inter Display, JetBrains Mono), shared by every open editor.
struct RenegadeFonts
{
    RenegadeFonts();
    juce::Typeface::Ptr sans, sansBold, display, mono, title;
};

// Draws the knobs, slide pots, preset box and menus.
class PanelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PanelLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 14; }

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown, int buttonX, int buttonY,
                       int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

private:
    juce::SharedResourcePointer<RenegadeFonts> fonts;
};

// Two- or three-position toggle switch.
class LeverSwitch : public juce::Component
{
public:
    LeverSwitch (juce::RangedAudioParameter& param, int numPositions);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    std::function<void()> onChange;

private:
    void pick (const juce::MouseEvent&);
    juce::RangedAudioParameter& parameter;
    int positions, current = 0;
    juce::ParameterAttachment attachment;
};

// Pitch / modulation wheel. `extra` adds what arrives over MIDI so the wheel follows it.
class WheelControl : public juce::Component
{
public:
    WheelControl (juce::RangedAudioParameter& param, bool springsBack, std::function<float()> extra);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh();
    std::function<void()> onChange;

private:
    float shown() const;
    juce::RangedAudioParameter& parameter;
    bool spring;
    std::function<float()> extraValue;
    float value = 0.0f, dragStart = 0.0f, lastShown = -100.0f;
    juce::ParameterAttachment attachment;
};

class RenegadeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RenegadeEditor (RenegadeProcessor&);
    ~RenegadeEditor() override;
    void resized() override;

    static constexpr int baseWidth = 1100, barHeight = 40, panelHeight = 296, keysHeight = 96;

private:
    class Panel;
    void timerCallback() override;
    int baseHeight() const;
    void applyLayout();
    void promptSavePreset();
    void showMenu (juce::Component& target);
    bool sizeFits (int percent) const;

    RenegadeProcessor& processor;
    PanelLookAndFeel lookAndFeel;
    struct DarkTheme { DarkTheme(); } darkTheme;   // the Contenu kit in its dark palette, before its look is built
    contenu::brand::LookAndFeel brandLook;         // menus and dialogs, as in every Contenu product
    std::unique_ptr<Panel> panel;
    contenu::standalone::Window appWindow;         // the standalone app's title bar; nothing in a host

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RenegadeEditor)
};
