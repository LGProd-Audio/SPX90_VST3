#!/usr/bin/env bash
set -euo pipefail

if [[ ! -f "PluginEditor.cpp" ]]; then
    echo "Erreur : PluginEditor.cpp introuvable dans $(pwd)."
    exit 1
fi

cp PluginEditor.cpp PluginEditor.cpp.bak

python3 - <<'PY'
import re

with open("PluginEditor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

new_paint = """void SPX90_DSPAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff2c3038));

    g.setColour (juce::Colour (0xff1c1f24));
    g.fillRect (0, 0, 26, getHeight());
    g.fillRect (getWidth() - 26, 0, 26, getHeight());

    g.setColour (juce::Colour (0xff0e1013));
    g.fillRoundedRectangle (6.0f, 22.0f, 14.0f, 8.0f, 4.0f);
    g.fillRoundedRectangle (6.0f, (float)getHeight() - 30.0f, 14.0f, 8.0f, 4.0f);
    g.fillRoundedRectangle ((float)getWidth() - 20.0f, 22.0f, 14.0f, 8.0f, 4.0f);
    g.fillRoundedRectangle ((float)getWidth() - 20.0f, (float)getHeight() - 30.0f, 14.0f, 8.0f, 4.0f);

    // Logo YAMAHA SPX90 (x = 110..282)
    float logoAreaX = 110.0f;
    float logoAreaY = 18.0f;
    float emblemRadius = 11.0f;
    float emblemCX = logoAreaX + emblemRadius;
    float emblemCY = logoAreaY + 13.0f;

    g.setColour (juce::Colours::white);
    g.drawEllipse (emblemCX - emblemRadius, emblemCY - emblemRadius,
                   emblemRadius * 2.0f, emblemRadius * 2.0f, 1.4f);

    for (int f = 0; f < 3; ++f)
    {
        float forkAngle = f * (juce::MathConstants<float>::twoPi / 3.0f);
        juce::Path fork;
        fork.startNewSubPath (0.0f, 2.0f);
        fork.lineTo (0.0f, -emblemRadius + 2.0f);
        fork.startNewSubPath (-1.8f, -3.5f);
        fork.lineTo (-1.8f, -emblemRadius + 3.0f);
        fork.startNewSubPath (1.8f, -3.5f);
        fork.lineTo (1.8f, -emblemRadius + 3.0f);
        fork.applyTransform (juce::AffineTransform::rotation (forkAngle).translated (emblemCX, emblemCY));
        g.strokePath (fork, juce::PathStrokeType (1.1f));
    }

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (17.5f, juce::Font::bold));
    g.drawText ("YAMAHA", (int)(emblemCX + emblemRadius + 6.0f), (int)logoAreaY + 2, 130, 22,
                juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xffe6e9ef));
    g.setFont (juce::Font (23.0f, juce::Font::bold));
    g.drawText ("SPX90", (int)logoAreaX, (int)logoAreaY + 28, 170, 26,
                juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff9aa3b2));
    g.setFont (juce::Font (8.8f, juce::Font::bold));
    g.drawText ("DIGITAL SOUND PROCESSOR", (int)logoAreaX, (int)logoAreaY + 54, 172, 14,
                juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff4c5361));
    g.drawHorizontalLine ((int)logoAreaY + 72, logoAreaX, 278.0f);

    // Graduations autour des 5 potentiometres
    auto drawKnobScale = [&g](const juce::Slider& knob, int styleType)
    {
        auto b = knob.getBounds().toFloat();
        if (b.isEmpty()) return;

        float cx = b.getCentreX();
        float cy = b.getCentreY();
        float baseR = (juce::jmin (b.getWidth(), b.getHeight()) * 0.5f) - 2.0f;
        const float startRad = juce::degreesToRadians (-135.0f);
        const float endRad   = juce::degreesToRadians (135.0f);

        g.setFont (juce::Font (8.2f, juce::Font::bold));

        for (int step = 0; step <= 10; ++step)
        {
            float norm = (float)step / 10.0f;
            float angle = startRad + norm * (endRad - startRad);
            bool isMajor = (step % 2 == 0) || (step == 5);

            float innerR = baseR + 1.5f;
            float outerR = baseR + (isMajor ? 5.5f : 3.5f);
            float sinA = std::sin (angle);
            float cosA = -std::cos (angle);

            g.setColour (isMajor ? juce::Colour (0xffd5dbe5) : juce::Colour (0xff7c8594));
            g.drawLine (cx + sinA * innerR, cy + cosA * innerR,
                        cx + sinA * outerR, cy + cosA * outerR,
                        isMajor ? 1.3f : 0.9f);

            juce::String labelStr;
            if (styleType == 0 && step % 2 == 0)
                labelStr = juce::String (step);
            else if (styleType == 1)
                labelStr = (step == 0) ? "D" : ((step == 5) ? "5" : ((step == 10) ? "E" : ""));
            else if (styleType == 2 && (step == 0 || step == 5 || step == 10))
                labelStr = juce::String (step);

            if (labelStr.isNotEmpty())
            {
                float textR = baseR + 12.5f;
                float tx = cx + sinA * textR;
                float ty = cy + cosA * textR;
                g.setColour (juce::Colour (0xffcfd6e0));
                g.drawText (labelStr,
                            juce::Rectangle<float> (tx - 9.0f, ty - 6.0f, 18.0f, 12.0f),
                            juce::Justification::centred, false);
            }
        }
    };

    drawKnobScale (inputGainKnob,  0);
    drawKnobScale (outputGainKnob, 0);
    drawKnobScale (param1Knob,     2);
    drawKnobScale (param2Knob,     2);
    drawKnobScale (balanceKnob,    1);

    // Ecran LCD vert retro-eclaire
    juce::Rectangle<float> lcdBezel (290.0f, 18.0f, 300.0f, 76.0f);
    g.setColour (juce::Colour (0xff141619));
    g.fillRoundedRectangle (lcdBezel, 6.0f);

    juce::Rectangle<float> lcdScreen = lcdBezel.reduced (6.0f);
    g.setColour (juce::Colour (0xff78b833));
    g.fillRoundedRectangle (lcdScreen, 3.0f);

    g.setColour (juce::Colour (0xff132606));
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 17.0f, juce::Font::bold));
    g.drawText (lcdLine1, lcdScreen.removeFromTop (30.0f).reduced (8.0f, 2.0f), juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 15.5f, juce::Font::bold));
    g.drawText (lcdLine2, lcdScreen.reduced (8.0f, 2.0f), juce::Justification::centredLeft);
}

void SPX90_DSPAudioProcessorEditor::resized()"""

pattern = re.compile(
    r'void SPX90_DSPAudioProcessorEditor::paint \(juce::Graphics& g\).*?void SPX90_DSPAudioProcessorEditor::resized\(\)',
    re.DOTALL
)
if not pattern.search(code):
    raise RuntimeError("Methode paint() introuvable dans PluginEditor.cpp")

code = pattern.sub(new_paint, code, count=1)

# Ajustement propre de la taille des potentiometres pour laisser place aux graduations
code = code.replace("int knobSize = 60;\n    int knobY = 116;", "int knobSize = 54;\n    int knobY = 120;", 1)

with open("PluginEditor.cpp", "w", encoding="utf-8") as f:
    f.write(code)

print("SUCCES : Logo YAMAHA SPX90 et graduations ajoutes dans PluginEditor.cpp !")
PY
