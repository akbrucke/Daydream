#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <chowdsp_wdf/chowdsp_wdf.h>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>

namespace wdft = chowdsp::wdft;

class DaydreamAudioProcessor : public juce::AudioProcessor
{
public:
    DaydreamAudioProcessor();
    ~DaydreamAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> meterInDb      { -60.0f };
    std::atomic<float> meterOutDb     { -60.0f };
    std::atomic<float> tubeHeatLevel  { 0.0f }; // Real-time reactive tube drive/glow telemetry

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    //==========================================================================
    // 1. Reactive WDF Transformer Core (Magnetizing Inductance + Low-Flux Bloom)
    struct WdfTransformer
    {
        double sampleRate       = 48000.0;
        double baseInductance   = 2.6;
        double baseSeriesRes    = 18.0;
        double baseLoadRes      = 600.0;
        double baseSatThreshold = 2.4;

        wdft::ResistorT<double> rSeries { 18.0 };
        wdft::InductorT<double> lMag    { 2.6 };
        wdft::ResistorT<double> rLoad   { 600.0 };

        wdft::WDFParallelT<double, wdft::InductorT<double>, wdft::ResistorT<double>> parallelCore { lMag, rLoad };
        wdft::WDFSeriesT<double, wdft::ResistorT<double>, decltype (parallelCore)> seriesPrimary { rSeries, parallelCore };
        wdft::IdealVoltageSourceT<double, decltype (seriesPrimary)> vSource { seriesPrimary };

        void prepare (double fs, double inductanceH, double seriesR, double loadR, double thresholdV)
        {
            sampleRate       = fs;
            baseInductance   = inductanceH;
            baseSeriesRes    = seriesR;
            baseLoadRes      = loadR;
            baseSatThreshold = thresholdV;

            rSeries.setResistanceValue (baseSeriesRes);
            lMag.setInductanceValue (baseInductance);
            rLoad.setResistanceValue (baseLoadRes);
            lMag.prepare (sampleRate);
            reset();
        }

        void reset() { lMag.reset(); }

        inline double processSample (double x, double driveScale) noexcept
        {
            vSource.setVoltage (x);
            vSource.incident (seriesPrimary.reflected());
            seriesPrimary.incident (vSource.reflected());

            const double vOut = wdft::voltage<double> (rLoad);
            const double norm = vOut / (baseSatThreshold * driveScale);

            const double highFluxSat  = baseSatThreshold * std::tanh (norm);
            const double baseOut      = 0.72 * vOut + 0.28 * highFluxSat;
            const double envSq        = norm * norm;
            const double lowLevelGain = 0.042 * std::exp (-16.0 * envSq);
            const double evenHarmonic = vOut * std::tanh (norm * 3.8) * 0.34;
            const double oddHarmonic  = vOut * (1.0 - 0.22 * std::tanh (envSq * 14.0));

            return baseOut + lowLevelGain * (evenHarmonic + (oddHarmonic - vOut));
        }
    };

    //==========================================================================
    // 2. Reactive White-Box Triode Stage (Cathode RC Bypass + Asymmetric Grid/Plate Root)
    struct ReactiveTubeStage
    {
        double sampleRate   = 48000.0;
        double stageGain    = 1.35;
        double biasOffset   = 0.14;
        double millerCoeff  = 0.12;
        double millerState  = 0.0;

        // Reactive WDF Cathode Degeneration Network (R_k || C_k)
        wdft::ResistorT<double>  rCathode { 1500.0 };
        wdft::CapacitorT<double> cCathode { 22.0e-6 };
        wdft::WDFParallelT<double, wdft::ResistorT<double>, wdft::CapacitorT<double>> cathodeNetwork { rCathode, cCathode };
        wdft::IdealCurrentSourceT<double, decltype (cathodeNetwork)> iCathodeSource { cathodeNetwork };

