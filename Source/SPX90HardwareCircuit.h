#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <cstdint>

// ==============================================================================
// Modelisation physique des composants du Yamaha SPX90 (1985) - v3.0.0
// Etages : NJM4558/M5218L ZDF Filters + Pre/De-Emphasis + LF398 S&H + DAC R-2R
// ==============================================================================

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

// Filtre actif analogique Butterworth 5e ordre (5 poles ZDF en cascade : 12.5 kHz)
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

// Circuit complet d'un canal analogique/numerique Yamaha SPX90
class SPX90ChannelCircuit
{
public:
    void prepare (double sampleRate)
    {
        fs = juce::jmax (8000.0, sampleRate);
        acCouplingIn.prepare (fs, 11.5);      // Condensateur de liaison entree (11.5 Hz)
        preEmphasisLP.prepare (fs, 3183.0);   // Constante de temps 50 us (pre-accentuation aigus)
        deEmphasisLP.prepare (fs, 3183.0);    // Constante de temps 50 us (desaccentuation sortie)
        antiAliasFilter.prepare (fs, 12500.0);
        reconstructFilter.prepare (fs, 12500.0);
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
        lfsrState = 0x5A3C9u;
    }

    // 1. Etage d'entree analogique (NJM4558 + ecrêtage asymetrique diodes silicium + Pre-emphasis)
    inline float processAnalogInputStage (float x, bool vintageMode)
    {
        double v = acCouplingIn.processHP (static_cast<double> (x));

        // Saturation asymetrique douce des etages op-amp M5218L + diodes de protection
        if (vintageMode)
        {
            const double posKnee = 0.88;
            const double negKnee = -0.82;
            if (v > posKnee)
                v = posKnee + (1.0 - posKnee) * std::tanh ((v - posKnee) / (1.0 - posKnee));
            else if (v < negKnee)
                v = negKnee + (-1.0 - negKnee) * std::tanh ((v - negKnee) / (-1.0 - negKnee));

            // Pre-accentuation analogique (+6 dB au-dessus de 3.18 kHz pour optimiser le rapport S/B 12-bit)
            double lp = preEmphasisLP.processLP (v);
            v = v + 0.65 * (v - lp);
        }

        return static_cast<float> (v);
    }

    // 2. Convertisseur A/N -> Horloge 31.25 kHz (LF398) -> Echelle R-2R 12-bit -> Filtre reconstruction 5e ordre
    inline float processConverterAndOutputStage (float wetIn, bool vintageMode)
    {
        if (! vintageMode)
            return wetIn;

        // Filtre anti-repliement d'entree analogique 5e ordre (12.5 kHz)
        float filteredIn = antiAliasFilter.process (wetIn);

        // Gigue d'horloge thermique LF398 (PRNG LFSR deterministe temps reel, zero allocation)
        lfsrState ^= lfsrState << 13;
        lfsrState ^= lfsrState >> 17;
        lfsrState ^= lfsrState << 5;
        double jitter = ((static_cast<double> (lfsrState & 0xFFFFu) / 32768.0) - 1.0) * 0.0025;

        double step = 31250.0 / fs;
        shPhase += step + jitter * step;
        if (shPhase >= 1.0)
        {
            shPhase -= 1.0;

            // Plancher de bruit thermique des etages analogiques (-82 dBFS)
            double thermalNoise = ((static_cast<double> ((lfsrState >> 8) & 0xFFFFu) / 32768.0) - 1.0) * 0.00008;
            double s = juce::jlimit (-1.0, 1.0, static_cast<double> (filteredIn) + thermalNoise);

            // Quantification 12-bit (4096 pas) avec non-linearite differentielle (DNL) du reseau R-2R PCM53
            const double levels = 2048.0; // +/- 2048
            double q = std::floor (s * levels + 0.5);

            // Simulation du defaut de bit de poids fort (MSB glitch au passage par zero des DAC 1985)
            int intCode = static_cast<int> (q);
            if (intCode == 0 || intCode == -1)
                q += 0.18;

            heldSample = static_cast<float> (q / levels);
        }

        // Filtre de reconstruction de sortie analogique 5e ordre (12.5 kHz)
        double recon = static_cast<double> (reconstructFilter.process (heldSample));

        // Desaccentuation analogique symetrique (retablit l'equilibre tonal tout en reduisant le souffle de quantification)
        double deEmphLP = deEmphasisLP.processLP (recon);
        double out = deEmphLP + 0.606 * (recon - deEmphLP);

        return static_cast<float> (out);
    }

    // Troncature ALU 16-bit du processeur Yamaha YM3804 dans les boucles de feedback DSP
    static inline float ym3804Truncate (float x)
    {
        const float scale = 32768.0f;
        return std::trunc (x * scale) / scale;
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
