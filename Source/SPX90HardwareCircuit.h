#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <cstdint>
#include <array>

// ==============================================================================
// Modelisation 100% Hardware du Yamaha SPX90 (1985) - v3.2.0
// Horloge native : 31.25 kHz (32 us) | DRAM : 16384 mots (2x64 Kbits)
// Topologie : Mono-Sum ADC + Tolerances L/R (+/-1.5%) + Multiplieurs 12-bit YM3804
// ==============================================================================

namespace SPX90HardwareSpecs
{
    static constexpr double kNativeSampleRate = 31250.0;
    static constexpr int    kMaxDramSamples   = 16384;

    static constexpr std::array<int, 8> kFdnDelayLengths31k = {
        1087, 1283, 1511, 1777, 2081, 2417, 2803, 3251
    };

    static constexpr std::array<int, 4> kAllPassLengths31k = {
        113, 157, 223, 311
    };

    static constexpr std::array<int, 8> kEarlyRefTaps31k = {
        197, 313, 467, 641, 853, 1103, 1399, 1741
    };

    static constexpr std::array<int, 3> kSymphonicDelays31k = {
        71, 169, 279
    };

    inline int quantizeDelaySamplesToHardwareClock (double hostSampleRate, double desiredDelaySeconds, int maxSamplesLimit)
    {
        double hwSamples = std::round (desiredDelaySeconds * kNativeSampleRate);
        hwSamples = juce::jlimit (1.0, static_cast<double> (kMaxDramSamples - 4), hwSamples);
        int hostSamples = static_cast<int> (std::round ((hwSamples / kNativeSampleRate) * hostSampleRate));
        return juce::jlimit (1, juce::jmax (1, maxSamplesLimit - 4), hostSamples);
    }

    inline int scaleNativeSamples (double hostSampleRate, int nativeSamples31k, int maxSamplesLimit)
    {
        int hostSamples = static_cast<int> (std::round ((static_cast<double> (nativeSamples31k) / kNativeSampleRate) * hostSampleRate));
        return juce::jlimit (1, juce::jmax (1, maxSamplesLimit - 4), hostSamples);
    }
}

class ZDFOnePoleAnalog
{
public:
    void prepare (double sampleRate, double cutoffHz)
    {
        fs = juce::jmax (1000.0, sampleRate);
        setCutoff (cutoffHz);
        reset();
    }

    void setCutoff (double cutoffHz)
    {
        double wd = 2.0 * juce::MathConstants<double>::pi * juce::jlimit (10.0, fs * 0.45, cutoffHz);
        double T  = 1.0 / fs;
        double wa = (2.0 / T) * std::tan (wd * T * 0.5);
        double g  = wa * T * 0.5;
        G = g / (1.0 + g);
    }

    void reset() { s = 0.0; }

    inline double processLP (double x)
    {
        double v = (x - s) * G;
        double y = v + s;
        s = y + v;
        return y;
    }

    inline double processHP (double x)
    {
        return x - processLP (x);
    }

private:
    double fs = 44100.0;
    double G  = 0.5;
    double s  = 0.0;
};

class AnalogButterworth5thZDF
{
public:
    void prepare (double sampleRate, double cutoffHz = 12500.0)
    {
        for (int i = 0; i < 5; ++i)
            stages[i].prepare (sampleRate, cutoffHz);
    }

    void reset()
    {
        for (int i = 0; i < 5; ++i)
            stages[i].reset();
    }

    inline float process (float x)
    {
        double v = static_cast<double> (x);
        for (int i = 0; i < 5; ++i)
            v = stages[i].processLP (v);
        return static_cast<float> (v);
    }

private:
    ZDFOnePoleAnalog stages[5];
};

class SPX90ChannelCircuit
{
public:
    // channelIndex : 0 = Gauche (12.41 kHz / 3.15 kHz), 1 = Droite (12.59 kHz / 3.215 kHz)
    void prepare (double sampleRate, int channelIndex = 0)
    {
        fs = juce::jmax (8000.0, sampleRate);
        const double cutoffFilterHz = (channelIndex == 0) ? 12410.0 : 12590.0;
        const double emphCutoffHz   = (channelIndex == 0) ? 3150.0  : 3215.0;
        const double acCutoffHz     = (channelIndex == 0) ? 11.3    : 11.7;

        acCouplingIn.prepare (fs, acCutoffHz);
        preEmphasisLP.prepare (fs, emphCutoffHz);
        deEmphasisLP.prepare (fs, emphCutoffHz);
        antiAliasFilter.prepare (fs, cutoffFilterHz);
        reconstructFilter.prepare (fs, cutoffFilterHz);
        lfsrState = (channelIndex == 0) ? 0x5A3C9u : 0x9E377u;
        reset();
    }

