#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==============================================================================
// SPX90LookAndFeel
// ==============================================================================
SPX90LookAndFeel::SPX90LookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1a1d24));
    setColour (juce::ComboBox::textColourId,       juce::Colours::white);
    setColour (juce::ComboBox::outlineColourId,    juce::Colour (0xff4a5160));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1e222b));
    setColour (juce::PopupMenu::textColourId,       juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff5c8a2f));
}

void SPX90LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, const float rotaryStartAngle,
                                         const float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    float cx = bounds.getCentreX();
    float cy = bounds.getCentreY();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (cx - radius + 1.5f, cy - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff232730));
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour (0xff5c6475));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.4f);

    float innerR = radius * 0.74f;
    g.setColour (juce::Colour (0xff16191f));
    g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

    juce::Path pointer;
    float pLen = innerR * 0.85f;
    float pThick = juce::jmax (2.0f, radius * 0.11f);
    pointer.addRoundedRectangle (-pThick * 0.5f, -pLen, pThick, pLen * 0.75f, 1.0f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void SPX90LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                             const juce::Colour& backgroundColour,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown)
{
    auto b = button.getLocalBounds().toFloat().reduced (1.0f);
    auto col = backgroundColour;
    if (shouldDrawButtonAsDown) col = col.darker (0.25f);
    else if (shouldDrawButtonAsHighlighted) col = col.brighter (0.12f);

    g.setColour (col);
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (juce::Colour (0xff121418));
    g.drawRoundedRectangle (b, 4.0f, 1.5f);
}

// ==============================================================================
// SPX90LevelMeter
// ==============================================================================
SPX90LevelMeter::SPX90LevelMeter (const juce::String& titleText) : title (titleText) {}

void SPX90LevelMeter::setLevels (float newLevelL, float newLevelR)
{
    if (std::abs (levelL - newLevelL) > 0.002f || std::abs (levelR - newLevelR) > 0.002f)
    {
        levelL = newLevelL;
        levelR = newLevelR;
        repaint();
    }
}

void SPX90LevelMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff12151a));
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (juce::Colour (0xff3f4654));
    g.drawRoundedRectangle (b, 5.0f, 1.2f);

    float scale = b.getHeight() / 184.0f;
    g.setColour (juce::Colour (0xffb0b8c8));
    g.setFont (juce::Font (8.5f * scale, juce::Font::bold));
    g.drawText (title, b.removeFromTop (18.0f * scale), juce::Justification::centred);

    auto area = b.reduced (8.0f * scale, 4.0f * scale);
    int numSegs = 10;
    float gap = 2.5f * scale;
    float segH = (area.getHeight() - gap * (numSegs - 1)) / numSegs;
    float colW = (area.getWidth() - 6.0f * scale) * 0.5f;

    float dbL = juce::Decibels::gainToDecibels (levelL, -48.0f);
    float dbR = juce::Decibels::gainToDecibels (levelR, -48.0f);
    const float thresholds[10] = { 0.0f, -3.0f, -6.0f, -9.0f, -12.0f, -16.0f, -20.0f, -26.0f, -32.0f, -40.0f };

    for (int i = 0; i < numSegs; ++i)
    {
        float y = area.getY() + i * (segH + gap);
        juce::Colour onCol  = (i == 0) ? juce::Colour (0xffe74c3c) : (i <= 2 ? juce::Colour (0xfff1c40f) : juce::Colour (0xff2ecc71));
        juce::Colour offCol = onCol.withMultipliedBrightness (0.20f);

        g.setColour (dbL >= thresholds[i] ? onCol : offCol);
        g.fillRoundedRectangle (area.getX(), y, colW, segH, 1.5f);

        g.setColour (dbR >= thresholds[i] ? onCol : offCol);
        g.fillRoundedRectangle (area.getRight() - colW, y, colW, segH, 1.5f);
    }
}

// ==============================================================================
// SPX90PushButton
// ==============================================================================
SPX90PushButton::SPX90PushButton (const juce::String& name, juce::Colour ledCol)
    : juce::TextButton (name), ledColor (ledCol) {}

