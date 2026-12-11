#include "PluginProcessor.h"
#include "PluginEditor.h"

DaydreamAudioProcessor::DaydreamAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Index 0 -> order 3 (8x OS), Index 1 -> order 4 (16x OS)
    // Linear-phase FIR (equiripple) oversampling
    for (int i = 0; i < 2; ++i)
    {
        const size_t order = static_cast<size_t> (i + 3);
        oversamplers[static_cast<size_t> (i)] = std::make_unique<juce::dsp::Oversampling<double>> (
            2, order, juce::dsp::Oversampling<double>::filterHalfBandFIREquiripple, true);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout DaydreamAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Global Stage & Tube Drive Staging
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "inGain", 1 }, "Input Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outTrim", 1 }, "Output Trim",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Circuit Engage", true));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "oversampling", 1 }, "Oversampling",
        juce::StringArray { "8x OS", "16x OS" }, 0));

    // Band 1: Low Baxandall / Tube Weight Shelf (20 Hz - 220 Hz)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lowFreq", 1 }, "Low Frequency",
        juce::NormalisableRange<float> (20.0f, 220.0f, 0.5f, 0.55f), 65.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lowGain", 1 }, "Low Gain",
        juce::NormalisableRange<float> (-8.0f, 8.0f, 0.05f), 0.0f));

    // Band 2: Low-Mid Damped WDF Inductor Bell (140 Hz - 1.2 kHz)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lmFreq", 1 }, "Low-Mid Frequency",
        juce::NormalisableRange<float> (140.0f, 1200.0f, 1.0f, 0.5f), 320.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lmGain", 1 }, "Low-Mid Gain",
        juce::NormalisableRange<float> (-8.0f, 8.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lmQ", 1 }, "Low-Mid Q",
        juce::NormalisableRange<float> (0.5f, 3.5f, 0.02f, 0.7f), 1.1f));

    // Band 3: High-Mid LH95-Inspired WDF Inductor Bell (1.0 kHz - 7.5 kHz)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hmFreq", 1 }, "High-Mid Frequency",
        juce::NormalisableRange<float> (1000.0f, 7500.0f, 5.0f, 0.5f), 2800.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hmGain", 1 }, "High-Mid Gain",
        juce::NormalisableRange<float> (-8.0f, 8.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hmQ", 1 }, "High-Mid Q",
        juce::NormalisableRange<float> (0.5f, 3.5f, 0.02f, 0.7f), 1.25f));

    // Band 4: High Tube Air Shelf + Miller Polish (5.0 kHz - 24 kHz)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "highFreq", 1 }, "High Frequency",
        juce::NormalisableRange<float> (5000.0f, 24000.0f, 25.0f, 0.55f), 12000.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "highGain", 1 }, "High Gain",
        juce::NormalisableRange<float> (-8.0f, 8.0f, 0.05f), 0.0f));

    return { params.begin(), params.end() };
}

bool DaydreamAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == layouts.getMainOutputChannelSet();
}

void DaydreamAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    dryBuffer.setSize (2, samplesPerBlock);
    doubleBuffer.setSize (2, samplesPerBlock);

    for (int i = 0; i < 2; ++i)
    {
        oversamplers[static_cast<size_t> (i)]->initProcessing (static_cast<size_t> (samplesPerBlock));
        oversamplers[static_cast<size_t> (i)]->reset();
    }

    const int lat16 = static_cast<int> (std::round (oversamplers[1]->getLatencyInSamples()));
    const int lat8  = static_cast<int> (std::round (oversamplers[0]->getLatencyInSamples()));

    reportedLatencySamples = lat16;
    os8AlignSamples        = std::max (0, lat16 - lat8);
    setLatencySamples (reportedLatencySamples);

    const juce::dsp::ProcessSpec monoOrStereoSpec { sampleRate, static_cast<juce::uint32> (samplesPerBlock), 2 };
    dryAlignDelay.prepare (monoOrStereoSpec);
    dryAlignDelay.setMaximumDelayInSamples (std::max (256, reportedLatencySamples + 16));
    dryAlignDelay.setDelay (static_cast<float> (reportedLatencySamples));
    dryAlignDelay.reset();

    os8AlignDelay.prepare (monoOrStereoSpec);
    os8AlignDelay.setMaximumDelayInSamples (std::max (64, os8AlignSamples + 16));
    os8AlignDelay.setDelay (static_cast<float> (os8AlignSamples));
    os8AlignDelay.reset();

    currentOsIndex  = juce::jlimit (0, 1, static_cast<int> (apvts.getRawParameterValue ("oversampling")->load()));
    pendingOsIndex  = currentOsIndex;
    osSwitchPending = false;
    osFadeGain      = 1.0f;
    osFadeInc       = 1.0f / (0.015f * static_cast<float> (sampleRate)); // 15 ms ramp

    const int osFactor  = (currentOsIndex == 0) ? 8 : 16;
    const double osRate = sampleRate * static_cast<double> (osFactor);

    for (int ch = 0; ch < 2; ++ch)
        channels[static_cast<size_t> (ch)].prepare (osRate);

    const bool initialEngaged = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    engageMixSmoothed.reset (sampleRate, 0.015);
    engageMixSmoothed.setCurrentAndTargetValue (initialEngaged ? 1.0f : 0.0f);

    inGainSmoothed.reset (sampleRate, 0.02);
    outTrimSmoothed.reset (sampleRate, 0.02);
    inGainSmoothed.setCurrentAndTargetValue  (apvts.getRawParameterValue ("inGain")->load());
    outTrimSmoothed.setCurrentAndTargetValue (apvts.getRawParameterValue ("outTrim")->load());
}

