#include "PluginProcessor.h"
#include "PluginEditor.h"

ParamCollector SunsetterProcessor::collect (SunsetterDSP& d)
{
    ParamCollector c;
    d.buildUserInterface (&c);
    return c;
}

static juce::String formatValue (float v, const std::string& unit)
{
    if (unit == "ms") return juce::String (juce::roundToInt (v)) + " ms";
    if (unit == "%")  return juce::String (juce::roundToInt (v)) + "%";
    if (unit == "dB") return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
    return juce::String (v, 2) + (unit.empty() ? "" : " " + juce::String (unit));
}

juce::AudioProcessorValueTreeState::ParameterLayout SunsetterProcessor::makeLayout (const ParamCollector& c)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& p : c.params)
    {
        const juce::ParameterID pid { p.id, 1 };
        if (! p.menu.empty())
        {
            juce::StringArray items;
            for (auto& m : p.menu) items.add (m);
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, p.name, items, (int) p.init));
        }
        else
        {
            const auto unit = p.unit;
            auto attrs = juce::AudioParameterFloatAttributes()
                             .withLabel (unit)
                             .withStringFromValueFunction ([unit] (float v, int) { return formatValue (v, unit); })
                             .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue(); });
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                pid, p.name, juce::NormalisableRange<float> (p.min, p.max, p.step), p.init, attrs));
        }
    }
    return layout;
}

SunsetterProcessor::SunsetterProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      fDSP (std::make_unique<SunsetterDSP>()),
      collector (collect (*fDSP)),
      state (*this, nullptr, "Sunsetter", makeLayout (collector))
{
    for (const auto& p : collector.params)
        links.push_back ({ state.getRawParameterValue (p.id), p.zone });
}

bool SunsetterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    return out == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void SunsetterProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fDSP->init ((int) sampleRate);
    scratchIn.setSize (2, juce::jmax (1, samplesPerBlock));
    scratchOut.setSize (2, juce::jmax (1, samplesPerBlock));
}

void SunsetterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto& l : links)
        *l.zone = (FAUSTFLOAT) l.source->load();

    const int numIn = getTotalNumInputChannels();
    const int total = buffer.getNumSamples();
    const int chunk = scratchIn.getNumSamples();

    for (int start = 0; start < total; start += chunk)
    {
        const int n = juce::jmin (chunk, total - start);
        // copy input aside (mono input feeds both channels) so Faust never reads what it just wrote
        for (int ch = 0; ch < 2; ++ch)
            scratchIn.copyFrom (ch, 0, buffer, juce::jmin (ch, numIn - 1), start, n);

        float* ins[2]  = { scratchIn.getWritePointer (0),  scratchIn.getWritePointer (1) };
        float* outs[2] = { scratchOut.getWritePointer (0), scratchOut.getWritePointer (1) };
        fDSP->compute (n, ins, outs);

        for (int ch = 0; ch < juce::jmin (2, buffer.getNumChannels()); ++ch)
            buffer.copyFrom (ch, start, scratchOut, ch, 0, n);
    }
}

juce::AudioProcessorEditor* SunsetterProcessor::createEditor() { return new SunsetterEditor (*this); }

void SunsetterProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void SunsetterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SunsetterProcessor(); }