void SPX90PushButton::paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    float scale = b.getHeight() / 38.0f;

    juce::Colour bodyCol = juce::Colour (0xff464f5e);
    if (shouldDrawButtonAsDown) bodyCol = bodyCol.darker (0.25f);
    else if (shouldDrawButtonAsHighlighted) bodyCol = bodyCol.brighter (0.12f);

    g.setColour (bodyCol);
    g.fillRoundedRectangle (b, 4.0f * scale);
    g.setColour (juce::Colour (0xff121418));
    g.drawRoundedRectangle (b, 4.0f * scale, 1.4f);

    bool isOn = getToggleState() || shouldDrawButtonAsDown;
    float ledW = 20.0f * scale;
    float ledH = 4.5f * scale;
    juce::Rectangle<float> ledRect (b.getCentreX() - ledW * 0.5f, b.getY() + 5.0f * scale, ledW, ledH);
    g.setColour (isOn ? ledColor : ledColor.withMultipliedBrightness (0.22f));
    g.fillRoundedRectangle (ledRect, 1.5f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (10.5f * scale, juce::Font::bold));
    g.drawText (getButtonText(), b.withTrimmedTop (11.0f * scale), juce::Justification::centred);
}

// ==============================================================================
// SPX90_DSPAudioProcessorEditor
// ==============================================================================
SPX90_DSPAudioProcessorEditor::SPX90_DSPAudioProcessorEditor (SPX90_DSPAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&customLookAndFeel);

    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    auto setupKnob = [this](juce::Slider& knob, juce::Label& label, const juce::String& text)
    {
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (knob);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffd0d7e5));
        label.setFont (juce::Font (11.5f, juce::Font::bold));
        addAndMakeVisible (label);
    };

    setupKnob (inputGainKnob,  inputLabel,  "INPUT");
    setupKnob (outputGainKnob, outputLabel, "OUTPUT");
    setupKnob (param1Knob,     param1Label, "PARAM 1");
    setupKnob (param2Knob,     param2Label, "PARAM 2");
    setupKnob (balanceKnob,    balanceLabel,"BALANCE");

    const auto& presets = SPX90_DSPAudioProcessor::getPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
        presetSelector.addItem (presets[(size_t) i].name, i + 1);
    addAndMakeVisible (presetSelector);

    paramSelectButton.onClick = [this]()
    {
        isAboutScrolling = false;
        selectedParamPage = (selectedParamPage + 1) % 4;
        lcdLine2 = audioProcessor.getActiveParamPageSummary (selectedParamPage);
        lcdTimeoutCounter = 75;
        repaint();
    };
    addAndMakeVisible (paramSelectButton);

    triggerButton.onClick = [this]()
    {
        isAboutScrolling = false;
        audioProcessor.triggerManualEnvelope();
        int presetIdx = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("PRESET"));
        lcdLine2 = (presetIdx == 20 || presetIdx == 21) ? "FREEZE TRIGGERED!" : "GATE TRIGGERED!";
        lcdTimeoutCounter = 45;
        repaint();
    };
    addAndMakeVisible (triggerButton);

    bypassButton.setClickingTogglesState (true);
    addAndMakeVisible (bypassButton);

    bit12Button.setClickingTogglesState (true);
    addAndMakeVisible (bit12Button);

    inputGainAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (audioProcessor.apvts, "INPUT_GAIN",    inputGainKnob);
    outputGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (audioProcessor.apvts, "OUTPUT_GAIN",   outputGainKnob);
    param1Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (audioProcessor.apvts, "PARAM_1",       param1Knob);
    param2Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (audioProcessor.apvts, "PARAM_2",       param2Knob);
    balanceAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (audioProcessor.apvts, "BALANCE",       balanceKnob);
    presetAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "PRESET",        presetSelector);
    bypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (audioProcessor.apvts, "BYPASS",        bypassButton);
    bit12Attachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (audioProcessor.apvts, "VINTAGE_12BIT", bit12Button);

    audioProcessor.apvts.addParameterListener ("INPUT_GAIN",    this);
    audioProcessor.apvts.addParameterListener ("OUTPUT_GAIN",   this);
    audioProcessor.apvts.addParameterListener ("PARAM_1",       this);
    audioProcessor.apvts.addParameterListener ("PARAM_2",       this);
    audioProcessor.apvts.addParameterListener ("BALANCE",       this);
    audioProcessor.apvts.addParameterListener ("PRESET",        this);
    audioProcessor.apvts.addParameterListener ("BYPASS",        this);
    audioProcessor.apvts.addParameterListener ("VINTAGE_12BIT", this);

    updateLCDDisplay();

    setResizable (true, true);
    setResizeLimits (920, 220, 1840, 440);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio (920.0 / 220.0);

    float savedScale = juce::jlimit (1.0f, 2.0f, audioProcessor.uiScaleFactor.load());
    setSize (juce::roundToInt (920.0f * savedScale), juce::roundToInt (220.0f * savedScale));

    startTimerHz (30);
}

