#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout MasterEngineProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    const NormalisableRange<float> gainRange (-24.0f, 24.0f, 0.1f);

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { me::param::inputGain, 1 }, "Input Gain", gainRange, 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { me::param::outputGain, 1 }, "Output Gain", gainRange, 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { me::param::bypass, 1 }, "Bypass", false));

    return layout;
}

MasterEngineProcessor::MasterEngineProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MASTER_ENGINE_STATE", createParameterLayout())
{
    inGainParam  = apvts.getRawParameterValue (me::param::inputGain);
    outGainParam = apvts.getRawParameterValue (me::param::outputGain);
    bypassParam  = apvts.getRawParameterValue (me::param::bypass);
}

void MasterEngineProcessor::prepareToPlay (double sampleRate, int)
{
    constexpr double rampSeconds = 0.03;
    inGain.reset  (sampleRate, rampSeconds);
    outGain.reset (sampleRate, rampSeconds);
    inGain.setCurrentAndTargetValue  (juce::Decibels::decibelsToGain (inGainParam->load()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outGainParam->load()));
    inputPeak.store (0.0f);
    outputPeak.store (0.0f);
}

bool MasterEngineProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void MasterEngineProcessor::raiseTo (std::atomic<float>& target, float value) noexcept
{
    float cur = target.load (std::memory_order_relaxed);
    while (value > cur && ! target.compare_exchange_weak (cur, value, std::memory_order_relaxed)) {}
}

void MasterEngineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh      = juce::jmin (buffer.getNumChannels(), getTotalNumInputChannels());
    const int numSamples = buffer.getNumSamples();

    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // Bypass = unity gains, reached through the same ramp => click-free.
    const bool bypassed = bypassParam->load() > 0.5f;
    inGain.setTargetValue  (bypassed ? 1.0f : juce::Decibels::decibelsToGain (inGainParam->load()));
    outGain.setTargetValue (bypassed ? 1.0f : juce::Decibels::decibelsToGain (outGainParam->load()));

    float inPk = 0.0f, outPk = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float gi = inGain.getNextValue();
        const float go = outGain.getNextValue();

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* d = buffer.getWritePointer (ch);
            const float x = d[i] * gi;
            inPk = juce::jmax (inPk, std::abs (x));

            // --- future processing engines go here (stages 2+) ---

            const float y = x * go;
            outPk = juce::jmax (outPk, std::abs (y));
            d[i] = y;
        }
    }

    raiseTo (inputPeak, inPk);
    raiseTo (outputPeak, outPk);
}

juce::AudioProcessorEditor* MasterEngineProcessor::createEditor()
{
    return new MasterEngineEditor (*this);
}

void MasterEngineProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void MasterEngineProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MasterEngineProcessor();
}
