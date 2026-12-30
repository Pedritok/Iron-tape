#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < NUM; ++i)
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { info[i].id, 1 }, info[i].id,
            juce::NormalisableRange<float> (info[i].lo, info[i].hi, (i == SPEED || (i >= NON && i <= TON)) ? 1.0f : 0.0f), info[i].def));
    return l;
}

IronProcessor::IronProcessor()
    : AudioProcessor (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo())
                                       .withOutput ("Out", juce::AudioChannelSet::stereo())),
      state (*this, nullptr, "IRON", layout()) {}

void IronProcessor::prepareToPlay (double sr, int block)
{
    maxBlock = juce::jmax (1, block);
    rate = sr * 4.0;
    os.initProcessing ((size_t) maxBlock);
    os.reset();
    for (int i = 0; i < NUM; ++i)
    {
        smooth[i].reset (rate, 0.03);
        value[i] = state.getRawParameterValue (info[i].id)->load();
        smooth[i].setCurrentAndTargetValue (value[i]);
    }
    for (auto& channel : filters) for (auto& f : channel) f.reset();
    for (auto& d : delay) d.fill (0.0f);
    fast = memory = 0;
    updateFilters();
    setLatencySamples (juce::roundToInt (os.getLatencyInSamples() + 0.003 * sr));
}

void IronProcessor::updateFilters()
{
    using C = juce::IIRCoefficients;
    auto g = [] (float db) { return juce::Decibels::decibelsToGain (db); };
    const float s = value[SPEED];
    for (auto& f : filters)
    {
        f[0].setCoefficients (C::makeHighShelf (rate, 12000, 0.707, g (value[HIGH] * value[NON])));
        f[1].setCoefficients (C::makePeakFilter (rate, 1600, 0.8, g (value[MID] * value[NON])));
        f[2].setCoefficients (C::makeLowShelf (rate, 110, 0.707, g (value[LOW] * value[NON])));
        f[3].setCoefficients (C::makePeakFilter (rate, 60 + 40 * s, 0.9, g (2.0f * value[TON])));
        f[4].setCoefficients (C::makeLowPass (rate, 14000 + 5000 * s));
    }
}

void IronProcessor::processBlock (juce::AudioBuffer<float>& full, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int i = 0; i < NUM; ++i) smooth[i].setTargetValue (state.getRawParameterValue (info[i].id)->load());
    float in[2] {}, out[2] {}, gr = 0, power = 0;
    const float attack = 1.0f - std::exp (-1.0f / (float) (0.01 * rate)),
                release = 1.0f - std::exp (-1.0f / (float) (0.06 * rate)),
                memUp = 1.0f - std::exp (-1.0f / (float) (0.5 * rate)),
                memDown = 1.0f - std::exp (-1.0f / (float) (2.0 * rate));

    for (int start = 0; start < full.getNumSamples(); start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, full.getNumSamples() - start);
        juce::dsp::AudioBlock<float> block (full.getArrayOfWritePointers(), 2, (size_t) start, (size_t) n);
        for (int c = 0; c < 2; ++c) in[c] = juce::jmax (in[c], full.getMagnitude (c, start, n));
        auto up = os.processSamplesUp (block);
        float* data[2] { up.getChannelPointer (0), up.getChannelPointer (1) };

        for (size_t s = 0; s < up.getNumSamples(); ++s)
        {
            for (int i = 0; i < NUM; ++i) value[i] = smooth[i].getNextValue();
            if ((s & 127) == 0) updateFilters();
            float x[2];
            const float drive = juce::Decibels::decibelsToGain (value[NGAIN]);
            const float comp = std::sqrt (juce::jmax (1.0f, drive));
            for (int c = 0; c < 2; ++c)
            {
                x[c] = data[c][s] * juce::Decibels::decibelsToGain (value[IN]);
                // Previo: saturación asimétrica dependiente del nivel + EQ
                float p = (std::tanh (drive * x[c] + 0.1f) - std::tanh (0.1f)) / comp;
                for (int f = 0; f < 3; ++f) p = filters[c][f].processSingleSampleRaw (p);
                p *= juce::Decibels::decibelsToGain (value[TRIM]);
                x[c] += value[NON] * value[PMIX] * (p - x[c]); // mezcla paralela del previo
            }

            // Compresor óptico: ataque lento y liberación en dos etapas con memoria
            const float level = juce::Decibels::gainToDecibels (juce::jmax (std::abs (x[0]), std::abs (x[1])), -100.0f);
            const float over = level + 4.0f * value[PEAK];
            const float wanted = value[PEAK] <= 0 ? 0.0f : over > 6 ? over * 0.67f
                               : over > -6 ? 0.67f * juce::square (over + 6) / 24.0f : 0.0f;
            fast += (wanted > fast ? attack : release) * (wanted - fast);
            memory += (wanted > memory ? memUp : memDown) * (wanted - memory);
            const float red = juce::jmax (fast, 0.7f * memory) * value[CON];
            gr = juce::jmax (gr, red);
            const float cg = juce::Decibels::decibelsToGain (2.4f * value[CGAIN] - red);

            wowPhase += 0.8 / rate;     if (wowPhase >= 1) wowPhase -= 1;
            flutterPhase += 8.0 / rate; if (flutterPhase >= 1) flutterPhase -= 1;
            const float mod = (float) (0.0006 * std::sin (juce::MathConstants<double>::twoPi * wowPhase)
                                     + 0.00004 * std::sin (juce::MathConstants<double>::twoPi * flutterPhase));
            const float samples = (float) rate * (0.003f + mod * value[WOW] * value[TON]);

            for (int c = 0; c < 2; ++c)
            {
                float y = x[c] * (1.0f + value[CON] * (cg - 1.0f));
                y += value[CON] * (std::tanh (y * 1.1f) / 1.1f - y) * 0.5f; // válvula

                // Cinta
                const float d = 1.0f + 3.0f * value[SAT];
                float t = std::tanh (d * y) / d;
                t = filters[c][4].processSingleSampleRaw (filters[c][3].processSingleSampleRaw (t));
                y += value[TON] * (t - y);

                delay[(size_t) c][(size_t) writePos] = y;
                const float pos = (float) writePos - samples + 16384.0f;
                const int a = (int) pos;
                const float frac = pos - (float) a;
                y = delay[(size_t) c][(size_t) (a & 16383)] * (1 - frac)
                  + delay[(size_t) c][(size_t) ((a + 1) & 16383)] * frac;
                data[c][s] = y * juce::Decibels::decibelsToGain (value[OUT]);
            }
            writePos = (writePos + 1) & 16383;
        }
        os.processSamplesDown (block);
        for (int c = 0; c < 2; ++c)
        {
            out[c] = juce::jmax (out[c], full.getMagnitude (c, start, n));
            power = juce::jmax (power, full.getRMSLevel (c, start, n));
        }
    }
    for (int c = 0; c < 2; ++c) { inPeak[c] = in[c]; outPeak[c] = out[c]; }
    reduction = gr; rms = power;
}

void IronProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, data);
}
void IronProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName ("IRON")) state.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessorEditor* IronProcessor::createEditor() { return new IronEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new IronProcessor(); }