SPX90_DSPAudioProcessorEditor::~SPX90_DSPAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.apvts.removeParameterListener ("INPUT_GAIN",    this);
    audioProcessor.apvts.removeParameterListener ("OUTPUT_GAIN",   this);
    audioProcessor.apvts.removeParameterListener ("PARAM_1",       this);
    audioProcessor.apvts.removeParameterListener ("PARAM_2",       this);
    audioProcessor.apvts.removeParameterListener ("BALANCE",       this);
    audioProcessor.apvts.removeParameterListener ("PRESET",        this);
    audioProcessor.apvts.removeParameterListener ("BYPASS",        this);
    audioProcessor.apvts.removeParameterListener ("VINTAGE_12BIT", this);
    setLookAndFeel (nullptr);
}

void SPX90_DSPAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float newValue)
{
    isAboutScrolling = false;
    juce::MessageManager::callAsync ([this, parameterID, newValue]()
    {
        if (parameterID == "PRESET")
        {
            updateLCDDisplay();
            lcdTimeoutCounter = 0;
        }
        else
        {
            updateLCDDisplay();
            lcdLine2 = audioProcessor.formatParameterForLCD (parameterID, newValue);
            lcdTimeoutCounter = 60;
        }
        repaint();
    });
}

void SPX90_DSPAudioProcessorEditor::updateLCDDisplay()
{
    int idx = static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("PRESET"));
    const auto& presets = SPX90_DSPAudioProcessor::getPresets();
    if (idx >= 0 && idx < (int) presets.size())
    {
        lcdLine1 = presets[(size_t) idx].name;
    }
    if (lcdTimeoutCounter == 0 && !isAboutScrolling)
        lcdLine2 = audioProcessor.getActiveParamPageSummary (selectedParamPage);
}

void SPX90_DSPAudioProcessorEditor::timerCallback()
{
    inputMeter.setLevels  (audioProcessor.inputLevelL.load(),  audioProcessor.inputLevelR.load());
    outputMeter.setLevels (audioProcessor.outputLevelL.load(), audioProcessor.outputLevelR.load());

    if (isAboutScrolling)
    {
        const juce::String fullBanner = "                    *** SPX90_DSP v2.1.1 - GITHUB: LGPROD-AUDIO - LICENCE GNU GPLV3 - DECEMBRE 2026 ***                    ";
        const int windowWidth = 22;
        int charOffset = aboutScrollTick / 3;

        if (charOffset + windowWidth <= fullBanner.length())
        {
            lcdLine2 = fullBanner.substring (charOffset, charOffset + windowWidth);
            aboutScrollTick++;
            repaint();
        }
        else
        {
            isAboutScrolling = false;
            aboutScrollTick = 0;
            updateLCDDisplay();
            repaint();
        }
    }
    else if (lcdTimeoutCounter > 0)
    {
        lcdTimeoutCounter--;
        if (lcdTimeoutCounter == 0)
        {
            updateLCDDisplay();
            repaint();
        }
    }
}

void SPX90_DSPAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    const float uiScale = (float) getWidth() / 920.0f;
    auto pos = event.position / uiScale;

    juce::Rectangle<float> logoZone (112.0f, 12.0f, 176.0f, 100.0f);
    if (logoZone.contains (pos))
    {
        isAboutScrolling = true;
        aboutScrollTick = 0;
        lcdTimeoutCounter = 0;
        repaint();
    }
}

