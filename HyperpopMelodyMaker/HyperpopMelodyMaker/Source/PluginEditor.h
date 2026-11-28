#pragma once
#include "PluginProcessor.h"

class HyperpopEditor : public juce::AudioProcessorEditor
{
public:
    explicit HyperpopEditor (HyperpopProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct DragButton : juce::TextButton
    {
        std::function<juce::File()> makeFile;
        bool dragging = false;
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (! dragging && makeFile && e.getDistanceFromDragStart() > 6)
            {
                dragging = true;
                auto f = makeFile();
                if (f.existsAsFile())
                    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
            }
        }
        void mouseUp (const juce::MouseEvent& e) override { dragging = false; juce::TextButton::mouseUp (e); }
    };

    struct Row { juce::Label label; juce::Component* control; };

    HyperpopProcessor& proc;

    juce::ComboBox style, root, scale;
    juce::Slider octave, bars, density, glitch, jumps, variation, seed;
    juce::ToggleButton doubleOct { "Duplicar octava arriba (supersaw)" };
    juce::TextButton generate { "GENERAR (nueva semilla)" };
    DragButton dragMidi;

    std::vector<std::unique_ptr<Row>> rows;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAtt;

    void addCombo (juce::ComboBox&, const char* id, const juce::String& label, const juce::StringArray& items);
    void addSlider (juce::Slider&, const char* id, const juce::String& label);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HyperpopEditor)
};