        // Nonlinear WDF Grid/Plate Conduction Root
        wdft::ResistiveVoltageSourceT<double> vGridSource { 2200.0 };
        wdft::DiodePairT<double, wdft::ResistiveVoltageSourceT<double>> plateGridClipper { vGridSource, 1.8e-9, 0.02585, 2.2 };

        // Interstage AC Coupling Capacitor (DC block + bias shift recovery)
        double couplingX1 = 0.0, couplingY1 = 0.0, couplingAlpha = 0.9997;

        void prepare (double fs, double gain, double bias, double cathodeCapF, double millerPoleHz)
        {
            sampleRate  = fs;
            stageGain   = gain;
            biasOffset  = bias;

            rCathode.setResistanceValue (1500.0);
            cCathode.setCapacitanceValue (cathodeCapF);
            cCathode.prepare (sampleRate);

            const double omegaMiller = 2.0 * juce::MathConstants<double>::pi * millerPoleHz / sampleRate;
            millerCoeff = omegaMiller / (1.0 + omegaMiller);

            const double omegaCouple = 2.0 * juce::MathConstants<double>::pi * 4.5 / sampleRate;
            couplingAlpha = 1.0 - omegaCouple;

            reset();
            double dummyAct = 0.0;
            for (int i = 0; i < 64; ++i)
                processSample (0.0, dummyAct);
            couplingX1 = millerState;
            couplingY1 = 0.0;
        }

        void reset()
        {
            cCathode.reset();
            vGridSource.setResistanceValue (2200.0);
            millerState = 0.0;
            couplingX1 = couplingY1 = 0.0;
        }

        inline double processSample (double x, double& outActivity) noexcept
        {
            // 1. Cathode current draws charge across C_cathode, shifting operating bias dynamically
            const double cathodeCurrent = std::max (0.0, x * 0.00085);
            iCathodeSource.setCurrent (cathodeCurrent);
            iCathodeSource.incident (cathodeNetwork.reflected());
            cathodeNetwork.incident (iCathodeSource.reflected());
            const double vCathodeShift = wdft::voltage<double> (cCathode) * 0.42;

            // 2. Asymmetric triode grid-to-plate transfer with cathode degeneration
            const double effectiveGrid = (x * stageGain) + biasOffset - vCathodeShift;
            vGridSource.setVoltage (effectiveGrid * 0.42);
            plateGridClipper.incident (vGridSource.reflected());
            vGridSource.incident (plateGridClipper.reflected());

            const double diodeCurve = wdft::voltage<double> (plateGridClipper) / 0.42;
            const double triodeRaw  = 0.62 * effectiveGrid + 0.38 * diodeCurve;

            // 3. Signal-dependent Miller capacitance top-end polish (gentle HF rounding under heavy drive)
            const double driveIntensity = std::min (1.0, std::abs (effectiveGrid - biasOffset) * 0.45);
            outActivity = driveIntensity;
            const double dynMiller = millerCoeff * (1.0 - 0.38 * driveIntensity);
            millerState += dynMiller * (triodeRaw - millerState);

            // 4. Interstage coupling capacitor blocks DC bias shift while preserving dynamic sag
            const double acOut = millerState - couplingX1 + couplingAlpha * couplingY1;
            couplingX1 = millerState;
            couplingY1 = acOut;

            return acOut / stageGain;
        }
    };

    //==========================================================================
    // 3. Phase-Coherent WDF Inductor Bell Band (Bridged-T Topology + Core Saturation)
    struct WdfInductorBand
    {
        double sampleRate  = 48000.0;
        double currentFreq = 1000.0;
        double currentQ    = 1.2;

        // WDF Parallel LC Resonant Tank for Magnetic Core Flux Modeling
        wdft::ResistorT<double>  rDamp { 600.0 };
        wdft::InductorT<double>  lCore { 0.05 };
        wdft::CapacitorT<double> cTune { 0.5e-6 };