void SPX90_DSPAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float uiScale = (float) getWidth() / 920.0f;
    g.saveState();
    g.addTransform (juce::AffineTransform::scale (uiScale));

    g.fillAll (juce::Colour (0xff2c3038));

    g.setColour (juce::Colour (0xff1a1d22));
    g.fillRect (0.0f, 0.0f, 26.0f, 220.0f);
    g.fillRect (920.0f - 26.0f, 0.0f, 26.0f, 220.0f);

    g.setColour (juce::Colour (0xff0d0f12));
    for (float x : { 7.0f, 920.0f - 19.0f })
    {
        g.fillRoundedRectangle (x, 26.0f, 12.0f, 22.0f, 5.0f);
        g.fillRoundedRectangle (x, 220.0f - 48.0f, 12.0f, 22.0f, 5.0f);
    }

    g.setColour (juce::Colour (0xff484f5c));
    g.drawRect (26.0f, 4.0f, 920.0f - 52.0f, 212.0f, 1.5f);

    // Logo YAMAHA + SPX90
    float logoCx = 132.0f;
    float logoCy = 34.0f;
    float logoR  = 11.0f;
    g.setColour (juce::Colours::white);
    g.drawEllipse (logoCx - logoR, logoCy - logoR, logoR * 2.0f, logoR * 2.0f, 1.5f);

    for (int i = 0; i < 3; ++i)
    {
        float ang = i * juce::MathConstants<float>::twoPi / 3.0f;
        juce::Path fork;
        fork.startNewSubPath (0.0f, 2.0f);
        fork.lineTo (0.0f, -9.0f);
        fork.startNewSubPath (-2.2f, -3.5f);
        fork.lineTo (-2.2f, -8.5f);
        fork.startNewSubPath (2.2f, -3.5f);
        fork.lineTo (2.2f, -8.5f);
        g.strokePath (fork, juce::PathStrokeType (1.2f), juce::AffineTransform::rotation (ang).translated (logoCx, logoCy));
    }

    g.setFont (juce::Font (15.5f, juce::Font::bold));
    g.drawText ("YAMAHA", 148.0f, 22.0f, 120.0f, 24.0f, juce::Justification::centredLeft);

    g.setFont (juce::Font (26.0f, juce::Font::bold));
    g.drawText ("SPX90", 118.0f, 46.0f, 155.0f, 30.0f, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff9aa3b2));
    g.setFont (juce::Font (8.5f, juce::Font::bold));
    g.drawText ("DIGITAL SOUND PROCESSOR", 118.0f, 76.0f, 165.0f, 14.0f, juce::Justification::centredLeft);

    // Ecran LCD vert retro-eclaire
    auto lcdBezel = juce::Rectangle<float> (296.0f, 16.0f, 294.0f, 78.0f);
    g.setColour (juce::Colour (0xff12151a));
    g.fillRoundedRectangle (lcdBezel, 6.0f);
    g.setColour (juce::Colour (0xff4e5666));
    g.drawRoundedRectangle (lcdBezel, 6.0f, 1.5f);

    auto lcdScreen = lcdBezel.reduced (6.0f);
    g.setColour (juce::Colour (0xff78b833));
    g.fillRoundedRectangle (lcdScreen, 3.0f);

    g.setColour (juce::Colour (0xff132606));
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 19.0f, juce::Font::bold));
    g.drawText (lcdLine1, lcdScreen.withHeight (34.0f).reduced (8.0f, 2.0f), juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff1b3609));
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 15.5f, juce::Font::bold));
    g.drawText (lcdLine2, lcdScreen.withTrimmedTop (34.0f).reduced (8.0f, 2.0f), juce::Justification::centredLeft);

    // Graduations serigraphiees autour des 5 potentiometres
    auto drawKnobScale = [&g, uiScale](const juce::Slider& knob, int styleType)
    {
        auto b = knob.getBounds().toFloat() / uiScale;
        if (b.isEmpty()) return;

        float cx = b.getCentreX();
        float cy = b.getCentreY();
        float baseR = (juce::jmin (b.getWidth(), b.getHeight()) * 0.5f) - 2.0f;

        const float startAng = juce::degreesToRadians (225.0f);
        const float endAng   = juce::degreesToRadians (495.0f);

        g.setColour (juce::Colour (0xffc8d0de));
        g.setFont (juce::Font (7.5f, juce::Font::bold));

        int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            float norm = (float) i / (float) (numTicks - 1);
            float ang = startAng + norm * (endAng - startAng);
            bool isMajor = (i == 0 || i == 5 || i == 10);

            float r1 = baseR + 2.5f;
            float r2 = baseR + (isMajor ? 6.5f : 4.5f);

            float s = std::sin (ang);
            float c = -std::cos (ang);
            g.drawLine (cx + s * r1, cy + c * r1, cx + s * r2, cy + c * r2, isMajor ? 1.3f : 0.9f);

            if (isMajor)
            {
                juce::String lbl;
                if (styleType == 0)      lbl = (i == 0) ? "-24" : (i == 5 ? "0" : "+24");
                else if (styleType == 1) lbl = (i == 0) ? "0"   : (i == 5 ? "5" : "10");
                else                     lbl = (i == 0) ? "D"   : (i == 5 ? "50" : "E");

                float tr = baseR + 12.5f;
                auto txtBox = juce::Rectangle<float> (cx + s * tr - 11.0f, cy + c * tr - 5.0f, 22.0f, 10.0f);
                g.drawText (lbl, txtBox, juce::Justification::centred);
            }
        }
    };

    drawKnobScale (inputGainKnob,  0);
    drawKnobScale (outputGainKnob, 0);
    drawKnobScale (param1Knob,     1);
    drawKnobScale (param2Knob,     1);
    drawKnobScale (balanceKnob,    2);

    g.restoreState();
}

