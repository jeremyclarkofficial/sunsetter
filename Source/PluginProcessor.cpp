#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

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

    loadPresets();
}

// presets.csv: first row = "Preset" then parameter IDs (or DAW names, e.g. "L Pre-Delay").
// Each further row is one preset. Empty cells use the plugin's default value.
// Type cells take a name (Room, Plate, Hall, Lush, Shimmer) or a number 0-4.
void SunsetterProcessor::loadPresets()
{
    const auto text = juce::String::fromUTF8 (BinaryData::presets_csv, BinaryData::presets_csvSize);
    auto lines = juce::StringArray::fromLines (text);
    lines.removeEmptyStrings();
    if (lines.isEmpty()) return;

    auto splitRow = [] (const juce::String& line)
    {
        juce::StringArray cells;
        cells.addTokens (line, ",", "\"");
        for (auto& c : cells) c = c.trim().unquoted().trim();
        return cells;
    };

    // map each header cell to a parameter ID
    const auto header = splitRow (lines[0]);
    std::vector<juce::String> columnIDs;
    for (int i = 0; i < header.size(); ++i)
    {
        juce::String match;
        for (auto* p : getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                if (header[i].equalsIgnoreCase (rp->getParameterID()) || header[i].equalsIgnoreCase (rp->getName (64)))
                    match = rp->getParameterID();
        columnIDs.push_back (match);
    }

    for (int row = 1; row < lines.size(); ++row)
    {
        const auto cells = splitRow (lines[row]);
        if (cells.isEmpty() || cells[0].isEmpty()) continue;
        Preset preset { cells[0], {} };
        for (int i = 1; i < cells.size() && i < (int) columnIDs.size(); ++i)
            if (columnIDs[(size_t) i].isNotEmpty() && cells[i].isNotEmpty())
                preset.values[columnIDs[(size_t) i]] = cells[i];
        presets.push_back (preset);
    }
}

const juce::String SunsetterProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) presets.size())) return presets[(size_t) index].name;
    return index == 0 ? "Default" : juce::String();
}

void SunsetterProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentPreset = index;
    const auto& preset = presets[(size_t) index];

    for (auto* p : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (rp == nullptr) continue;

        float norm = rp->getDefaultValue();
        auto it = preset.values.find (rp->getParameterID());
        if (it != preset.values.end())
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (rp))
            {
                int idx = choice->choices.indexOf (it->second, true);
                if (idx < 0) idx = it->second.getIntValue();
                norm = rp->convertTo0to1 ((float) juce::jlimit (0, choice->choices.size() - 1, idx));
            }
            else
            {
                const auto range = rp->getNormalisableRange();
                norm = rp->convertTo0to1 (range.snapToLegalValue (it->second.getFloatValue()));
            }
        }
        rp->setValueNotifyingHost (norm);
    }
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
