#!/usr/bin/env bash
set -euo pipefail

if [[ ! -f "PluginProcessor.cpp" ]]; then
    echo "Erreur : PluginProcessor.cpp introuvable dans $(pwd)."
    exit 1
fi

cp PluginProcessor.cpp PluginProcessor.cpp.bak

python3 - <<'PY'
import re

with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

# 1. Valeurs usine du preset 17 (0.80 Hz, 70%, 50% balance)
code, n1 = re.subn(
    r'\{\s*"17 SYMPHONIC"\s*,\s*PresetCategory::Symphonic\s*,[^}]+\}',
    '{ "17 SYMPHONIC",      PresetCategory::Symphonic,    0.035f, 0.700f, 0.50f }',
    code,
    count=1
)
assert n1 == 1, "Ligne preset 17 SYMPHONIC introuvable"

# 2. Plage LCD 0.10 Hz - 20.00 Hz pour Symphonic
code, n2 = re.subn(
    r'case PresetCategory::Symphonic:\s*return "MOD FREQ: " \+ juce::String\(0\.10f \+ value \* 3\.90f, 2\) \+ " Hz";',
    'case PresetCategory::Symphonic:\n                return "MOD FREQ: " + juce::String(0.10f + value * 19.90f, 2) + " Hz";',
    code,
    count=1
)
assert n2 == 1, "Case LCD Symphonic introuvable"

# 3. Moteur DSP Symphonic calibre (2.2 / 5.4 / 8.9 ms + sommation mono en entree)
new_symphonic = """    else if (cat == PresetCategory::Symphonic)
    {
        float modHz = 0.10f + p1 * 19.90f;
        float depthSamples = static_cast<float>(((0.4f + p2 * 5.2f) / 1000.0) * currentSampleRate);
        const float baseDelaysMs[3] = { 2.2f, 5.4f, 8.9f };
        float baseDelaysSamples[3];
        for (int v = 0; v < 3; ++v) baseDelaysSamples[v] = static_cast<float>((baseDelaysMs[v] / 1000.0) * currentSampleRate);

        float phaseInc = static_cast<float>(modHz / currentSampleRate);
        auto triangleLFO = [](float ph) -> float { ph -= std::floor(ph); return 1.0f - 4.0f * std::abs(ph - 0.5f); };
        if (lfoPhase >= 1.0f) lfoPhase -= std::floor(lfoPhase);

        for (int i = 0; i < numSamples; ++i)
        {
            lfoPhase += phaseInc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
            float tri[3] = { triangleLFO(lfoPhase), triangleLFO(lfoPhase + 0.3333333f), triangleLFO(lfoPhase + 0.6666667f) };

            float monoIn = (totalNumOutputChannels > 1)
                         ? 0.5f * (buffer.getSample(0, i) + buffer.getSample(1, i))
                         : buffer.getSample(0, i);

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float sign = (ch == 0) ? 1.0f : -1.0f;
                float v0 = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelaysSamples[0] + (tri[0] * sign * 0.5f + 0.5f) * depthSamples));
                float v1 = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelaysSamples[1] + (tri[1] * sign * 0.5f + 0.5f) * depthSamples));
                float v2 = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelaysSamples[2] + (tri[2] * sign * 0.5f + 0.5f) * depthSamples));
                float wetSample = v0 * 0.35f + v1 * 0.42f + v2 * 0.35f;
                dlyPtr[delayWritePosition] = monoIn + wetSample * 0.14f;
                chPtr[i] = wetSample;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::PitchChange)"""

code, n3 = re.subn(
    r'    else if \(cat == PresetCategory::Symphonic\).*?    else if \(cat == PresetCategory::PitchChange\)',
    new_symphonic,
    code,
    count=1,
    flags=re.DOTALL
)
assert n3 == 1, "Bloc DSP Symphonic introuvable"

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(code)

print("SUCCES : Preset 17 SYMPHONIC calibre aux specifications d'usine Yamaha SPX90 !")
PY