void SPX90_DSPAudioProcessorEditor::resized()
{
    const float uiScale = (float) getWidth() / 920.0f;
    audioProcessor.uiScaleFactor.store (uiScale);

    auto sRect = [uiScale](float x, float y, float w, float h)
    {
        return juce::Rectangle<float> (x * uiScale, y * uiScale, w * uiScale, h * uiScale).toNearestInt();
    };

    const float baseW = 920.0f;
    const float baseH = 220.0f;
    const float margin = 34.0f;
    const float meterW = 64.0f;
    const float meterH = 184.0f;
    const float meterY = (baseH - meterH) * 0.5f;

    inputMeter.setBounds  (sRect (margin, meterY, meterW, meterH));
    outputMeter.setBounds (sRect (baseW - margin - meterW, meterY, meterW, meterH));

    const float knobSize = 54.0f;
    const float knobY = 120.0f;

    inputGainKnob.setBounds (sRect (margin + meterW + 18.0f, knobY, knobSize, knobSize));
    inputLabel.setBounds    (sRect (margin + meterW + 12.0f, knobY + knobSize + 2.0f, knobSize + 12.0f, 18.0f));

    const float outKnobX = baseW - margin - meterW - 18.0f - knobSize;
    outputGainKnob.setBounds (sRect (outKnobX, knobY, knobSize, knobSize));
    outputLabel.setBounds    (sRect (outKnobX - 6.0f, knobY + knobSize + 2.0f, knobSize + 12.0f, 18.0f));

    const float rightPanelX = 606.0f;
    presetSelector.setBounds (sRect (rightPanelX, 18.0f, 196.0f, 26.0f));

    const float btnW = 62.0f;
    const float btnH = 38.0f;
    const float btnY = 54.0f;
    paramSelectButton.setBounds (sRect (rightPanelX, btnY, btnW, btnH));
    triggerButton.setBounds     (sRect (rightPanelX + btnW + 5.0f, btnY, btnW, btnH));
    bypassButton.setBounds      (sRect (rightPanelX + (btnW + 5.0f) * 2.0f, btnY, btnW, btnH));
    bit12Button.setBounds       (sRect (rightPanelX, 134.0f, btnW, 36.0f));

    const float centerStartX = 298.0f;
    const float spacing = 98.0f;

    param1Knob.setBounds  (sRect (centerStartX, knobY, knobSize, knobSize));
    param1Label.setBounds (sRect (centerStartX - 8.0f, knobY + knobSize + 2.0f, knobSize + 16.0f, 18.0f));

    param2Knob.setBounds  (sRect (centerStartX + spacing, knobY, knobSize, knobSize));
    param2Label.setBounds (sRect (centerStartX + spacing - 8.0f, knobY + knobSize + 2.0f, knobSize + 16.0f, 18.0f));

    balanceKnob.setBounds  (sRect (centerStartX + spacing * 2.0f, knobY, knobSize, knobSize));
    balanceLabel.setBounds (sRect (centerStartX + spacing * 2.0f - 8.0f, knobY + knobSize + 2.0f, knobSize + 16.0f, 18.0f));

    juce::Font labelFont (11.5f * uiScale, juce::Font::bold);
    for (auto* lbl : { &inputLabel, &outputLabel, &param1Label, &param2Label, &balanceLabel })
        lbl->setFont (labelFont);
}
