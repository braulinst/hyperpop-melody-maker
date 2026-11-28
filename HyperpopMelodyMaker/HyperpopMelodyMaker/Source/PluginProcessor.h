#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "MelodyGenerator.h"

class HyperpopProcessor : public juce::AudioProcessor,
                          private juce::AudioProcessorValueTreeState::Listener,
                          private juce::AsyncUpdater
{
public:
    HyperpopProcessor();
    ~HyperpopProcessor() override;

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Hyperpop Melody Maker"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Genera un .mid temporal con el patron actual (para arrastrarlo al Piano Roll)
    juce::File exportMidiFile();
    void newSeed();

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { regenerate(); }
    void regenerate();
    hp::Params currentParams() const;
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::SpinLock lock;
    std::vector<hp::Note> pattern;
    double patternLenQ = 16.0;
    bool needsAllNotesOff = false;
    bool wasPlaying = false;
    double lastPpqEnd = -1.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HyperpopProcessor)
};