void DaydreamAudioProcessor::releaseResources()
{
    for (auto& os : oversamplers)
        os->reset();

    dryAlignDelay.reset();
    os8AlignDelay.reset();
}

void DaydreamAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float x = data[i];
            if (! std::isfinite (x) || std::abs (x) < 1.0e-30f)
                data[i] = 0.0f;
        }
    }

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = std::min (2, buffer.getNumChannels());

    if (numSamples == 0 || numChannels == 0)
        return;

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize (2, numSamples, false, false, true);
    if (doubleBuffer.getNumSamples() < numSamples)
        doubleBuffer.setSize (2, numSamples, false, false, true);

    float peakIn = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        peakIn = std::max (peakIn, buffer.getMagnitude (ch, 0, numSamples));
    meterInDb.store (peakIn > 1.0e-6f ? juce::Decibels::gainToDecibels (peakIn) : -60.0f);

    // Always feed the latency-aligned dry delay line so bypass transitions are instantaneous and phase-coherent
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* inPtr = buffer.getReadPointer (ch);
        float* dryPtr      = dryBuffer.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            dryAlignDelay.pushSample (ch, inPtr[i]);
            dryPtr[i] = dryAlignDelay.popSample (ch);
        }
    }

    const bool targetEngaged = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    engageMixSmoothed.setTargetValue (targetEngaged ? 1.0f : 0.0f);

    // Pure bypassed fast-path once the 15 ms crossfade has fully settled to 0.0
    if (! engageMixSmoothed.isSmoothing() && engageMixSmoothed.getCurrentValue() <= 0.0f)
    {
        float peakOut = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            buffer.copyFrom (ch, 0, dryBuffer, ch, 0, numSamples);
            peakOut = std::max (peakOut, buffer.getMagnitude (ch, 0, numSamples));
        }

        meterOutDb.store (peakOut > 1.0e-6f ? juce::Decibels::gainToDecibels (peakOut) : -60.0f);
        tubeHeatLevel.store (0.0f);
        return;
    }

    // Track oversampling switch requests
    const int targetOsIndex = juce::jlimit (0, 1, static_cast<int> (apvts.getRawParameterValue ("oversampling")->load()));
    if (! osSwitchPending && targetOsIndex != currentOsIndex)
    {
        pendingOsIndex  = targetOsIndex;
        osSwitchPending = true;
    }
    else if (osSwitchPending)
    {
        pendingOsIndex = targetOsIndex;
    }

    inGainSmoothed.setTargetValue  (apvts.getRawParameterValue ("inGain")->load());
    outTrimSmoothed.setTargetValue (apvts.getRawParameterValue ("outTrim")->load());

    // Apply Input Gain + Nominal Tube Operating Calibration
    for (int i = 0; i < numSamples; ++i)
    {
        const float totalInDb = inGainSmoothed.getNextValue() + circuitNominalDriveDb;
        const double inLin    = static_cast<double> (juce::Decibels::decibelsToGain (totalInDb));

        for (int ch = 0; ch < numChannels; ++ch)
            doubleBuffer.getWritePointer (ch)[i] = static_cast<double> (buffer.getSample (ch, i)) * inLin;
    }

    // Read EQ Parameters
    const double lowFreq  = static_cast<double> (apvts.getRawParameterValue ("lowFreq")->load());
    const double lowGain  = static_cast<double> (apvts.getRawParameterValue ("lowGain")->load());

    const double lmFreq   = static_cast<double> (apvts.getRawParameterValue ("lmFreq")->load());
    const double lmGain   = static_cast<double> (apvts.getRawParameterValue ("lmGain")->load());
    const double lmQ      = static_cast<double> (apvts.getRawParameterValue ("lmQ")->load());

    const double hmFreq   = static_cast<double> (apvts.getRawParameterValue ("hmFreq")->load());
    const double hmGain   = static_cast<double> (apvts.getRawParameterValue ("hmGain")->load());
    const double hmQ      = static_cast<double> (apvts.getRawParameterValue ("hmQ")->load());

    const double highFreq = static_cast<double> (apvts.getRawParameterValue ("highFreq")->load());
    const double highGain = static_cast<double> (apvts.getRawParameterValue ("highGain")->load());

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& strip = channels[static_cast<size_t> (ch)];
        strip.lowShelf.setFreq (lowFreq);
        strip.lowMidInductor.updateValues (lmFreq, lmQ);
        strip.highMidBell.updateValues (hmFreq, hmQ, hmGain);
        strip.highShelf.setFreq (highFreq);
    }

    // Upsample to 8x / 16x
    auto& activeOs = *oversamplers[static_cast<size_t> (currentOsIndex)];
    juce::dsp::AudioBlock<double> baseBlock (doubleBuffer.getArrayOfWritePointers(),
                                             static_cast<size_t> (numChannels),
                                             static_cast<size_t> (numSamples));
    auto osBlock = activeOs.processSamplesUp (baseBlock);
    const size_t osNumSamples = osBlock.getNumSamples();

    double peakTubeActivity = 0.0;

    for (size_t ch = 0; ch < static_cast<size_t> (numChannels); ++ch)
    {
        double* data = osBlock.getChannelPointer (ch);
        auto& strip  = channels[ch];

        for (size_t s = 0; s < osNumSamples; ++s)
        {
            double act1 = 0.0, act2 = 0.0;

            // 1. Input Iron -> 12AX7 Input Triode (with reactive cathode bypass RC)
            double x = strip.inputIron.processSample (data[s], 1.0);
            x        = strip.input12AX7.processSample (x, act1);

            // 2. Passive/Active WDF 4-Band EQ Network
            x = strip.lowShelf.processShelf (x, lowGain);
            x = strip.lowMidInductor.processBell (x, lmGain);
            x = strip.highMidBell.processBell (x, hmGain);
            x = strip.highShelf.processShelf (x, highGain);

            // 3. Self-Driving 12AU7 Recovery Triode -> Output Transformer Iron
            x = strip.recovery12AU7.processSample (x, act2);
            x = strip.outputIron.processSample (x, 1.15);

            data[s] = x;
            peakTubeActivity = std::max (peakTubeActivity, std::max (act1, act2));
        }
    }

    tubeHeatLevel.store (static_cast<float> (peakTubeActivity));

    // Downsample
    activeOs.processSamplesDown (baseBlock);

    // Pad 8x output by (lat16 - lat8) samples so 8x and 16x share identical group delay
    if (currentOsIndex == 0 && os8AlignSamples > 0)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            double* wetPtr = doubleBuffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                os8AlignDelay.pushSample (ch, wetPtr[i]);
                wetPtr[i] = os8AlignDelay.popSample (ch);
            }
        }
    }

    // Output Trim, OS Switch Ramp, and Latency-Aligned Wet/Dry Bypass Crossfade
    float peakOut = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        if (osSwitchPending)
        {
            osFadeGain = std::max (0.0f, osFadeGain - osFadeInc);
            if (osFadeGain <= 0.0f)
                performOsSwitch (pendingOsIndex, numSamples);
        }
        else if (osFadeGain < 1.0f)
        {
            osFadeGain = std::min (1.0f, osFadeGain + osFadeInc);
        }

        const float totalOutDb = outTrimSmoothed.getNextValue() + circuitUnityOffsetDb;
        const float outGain    = juce::Decibels::decibelsToGain (totalOutDb) * osFadeGain;
        const float mix        = engageMixSmoothed.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float drySample = dryBuffer.getSample (ch, i);
            const float wetSample = static_cast<float> (doubleBuffer.getSample (ch, i)) * outGain;
            float outSample       = drySample * (1.0f - mix) + wetSample * mix;

            if (! std::isfinite (outSample) || std::abs (outSample) < 1.0e-30f)
                outSample = 0.0f;

            buffer.setSample (ch, i, outSample);
            peakOut = std::max (peakOut, std::abs (outSample));
        }
    }

    meterOutDb.store (peakOut > 1.0e-6f ? juce::Decibels::gainToDecibels (peakOut) : -60.0f);
}