        // Zero-delay-loop TPT / SVF state variables for exact minimum-phase bell symmetry
        double ic1eq = 0.0;
        double ic2eq = 0.0;
        double g     = 0.0;
        double k     = 1.0;
        double a1    = 0.0;
        double a2    = 0.0;
        double a3    = 0.0;

        void prepare (double fs)
        {
            sampleRate = fs;
            lCore.prepare (sampleRate);
            cTune.prepare (sampleRate);
            updateValues (1000.0, 1.2);
            reset();
        }

        void reset()
        {
            lCore.reset();
            cTune.reset();
            ic1eq = 0.0;
            ic2eq = 0.0;
        }

        void updateValues (double freqHz, double qVal)
        {
            currentFreq = juce::jlimit (60.0, 12000.0, freqHz);
            currentQ    = juce::jlimit (0.45, 4.5, qVal);

            // Exact trapezoidal (bilinear) pre-warped coefficients—phase-consistent & click-free
            g  = std::tan (juce::MathConstants<double>::pi * currentFreq / sampleRate);
            k  = 1.0 / currentQ;
            a1 = 1.0 / (1.0 + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }

        inline double processBell (double x, double gainDb) noexcept
        {
            const double v3 = x - ic2eq;
            const double v1 = a1 * ic1eq + a2 * v3;
            const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
            ic1eq = 2.0 * v1 - ic1eq;
            ic2eq = 2.0 * v2 - ic2eq;

            if (std::abs (gainDb) < 0.01)
                return x;

            // Unity-gain-at-resonance bandpass signal (exact bilinear analog RLC bridged-T response)
            const double bp = k * v1;

            // LH95 magnetic core permeability saturation on resonant peaks
            const double coreSatBp = 1.65 * std::tanh (bp / 1.65);

            const double A = std::pow (10.0, gainDb / 20.0);
            return x + (A - 1.0) * coreSatBp;
        }
    };

    //==========================================================================
    // 4. Smooth WDF-Coupled Baxandall / Air Shelf Filter
    struct PassiveTubeShelf
    {
        double sampleRate = 48000.0;
        double lpState    = 0.0;
        double alpha      = 0.05;
        bool   isHigh     = false;

        void prepare (double fs, bool highShelf)
        {
            sampleRate = fs;
            isHigh     = highShelf;
            reset();
        }

        void reset() { lpState = 0.0; }

        void setFreq (double freqHz)
        {
            const double clamped = juce::jlimit (15.0, 26000.0, freqHz);
            const double omega   = 2.0 * juce::MathConstants<double>::pi * clamped / sampleRate;
            alpha = omega / (1.0 + omega);
        }

        inline double processShelf (double x, double gainDb) noexcept
        {
            lpState += alpha * (x - lpState);
            if (std::abs (gainDb) < 0.01)
                return x;

            const double band       = isHigh ? (x - lpState) : lpState;
            const double linearGain = std::pow (10.0, gainDb / 20.0);
            return x + (linearGain - 1.0) * band;
        }
    };

    //==========================================================================
    // 5. Smooth Tube-Coupled RC Proportional-Q Bell (Michelangelo-Style High-Mid)
    struct SmoothTubeBell
    {
        double sampleRate  = 48000.0;
        double currentFreq = 2800.0;
        double currentQ    = 1.0;

        double ic1eq = 0.0;
        double ic2eq = 0.0;
        double g     = 0.0;
        double k     = 1.0;
        double a1    = 0.0;
        double a2    = 0.0;
        double a3    = 0.0;

        void prepare (double fs)
        {
            sampleRate = fs;
            updateValues (2800.0, 1.0, 0.0);
            reset();
        }

        void reset()
        {
            ic1eq = 0.0;
            ic2eq = 0.0;
        }

