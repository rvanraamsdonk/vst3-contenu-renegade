// Renders the plugin editor to a PNG without a host.
// usage: ui_snapshot <out.png> [scene] [scale]   scenes: default, keys, settings, about, story, or a program number (with keys)
#include "../plugin/PluginEditor.h"
#include "contenu/ui/Theme.h"

std::unique_ptr<juce::Component> createRenegadeStoryPanel();

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String out = argc > 1 ? argv[1] : "ui.png";
    const juce::String scene = argc > 2 ? argv[2] : "default";
    const float scale = argc > 3 ? juce::String (argv[3]).getFloatValue() : 2.0f;

    RenegadeProcessor processor;
    processor.setCurrentProgram (scene.containsOnly ("0123456789") ? scene.getIntValue() : 0);
    processor.showKeyboard.store (scene != "default");

    static juce::SharedResourcePointer<RenegadeFonts> keepFonts;
    static contenu::brand::LookAndFeel look;
    std::unique_ptr<juce::Component> editor;
    if (scene == "about")
    {
        editor = contenu::brand::createAboutPanel ({ "Renegade", "A monophonic synthesizer after a 1981 two-oscillator classic",
                                                     juce::String ("Version ") + JucePlugin_VersionString, contenu::colours::dots::renegade },
                                                   [] {}, [] {});
        editor->setLookAndFeel (&look);
    }
    else if (scene == "story")
        editor = createRenegadeStoryPanel();
    else
        editor.reset (processor.createEditor());

    if (scene == "settings") // open the settings sheet and the cog's light, as a click on the cog does
    {
        std::function<juce::Component* (juce::Component&)> find = [&find] (juce::Component& c) -> juce::Component*
        {
            if (c.getComponentID() == "settings") return &c;
            for (auto* child : c.getChildren()) if (auto* f = find (*child)) return f;
            return nullptr;
        };
        if (auto* sheet = find (*editor)) { sheet->setVisible (true); sheet->toFront (false); }
    }

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
    juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (out);
    file.deleteFile();
    juce::FileOutputStream stream (file);
    juce::PNGImageFormat png;
    const bool ok = stream.openedOk() && png.writeImageToStream (image, stream);
    std::printf ("%s %s\n", ok ? "wrote" : "FAILED", file.getFullPathName().toRawUTF8());
    if (editor != nullptr) editor->setLookAndFeel (nullptr);
    return ok ? 0 : 1;
}