juce::AudioProcessorEditor* DaydreamAudioProcessor::createEditor()
{
    return new DaydreamAudioProcessorEditor (*this);
}

void DaydreamAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void DaydreamAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DaydreamAudioProcessor();
}

void DaydreamAudioProcessor::performOsSwitch (int newIndex, int numSamplesInBlock)
{
    currentOsIndex = newIndex;

    auto& os = *oversamplers[static_cast<size_t> (currentOsIndex)];
    os.reset();
    os8AlignDelay.reset();

    // Prime the FIR filter tap buffers with one silent block to avoid cold-start transient
    if (numSamplesInBlock > 0 && doubleBuffer.getNumSamples() >= numSamplesInBlock)
    {
        doubleBuffer.clear (0, numSamplesInBlock);
        juce::dsp::AudioBlock<double> primeBlock (doubleBuffer.getArrayOfWritePointers(),
                                                  2,
                                                  static_cast<size_t> (numSamplesInBlock));
        os.processSamplesUp (primeBlock);
        os.processSamplesDown (primeBlock);
        doubleBuffer.clear (0, numSamplesInBlock);
    }

    const double osFactor = (currentOsIndex == 0) ? 8.0 : 16.0;
    const double osRate   = getSampleRate() * osFactor;

    for (int ch = 0; ch < 2; ++ch)
        channels[static_cast<size_t> (ch)].prepare (osRate);

    osSwitchPending = false;
}