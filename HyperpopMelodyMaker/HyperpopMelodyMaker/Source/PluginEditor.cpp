#include "PluginEditor.h"

static const juce::Colour kBg    (0xff120a1f);
static const juce::Colour kPink  (0xffff3df2);
static const juce::Colour kCyan  (0xff3dfff0);

void HyperpopEditor::addCombo (juce::ComboBox& box, const char* id, const juce::String& label, const juce::StringArray& items)
{
    box.addItemList (items, 1);
    auto row = std::make_unique<Row>();
    row->label.setText (label, juce::dontSendNotification);
    row->label.setColour (juce::Label::textColourId, kCyan);
    row->control = &box;
    addAndMakeVisible (row->label);
    addAndMakeVisible (box);
    comboAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, box));
    rows.push_back (std::move (row));
}

void HyperpopEditor::addSlider (juce::Slider& s, const char* id, const juce::String& label)
{
    s.setSliderStyle (juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);
    s.setColour (juce::Slider::thumbColourId, kPink);
    s.setColour (juce::Slider::trackColourId, kPink.withAlpha (0.6f));
    auto row = std::make_unique<Row>();
    row->label.setText (label, juce::dontSendNotification);
    row->label.setColour (juce::Label::textColourId, kCyan);
    row->control = &s;
    addAndMakeVisible (row->label);
    addAndMakeVisible (s);
    sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, s));
    rows.push_back (std::move (row));
}

HyperpopEditor::HyperpopEditor (HyperpopProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    juce::StringArray styleNames, rootNames, scaleNames;
    for (auto& s : hp::styles()) styleNames.add (s.name);
    for (auto* n : hp::kNoteNames) rootNames.add (n);
    for (auto& s : hp::scales()) scaleNames.add (s.name);

    addCombo (style, "style", "Estilo", styleNames);
    addCombo (root, "root", "Tonica", rootNames);
    addCombo (scale, "scale", "Escala", scaleNames);
    addSlider (octave, "octave", "Octava");
    addSlider (bars, "bars", "Compases");
    addSlider (density, "density", "Densidad %");
    addSlider (glitch, "glitch", "Glitch / stutters %");
    addSlider (jumps, "jumps", "Saltos de octava %");
    addSlider (variation, "variation", "Variacion %");
    addSlider (seed, "seed", "Semilla");

    addAndMakeVisible (doubleOct);
    doubleOct.setColour (juce::ToggleButton::textColourId, kCyan);
    buttonAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "double", doubleOct);

    generate.setColour (juce::TextButton::buttonColourId, kPink);
    generate.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
    generate.onClick = [this] { proc.newSeed(); };
    addAndMakeVisible (generate);

    dragMidi.setButtonText ("ARRASTRA EL MIDI AL PIANO ROLL");
    dragMidi.setColour (juce::TextButton::buttonColourId, kCyan);
    dragMidi.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
    dragMidi.makeFile = [this] { return proc.exportMidiFile(); };
    addAndMakeVisible (dragMidi);

    setSize (460, 470);
}

void HyperpopEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kPink);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText ("HYPERPOP MELODY MAKER", getLocalBounds().removeFromTop (44), juce::Justification::centred);
}

void HyperpopEditor::resized()
{
    auto area = getLocalBounds().reduced (14);
    area.removeFromTop (36);
    for (auto& r : rows)
    {
        auto line = area.removeFromTop (28);
        r->label.setBounds (line.removeFromLeft (150));
        r->control->setBounds (line.reduced (0, 2));
        area.removeFromTop (3);
    }
    doubleOct.setBounds (area.removeFromTop (28));
    area.removeFromTop (6);
    generate.setBounds (area.removeFromTop (34));
    area.removeFromTop (8);
    dragMidi.setBounds (area.removeFromTop (34));
}