    void reset()
    {
        acCouplingIn.reset();
        preEmphasisLP.reset();
        deEmphasisLP.reset();
        antiAliasFilter.reset();
        reconstructFilter.reset();
        shPhase = 0.0;
        heldSample = 0.0f;
    }

    inline float processAnalogInputStage (float x, bool vintageMode)
    {
        double v = acCouplingIn.processHP (static_cast<double> (x));

        if (vintageMode)
        {
            const double posKnee = 0.88;
            const double negKnee = -0.82;
            if (v > posKnee)
                v = posKnee + (1.0 - posKnee) * std::tanh ((v - posKnee) / (1.0 - posKnee));
            else if (v < negKnee)
                v = negKnee + (-1.0 - negKnee) * std::tanh ((v - negKnee) / (-1.0 - negKnee));

            double lp = preEmphasisLP.processLP (v);
            v = v + 0.65 * (v - lp);
        }

        return static_cast<float> (v);
    }

    inline float processConverterAndOutputStage (float wetIn, bool vintageMode)
    {
        if (! vintageMode)
            return wetIn;

        float filteredIn = antiAliasFilter.process (wetIn);

        lfsrState ^= lfsrState << 13;
        lfsrState ^= lfsrState >> 17;
        lfsrState ^= lfsrState << 5;
        double jitter = ((static_cast<double> (lfsrState & 0xFFFFu) / 32768.0) - 1.0) * 0.0025;

        double step = SPX90HardwareSpecs::kNativeSampleRate / fs;
        shPhase += step + jitter * step;
        if (shPhase >= 1.0)
        {
            shPhase -= 1.0;

            double thermalNoise = ((static_cast<double> ((lfsrState >> 8) & 0xFFFFu) / 32768.0) - 1.0) * 0.00008;
            double s = juce::jlimit (-1.0, 1.0, static_cast<double> (filteredIn) + thermalNoise);

            const double levels = 2048.0;
            double q = std::floor (s * levels + 0.5);

            int intCode = static_cast<int> (q);
            if (intCode == 0 || intCode == -1)
                q += 0.18;

            heldSample = static_cast<float> (q / levels);
        }

        double recon = static_cast<double> (reconstructFilter.process (heldSample));
        double deEmphLP = deEmphasisLP.processLP (recon);
        double out = deEmphLP + 0.606 * (recon - deEmphLP);

        return static_cast<float> (out);
    }

    // Quantification 12-bit des coefficients multiplicateurs de la puce YM3804
    static inline float ym3804QuantizeCoeff12Bit (float coeff)
    {
        return std::trunc (coeff * 2048.0f) / 2048.0f;
    }

    // ALU Yamaha YM3804 : Saturation franche en complement a 2 + Troncature DRAM 16-bit
    static inline float ym3804DramWrite (float x)
    {
        float clamped = juce::jlimit (-1.0f, 0.99996948f, x);
        return std::trunc (clamped * 32768.0f) / 32768.0f;
    }

    static inline float ym3804TriangleLFO (float phase01)
    {
        float p = phase01 - std::floor (phase01);
        float tri = (p < 0.5f) ? (4.0f * p - 1.0f) : (3.0f - 4.0f * p);
        return std::trunc (tri * 32768.0f) / 32768.0f;
    }

private:
    double fs = 44100.0;
    double shPhase = 0.0;
    float heldSample = 0.0f;
    uint32_t lfsrState = 0x5A3C9u;

    ZDFOnePoleAnalog acCouplingIn;
    ZDFOnePoleAnalog preEmphasisLP;
    ZDFOnePoleAnalog deEmphasisLP;
    AnalogButterworth5thZDF antiAliasFilter;
    AnalogButterworth5thZDF reconstructFilter;
};
