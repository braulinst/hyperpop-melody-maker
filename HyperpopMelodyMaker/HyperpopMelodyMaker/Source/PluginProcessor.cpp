#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* kIds[] = { "style", "root", "scale", "octave", "bars", "density",
                              "glitch", "jumps", "variation", "double", "seed" };

juce::AudioProcessorValueTreeState::ParameterLayout HyperpopProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    StringArray styleNames, rootNames, scaleNames;
    for (auto& s : hp::styles()) styleNames.add (s.name);
    for (auto* n : hp::kNoteNames) rootNames.add (n);
    for (auto& s : hp::scales()) scaleNames.add (s.name);

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "style", 1 }, "Estilo", styleNames, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "root", 1 }, "Tonica", rootNames, 9));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Escala", scaleNames, 0));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Octava", 3, 7, 5));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "bars", 1 }, "Compases", 1, 16, 4));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "density", 1 }, "Densidad", NormalisableRange<float> (20.f, 100.f, 1.f), 70.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "glitch", 1 }, "Glitch / stutters", NormalisableRange<float> (0.f, 100.f, 1.f), 30.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "jumps", 1 }, "Saltos de octava", NormalisableRange<float> (0.f, 100.f, 1.f), 20.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "variation", 1 }, "Variacion", NormalisableRange<float> (0.f, 100.f, 1.f), 30.f));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "double", 1 }, "Duplicar octava", false));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "seed", 1 }, "Semilla", 1, 9999, 42));
    return { p.begin(), p.end() };
}

HyperpopProcessor::HyperpopProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (auto* id : kIds) apvts.addParameterListener (id, this);
    regenerate();
}

HyperpopProcessor::~HyperpopProcessor()
{
    cancelPendingUpdate();
    for (auto* id : kIds) apvts.removeParameterListener (id, this);
}

bool HyperpopProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

hp::Params HyperpopProcessor::currentParams() const
{
    hp::Params p;
    p.style = (int) get ("style");
    p.root = (int) get ("root");
    p.scale = (int) get ("scale");
    p.octave = (int) get ("octave");
    p.bars = (int) get ("bars");
    p.density = get ("density") / 100.0;
    p.glitch = get ("glitch") / 100.0;
    p.jumps = get ("jumps") / 100.0;
    p.variation = get ("variation") / 100.0;
    p.doubleOctave = get ("double") > 0.5f;
    p.seed = (int) get ("seed");
    return p;
}

void HyperpopProcessor::regenerate()
{
    const auto p = currentParams();
    auto notes = hp::generate (p);
    const juce::SpinLock::ScopedLockType sl (lock);
    pattern = std::move (notes);
    patternLenQ = p.bars * 4.0;
    needsAllNotesOff = true;
}

void HyperpopProcessor::newSeed()
{
    if (auto* par = apvts.getParameter ("seed"))
        par->setValueNotifyingHost (par->convertTo0to1 ((float) (1 + juce::Random::getSystemRandom().nextInt (9999))));
}

void HyperpopProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    audio.clear();
    midi.clear();

    juce::Optional<juce::AudioPlayHead::PositionInfo> pos;
    if (auto* ph = getPlayHead()) pos = ph->getPosition();

    const bool playing = pos.hasValue() && pos->getIsPlaying();
    if (! playing)
    {
        if (wasPlaying) midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        wasPlaying = false;
        lastPpqEnd = -1.0;
        return;
    }

    auto ppqOpt = pos->getPpqPosition();
    auto bpmOpt = pos->getBpm();
    if (! ppqOpt.hasValue() || ! bpmOpt.hasValue() || getSampleRate() <= 0.0) return;

    const int n = audio.getNumSamples();
    const double ppqStart = *ppqOpt;
    const double ppqPerSample = *bpmOpt / 60.0 / getSampleRate();
    const double ppqEnd = ppqStart + n * ppqPerSample;

    const juce::SpinLock::ScopedTryLockType sl (lock);
    if (! sl.isLocked()) return;

    // salto de posicion (loop, click en la linea de tiempo) o patron regenerado
    if (needsAllNotesOff || (lastPpqEnd >= 0.0 && std::abs (ppqStart - lastPpqEnd) > 0.05))
    {
        midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        needsAllNotesOff = false;
    }
    wasPlaying = true;
    lastPpqEnd = ppqEnd;

    if (patternLenQ <= 0.0) return;
    const double loopBase = std::floor (ppqStart / patternLenQ) * patternLenQ;

    auto toSample = [&] (double ppq) { return juce::jlimit (0, n - 1, (int) ((ppq - ppqStart) / ppqPerSample)); };

    for (const auto& note : pattern)
        for (int k = -1; k <= 1; ++k)
        {
            const double s = loopBase + k * patternLenQ + note.start;
            const double e = s + note.length;
            if (e >= ppqStart && e < ppqEnd)
                midi.addEvent (juce::MidiMessage::noteOff (1, note.pitch), toSample (e));
        }

    for (const auto& note : pattern)
        for (int k = -1; k <= 1; ++k)
        {
            const double s = loopBase + k * patternLenQ + note.start;
            if (s >= ppqStart && s < ppqEnd)
                midi.addEvent (juce::MidiMessage::noteOn (1, note.pitch, (juce::uint8) note.vel), toSample (s));
        }
}

juce::File HyperpopProcessor::exportMidiFile()
{
    std::vector<hp::Note> copy;
    double lenQ;
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        copy = pattern;
        lenQ = patternLenQ;
    }

    const int tpq = 960;
    juce::MidiMessageSequence seq;
    for (const auto& n : copy)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, n.pitch, (juce::uint8) n.vel), n.start * tpq);
        seq.addEvent (juce::MidiMessage::noteOff (1, n.pitch), (n.start + n.length) * tpq);
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), lenQ * tpq);
    seq.updateMatchedPairs();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (seq);

    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Hyperpop Melody.mid");
    f.deleteFile();
    if (auto os = f.createOutputStream()) mf.writeTo (*os);
    return f;
}

void HyperpopProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void HyperpopProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            regenerate();
        }
}

juce::AudioProcessorEditor* HyperpopProcessor::createEditor() { return new HyperpopEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HyperpopProcessor(); }