        void updateValues (double freqHz, double userQ, double gainDb)
        {
            currentFreq = juce::jlimit (800.0, 10000.0, freqHz);

            // Proportional-Q scaling: gentle boosts stay wide and liquid like a passive Baxandall/RC stage,
            // tightening smoothly as gain increases
            const double gainFactor = 1.0 + 0.065 * std::abs (gainDb);
            currentQ = juce::jlimit (0.35, 3.2, userQ * 0.72 * gainFactor);

            g  = std::tan (juce::MathConstants<double>::pi * currentFreq / sampleRate);
            k  = 1.0 / currentQ;
            a1 = 1.0 / (1.0 + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }

        inline double processBell (double x, double gainDb) noexcept
        {
            const double v3 = x - ic2eq;
            const double v1 = a1 * ic1eq + a2 * v3;
            const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
            ic1eq = 2.0 * v1 - ic1eq;
            ic2eq = 2.0 * v2 - ic2eq;

            if (std::abs (gainDb) < 0.01)
                return x;

            // Pure linear RC bandpass feeding the 12AU7 recovery tube (zero iron saturation in band path)
            const double bp = k * v1;
            const double A  = std::pow (10.0, gainDb / 20.0);
            return x + (A - 1.0) * bp;
        }
    };

    //==========================================================================
    // Complete Per-Channel Daydream Tube EQ Strip
    struct DaydreamChannelStrip
    {
        WdfTransformer    inputIron;
        ReactiveTubeStage input12AX7;
        PassiveTubeShelf  lowShelf;
        WdfInductorBand   lowMidInductor;
        SmoothTubeBell    highMidBell;
        PassiveTubeShelf  highShelf;
        ReactiveTubeStage recovery12AU7;
        WdfTransformer    outputIron;

        void prepare (double osRate)
        {
            inputIron.prepare      (osRate, 2.5, 20.0, 600.0, 2.1);
            input12AX7.prepare     (osRate, 1.32, 0.13, 22.0e-6, 42000.0);
            lowShelf.prepare       (osRate, false);
            lowMidInductor.prepare (osRate);
            highMidBell.prepare    (osRate);
            highShelf.prepare      (osRate, true);
            recovery12AU7.prepare  (osRate, 1.48, 0.16, 47.0e-6, 36000.0);
            outputIron.prepare     (osRate, 3.1, 15.0, 600.0, 2.75);
        }

        void reset()
        {
            inputIron.reset();
            input12AX7.reset();
            lowShelf.reset();
            lowMidInductor.reset();
            highMidBell.reset();
            highShelf.reset();
            recovery12AU7.reset();
            outputIron.reset();
        }
    };

    std::array<DaydreamChannelStrip, 2> channels;

    std::array<std::unique_ptr<juce::dsp::Oversampling<double>>, 2> oversamplers; // 8x and 16x OS
    int   currentOsIndex       = 0; // 0 -> 8x OS, 1 -> 16x OS
    int   pendingOsIndex       = 0;
    int   reportedLatencySamples = 0;
    int   os8AlignSamples      = 0;
    bool  osSwitchPending      = false;
    float osFadeGain           = 1.0f;
    float osFadeInc            = 0.0f;

  void performOsSwitch (int newIndex, int numSamplesInBlock);

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>  dryAlignDelay { 256 };
    juce::dsp::DelayLine<double, juce::dsp::DelayLineInterpolationTypes::None> os8AlignDelay { 64 };
    juce::AudioBuffer<float>  dryBuffer;
    juce::AudioBuffer<double> doubleBuffer;

    juce::SmoothedValue<float> engageMixSmoothed;
    juce::SmoothedValue<float> inGainSmoothed;
    juce::SmoothedValue<float> outTrimSmoothed;

    // Unity gain calibration across Input Iron -> 12AX7 -> 12AU7 -> Output Iron
    static constexpr float circuitNominalDriveDb = 2.0f;
    static constexpr float circuitUnityOffsetDb  = -0.95f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DaydreamAudioProcessor)
};