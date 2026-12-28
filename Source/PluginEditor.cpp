#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==============================================================================
// SPX90LedMeter : 10 LEDs par canal (Vertes, Jaunes, Rouges)
// ==============================================================================
SPX90LedMeter::SPX90LedMeter(const juce::String& labelText) : title(labelText)
{
}

void SPX90LedMeter::setLevels(float leftLinear, float rightLinear)
{
    float targetDbL = juce::Decibels::gainToDecibels(leftLinear, -60.0f);
    float targetDbR = juce::Decibels::gainToDecibels(rightLinear, -60.0f);

    levelDbL = (targetDbL > levelDbL) ? targetDbL : (levelDbL * 0.85f + targetDbL * 0.15f);
    levelDbR = (targetDbR > levelDbR) ? targetDbR : (levelDbR * 0.85f + targetDbR * 0.15f);
    repaint();
}

void SPX90LedMeter::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour(juce::Colour(0xff111317));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(juce::Colour(0xff3a3f4b));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.drawText(title, bounds.removeFromTop(18.0f), juce::Justification::centred);

    const float thresholds[10] = { -36.0f, -24.0f, -18.0f, -12.0f, -9.0f, -6.0f, -3.0f, 0.0f, 3.0f, 6.0f };

    auto meterArea = bounds.reduced(8.0f, 4.0f);
    float colWidth = (meterArea.getWidth() - 6.0f) * 0.5f;
    float ledHeight = (meterArea.getHeight() - 9.0f * 3.0f) / 10.0f;

    for (int ch = 0; ch < 2; ++ch)
    {
        float currentDb = (ch == 0) ? levelDbL : levelDbR;
        float xPos = meterArea.getX() + ch * (colWidth + 6.0f);

        for (int i = 0; i < 10; ++i)
        {
            int drawIdx = 9 - i;
            float yPos = meterArea.getY() + drawIdx * (ledHeight + 3.0f);
            juce::Rectangle<float> ledRect(xPos, yPos, colWidth, ledHeight);

            bool isLit = (currentDb >= thresholds[i]);

            juce::Colour ledColor;
            if (i < 6)
                ledColor = isLit ? juce::Colour(0xff2ecc71) : juce::Colour(0xff133822);
            else if (i < 8)
                ledColor = isLit ? juce::Colour(0xfff1c40f) : juce::Colour(0xff3d3208);
            else
                ledColor = isLit ? juce::Colour(0xffe74c3c) : juce::Colour(0xff3b1410);

            g.setColour(ledColor);
            g.fillRoundedRectangle(ledRect, 1.5f);
        }
    }
}

// ==============================================================================
// SPX90PushButton : Touche rectangulaire avec LED rectangulaire integree
// ==============================================================================
SPX90PushButton::SPX90PushButton(const juce::String& text, juce::Colour activeLedColor)
    : juce::TextButton(text), ledColour(activeLedColor)
{
}

void SPX90PushButton::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = getLocalBounds().toFloat();
    bool isActive = getToggleState() || shouldDrawButtonAsDown;

    juce::Colour baseCol = isActive ? juce::Colour(0xff3a4250) : juce::Colour(0xff464f5e);
    if (shouldDrawButtonAsHighlighted && !isActive)
        baseCol = baseCol.brighter(0.08f);

    g.setColour(baseCol);
    g.fillRoundedRectangle(bounds, 3.0f);

    g.setColour(juce::Colour(0xff181b20));
    g.drawRoundedRectangle(bounds, 3.0f, 1.5f);

    if (!shouldDrawButtonAsDown)
    {
        g.setColour(juce::Colours::white.withAlpha(0.15f));
        g.drawHorizontalLine(1, 2.0f, bounds.getWidth() - 2.0f);
    }

    juce::Rectangle<float> ledRect(bounds.getCentreX() - 9.0f, 4.0f, 18.0f, 4.0f);
    g.setColour(isActive ? ledColour : ledColour.darker(2.4f));
    g.fillRoundedRectangle(ledRect, 1.0f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.drawText(getButtonText(), bounds.withTrimmedTop(8.0f), juce::Justification::centred);
}

// ==============================================================================
// SPX90LookAndFeel : Potentiometres vintage
// ==============================================================================
void SPX90LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, const float rotaryStartAngle,
                                        const float rotaryEndAngle, juce::Slider&)
{
    auto radius = (float)juce::jmin(width / 2, height / 2) - 4.0f;
    auto centreX = (float)x + (float)width * 0.5f;
    auto centreY = (float)y + (float)height * 0.5f;
    auto rx = centreX - radius;
    auto ry = centreY - radius;
    auto rw = radius * 2.0f;
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colour(0xff232730));
    g.fillEllipse(rx, ry, rw, rw);

    g.setColour(juce::Colour(0xff5a6270));
    g.drawEllipse(rx, ry, rw, rw, 1.5f);

    g.setColour(juce::Colour(0xff181b20));
    g.fillEllipse(rx + 4.0f, ry + 4.0f, rw - 8.0f, rw - 8.0f);

    juce::Path p;
    auto pointerLength = radius * 0.72f;
    auto pointerThickness = 2.6f;
    p.addRectangle(-pointerThickness * 0.5f, -radius + 3.0f, pointerThickness, pointerLength);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

    g.setColour(juce::Colours::white);
    g.fillPath(p);
}

// ==============================================================================
// SPX90_DSPAudioProcessorEditor
// ==============================================================================
SPX90_DSPAudioProcessorEditor::SPX90_DSPAudioProcessorEditor (SPX90_DSPAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel(&spxLookAndFeel);

    auto setupKnob = [this](juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(slider);

        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::white);
        label.setFont(juce::Font(10.5f, juce::Font::bold));
        addAndMakeVisible(label);
    };

    setupKnob(inputGainKnob,  inputLabel,  "INPUT");
    setupKnob(outputGainKnob, outputLabel, "OUTPUT");
    setupKnob(param1Knob,     param1Label, "PARAM 1");
    setupKnob(param2Knob,     param2Label, "PARAM 2");
    setupKnob(balanceKnob,    balanceLabel,"BALANCE");

    for (auto* k : { &inputGainKnob, &outputGainKnob, &param1Knob, &param2Knob, &balanceKnob })
        k->setDoubleClickReturnValue (true, 0.5);
    refreshPresetComboBox();
    presetSelector.onChange = [this]()
    {
        int selId = presetSelector.getSelectedId();
        if (selId >= 1 && selId <= 99)
        {
            int targetIdx = selId - 1;
            int curIdx = juce::jlimit (0, 98, static_cast<int> (std::round (*audioProcessor.apvts.getRawParameterValue ("PRESET"))));
            if (targetIdx != curIdx)
            {
                if (auto* p = audioProcessor.apvts.getParameter ("PRESET"))
                    p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (targetIdx)));
            }
        }
    };
    addAndMakeVisible(presetSelector);



    bypassButton.setClickingTogglesState(true);
    addAndMakeVisible(bypassButton);

    bit12Button.setClickingTogglesState(true);
    addAndMakeVisible(bit12Button);

    monoSumButton.setClickingTogglesState(true);
    addAndMakeVisible(monoSumButton);

    storeButton.setClickingTogglesState (false);
    storeButton.onClick = [this]()
    {
        isAboutScrolling = false;
        if (! isStoreArmed)
        {
            isStoreArmed = true;
            storeButton.setToggleState (true, juce::dontSendNotification);
            pendingStoreSlot = audioProcessor.getNextAvailableUserSlot();
            lcdLine2 = "STORE -> MEM " + juce::String (pendingStoreSlot + 1) + " ?";
            lcdTimeoutCounter = 150;
            repaint();
        }
        else
        {
            int slotToSave = pendingStoreSlot;
            isStoreArmed = false;
            storeButton.setToggleState (false, juce::dontSendNotification);

            juce::String defaultName = audioProcessor.getPresetDisplayName (slotToSave).substring (3).trim();
            if (defaultName.startsWith ("USER:") || defaultName.startsWith ("[EMPTY"))
            {
                int cur = juce::jlimit (0, 98, static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("PRESET")));
                int baseIdx = (cur < 30) ? cur : audioProcessor.userPresets[(size_t) (cur - 30)].basePresetIndex;
                defaultName = SPX90_DSPAudioProcessor::getPresets()[(size_t) baseIdx].name.substring (3).trim();
            }

            auto* aw = new juce::AlertWindow ("STORE USER MEMORY " + juce::String (slotToSave + 1),
                                              "Entrez un nom court (14 caracteres max) :",
                                              juce::MessageBoxIconType::NoIcon);
            aw->addTextEditor ("presetName", defaultName, "Nom :");
            aw->addButton ("Enregistrer", 1, juce::KeyPress (juce::KeyPress::returnKey));
            aw->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));

            aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw, slotToSave] (int result)
            {
                std::unique_ptr<juce::AlertWindow> cleanup (aw);
                if (result == 1)
                {
                    juce::String chosen = aw->getTextEditorContents ("presetName");
                    audioProcessor.storeCurrentToUserSlot (slotToSave, chosen);
                    refreshPresetComboBox();
                    if (auto* p = audioProcessor.apvts.getParameter ("PRESET"))
                        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (slotToSave)));
                    lcdLine1 = audioProcessor.getPresetDisplayName (slotToSave);
                    lcdLine2 = "STORED IN MEM " + juce::String (slotToSave + 1) + "!";
                    lcdTimeoutCounter = 75;
                    repaint();
                }
            }));
        }
    };
    addAndMakeVisible (storeButton);

    paramSelectButton.setClickingTogglesState(false);
    paramSelectButton.onClick = [this]()
    {
        selectedParamPage = (selectedParamPage + 1) % 4;
        int presetIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("PRESET"));
        const auto& presetList = SPX90_DSPAudioProcessor::getPresets();
        lcdLine1 = presetList[juce::jlimit(0, (int)presetList.size() - 1, presetIdx)].name;
        lcdLine2 = audioProcessor.getActiveParamPageSummary(selectedParamPage);
        lcdTimeoutCounter = 90;
        repaint();
    };
    addAndMakeVisible(paramSelectButton);

    triggerButton.setClickingTogglesState(false);
    triggerButton.onClick = [this]()
    {
        if (selectedParamPage == 3 && lcdTimeoutCounter > 0)
        {
            if (auto* hifiParam = audioProcessor.apvts.getParameter("VINTAGE_12BIT"))
            {
                bool nextState = (*audioProcessor.apvts.getRawParameterValue("VINTAGE_12BIT") < 0.5f);
                hifiParam->setValueNotifyingHost(nextState ? 1.0f : 0.0f);
                lcdLine2 = nextState ? "MODE: MODERN HI-FI" : "MODE: VINTAGE 12-BIT";
                lcdTimeoutCounter = 90;
                repaint();
                return;
            }
        }
        audioProcessor.triggerManualEnvelope();
        int presetIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("PRESET"));
        lcdLine2 = (presetIdx == 20 || presetIdx == 21) ? "FREEZE TRIGGERED!" : "GATE TRIGGERED!";
        lcdTimeoutCounter = 45;
        repaint();
    };
    addAndMakeVisible(triggerButton);

    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);

    inputGainAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "INPUT_GAIN", inputGainKnob);
    outputGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "OUTPUT_GAIN", outputGainKnob);
    param1Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "PARAM_1", param1Knob);
    param2Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "PARAM_2", param2Knob);
    balanceAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "BALANCE", balanceKnob);
    bypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "BYPASS", bypassButton);
    bit12Attachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "VINTAGE_12BIT", bit12Button);
    monoSumAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "MONO_SUM", monoSumButton);

    audioProcessor.apvts.addParameterListener("INPUT_GAIN", this);
    audioProcessor.apvts.addParameterListener("OUTPUT_GAIN", this);
    audioProcessor.apvts.addParameterListener("PARAM_1", this);
    audioProcessor.apvts.addParameterListener("PARAM_2", this);
    audioProcessor.apvts.addParameterListener("BALANCE", this);
    audioProcessor.apvts.addParameterListener("BYPASS", this);
    audioProcessor.apvts.addParameterListener("PRESET", this);

    updateKnobLabelsForPreset();
    updateLCDDisplay();

    audioProcessor.apvts.addParameterListener("VINTAGE_12BIT", this);
    audioProcessor.apvts.addParameterListener("MONO_SUM", this);
    setResizable (true, true);
    setResizeLimits (920, 220, 1840, 440);
    getConstrainer()->setFixedAspectRatio (920.0 / 220.0);

    float savedScale = juce::jlimit(1.0f, 2.0f, audioProcessor.uiScaleFactor.load());

    setSize (juce::roundToInt(920.0f * savedScale), juce::roundToInt(220.0f * savedScale));
    startTimerHz (30);
}

SPX90_DSPAudioProcessorEditor::~SPX90_DSPAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.apvts.removeParameterListener("INPUT_GAIN", this);
    audioProcessor.apvts.removeParameterListener("OUTPUT_GAIN", this);
    audioProcessor.apvts.removeParameterListener("PARAM_1", this);
    audioProcessor.apvts.removeParameterListener("PARAM_2", this);
    audioProcessor.apvts.removeParameterListener("BALANCE", this);
    audioProcessor.apvts.removeParameterListener("BYPASS", this);
    audioProcessor.apvts.removeParameterListener("PRESET", this);
    audioProcessor.apvts.removeParameterListener("VINTAGE_12BIT", this);
    audioProcessor.apvts.removeParameterListener("MONO_SUM", this);
    setLookAndFeel(nullptr);
}

void SPX90_DSPAudioProcessorEditor::updateKnobLabelsForPreset()
{
    int rawIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("PRESET"));
    int presetIdx = (rawIdx < 30) ? rawIdx : audioProcessor.userPresets[(size_t) juce::jlimit(0, 68, rawIdx - 30)].basePresetIndex;
    const auto& presets = SPX90_DSPAudioProcessor::getPresets();
    PresetCategory cat = presets[juce::jlimit(0, (int)presets.size() - 1, presetIdx)].category;

    switch (cat)
    {
        case PresetCategory::Reverb:
            param1Label.setText("REV TIME", juce::dontSendNotification);
            param2Label.setText("PRE-DLY", juce::dontSendNotification);
            break;
        case PresetCategory::EarlyRef:
        case PresetCategory::GateReverb:
        case PresetCategory::ReverseGate:
            param1Label.setText("ROOM SIZE", juce::dontSendNotification);
            param2Label.setText("PRE-DLY", juce::dontSendNotification);
            break;
        case PresetCategory::Delay:
            param1Label.setText("DLY TIME", juce::dontSendNotification);
            param2Label.setText("FEEDBACK", juce::dontSendNotification);
            break;
        case PresetCategory::Freeze:
        {
            param1Label.setText("SMP TIME", juce::dontSendNotification);
            param2Label.setText((presetIdx == 20) ? "TRIG LVL" : "SMP PITCH", juce::dontSendNotification);
            break;
        }
        case PresetCategory::ModDelay:
            param1Label.setText("DLY TIME", juce::dontSendNotification);
            param2Label.setText("MOD DEPTH", juce::dontSendNotification);
            break;
        case PresetCategory::Chorus:
        case PresetCategory::StereoFlange:
        case PresetCategory::Tremolo:
        case PresetCategory::Phaser:
        case PresetCategory::Symphonic:
        case PresetCategory::AutoPan:
        case PresetCategory::Vibrato:
            param1Label.setText("MOD FREQ", juce::dontSendNotification);
            param2Label.setText("MOD DEPTH", juce::dontSendNotification);
            break;
        case PresetCategory::PitchChange:
            param1Label.setText("PITCH", juce::dontSendNotification);
            param2Label.setText("PTCH DLY", juce::dontSendNotification);
            break;
        case PresetCategory::NoiseGate:
            param1Label.setText("THRESH", juce::dontSendNotification);
            param2Label.setText("HOLD", juce::dontSendNotification);
            break;
        case PresetCategory::Compressor:
            param1Label.setText("THRESH", juce::dontSendNotification);
            param2Label.setText("RATIO", juce::dontSendNotification);
            break;
        case PresetCategory::ParametricEQ:
            param1Label.setText("FREQ", juce::dontSendNotification);
            param2Label.setText("GAIN", juce::dontSendNotification);
            break;
        case PresetCategory::Distortion:
            param1Label.setText("DRIVE", juce::dontSendNotification);
            param2Label.setText("TONE", juce::dontSendNotification);
            break;
        case PresetCategory::TriggeredPan:
            param1Label.setText("PAN SPD", juce::dontSendNotification);
            param2Label.setText("DEPTH", juce::dontSendNotification);
            break;
        case PresetCategory::FlangeGate:
            param1Label.setText("FLG FRQ", juce::dontSendNotification);
            param2Label.setText("GATE", juce::dontSendNotification);
            break;
    }
}


void SPX90_DSPAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float newValue)
{
    isAboutScrolling = false;

    if (parameterID == "PRESET")
    {
        int rawIdx = juce::jlimit (0, 98, static_cast<int> (std::round (newValue)));

        if (isStoreArmed && rawIdx >= 30)
        {
            pendingStoreSlot = rawIdx;
            juce::MessageManager::callAsync ([this, rawIdx]()
            {
                presetSelector.setSelectedId (rawIdx + 1, juce::dontSendNotification);
                lastDisplayedPresetIdx = rawIdx;
                lcdLine1 = audioProcessor.getPresetDisplayName (rawIdx);
                lcdLine2 = "STORE -> MEM " + juce::String (pendingStoreSlot + 1) + " ?";
                lcdTimeoutCounter = 150;
                repaint();
            });
            return;
        }

        juce::MessageManager::callAsync ([this, rawIdx]()
        {
            presetSelector.setSelectedId (rawIdx + 1, juce::dontSendNotification);
            lastDisplayedPresetIdx = rawIdx;

            if (rawIdx < 30)
            {
                const auto& presets = SPX90_DSPAudioProcessor::getPresets();
                const auto& currentPreset = presets[(size_t) rawIdx];
                if (auto* p1  = audioProcessor.apvts.getParameter ("PARAM_1"))  p1->setValueNotifyingHost (currentPreset.defaultParam1);
                if (auto* p2  = audioProcessor.apvts.getParameter ("PARAM_2"))  p2->setValueNotifyingHost (currentPreset.defaultParam2);
                if (auto* bal = audioProcessor.apvts.getParameter ("BALANCE"))  bal->setValueNotifyingHost (currentPreset.defaultBalance);
                lcdLine2 = "PROGRAM RECALLED";
            }
            else
            {
                bool loaded = audioProcessor.loadUserSlot (rawIdx);
                lcdLine2 = loaded ? "USER MEM RECALLED" : "EMPTY USER SLOT";
            }

            lcdLine1 = audioProcessor.getPresetDisplayName (rawIdx);
            updateKnobLabelsForPreset();
            lcdTimeoutCounter = 75;
            repaint();
        });
        return;
    }

    juce::MessageManager::callAsync ([this, parameterID, newValue]()
    {
        int rawIdx = juce::jlimit (0, 98, static_cast<int> (std::round (*audioProcessor.apvts.getRawParameterValue ("PRESET"))));
        lcdLine1 = audioProcessor.getPresetDisplayName (rawIdx);

        if (parameterID == "PARAM_1") selectedParamPage = 0;
        else if (parameterID == "PARAM_2") selectedParamPage = 1;
        else if (parameterID == "BALANCE") selectedParamPage = 2;

        lcdLine2 = audioProcessor.formatParameterForLCD (parameterID, newValue);
        lcdTimeoutCounter = 75;
        repaint();
    });
}

void SPX90_DSPAudioProcessorEditor::updateLCDDisplay()
{
    int rawIdx = juce::jlimit(0, 98, static_cast<int>(*audioProcessor.apvts.getRawParameterValue("PRESET")));
    lcdLine1 = audioProcessor.getPresetDisplayName(rawIdx);

    if (*audioProcessor.apvts.getRawParameterValue("BYPASS") > 0.5f)
        lcdLine2 = "BYPASS: ON (DIRECT)";
    else
        lcdLine2 = audioProcessor.getActiveParamPageSummary(selectedParamPage);
}

void SPX90_DSPAudioProcessorEditor::timerCallback()
{
    inputMeter.setLevels(audioProcessor.inputLevelL.load(), audioProcessor.inputLevelR.load());
    outputMeter.setLevels(audioProcessor.outputLevelL.load(), audioProcessor.outputLevelR.load());

    if (isAboutScrolling)
    {
        const juce::String fullBanner = "                    *** SPX90_DSP v3.4.0 - GITHUB: LGPROD-AUDIO - LICENCE GNU GPLV3 - DECEMBRE 2026 ***                    ";
        const int windowWidth = 22;
        int charOffset = aboutScrollTick / 3; // Vitesse fluide (~10 caracteres/sec a 30 Hz)

        if (charOffset + windowWidth <= fullBanner.length())
        {
            lcdLine2 = fullBanner.substring(charOffset, charOffset + windowWidth);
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
            if (isStoreArmed) { isStoreArmed = false; storeButton.setToggleState(false, juce::dontSendNotification); }
            updateLCDDisplay();
            repaint();
        }
    }
}

void SPX90_DSPAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    float uiScale = (float)getWidth() / 920.0f;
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

void SPX90_DSPAudioProcessorEditor::refreshPresetComboBox()
{
    int rawIdx = juce::jlimit (0, 98, static_cast<int> (std::round (*audioProcessor.apvts.getRawParameterValue ("PRESET"))));
    presetSelector.clear (juce::dontSendNotification);
    for (int i = 0; i < 99; ++i)
        presetSelector.addItem (audioProcessor.getPresetDisplayName (i), i + 1);
    presetSelector.setSelectedId (rawIdx + 1, juce::dontSendNotification);
    lastDisplayedPresetIdx = rawIdx;
}

void SPX90_DSPAudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    float uiScale = juce::jmin ((float) getWidth() / 920.0f, (float) getHeight() / 220.0f);
    auto pos = event.position / uiScale;
    if (juce::Rectangle<float> (290.0f, 18.0f, 300.0f, 76.0f).contains (pos) && std::abs (wheel.deltaY) > 0.01f)
    {
        int cur = juce::jlimit (0, 98, static_cast<int> (std::round (*audioProcessor.apvts.getRawParameterValue ("PRESET"))));
        int next = juce::jlimit (0, 98, cur + (wheel.deltaY < 0.0f ? 1 : -1));
        if (next != cur)
            if (auto* p = audioProcessor.apvts.getParameter ("PRESET"))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) next));
    }
}

void SPX90_DSPAudioProcessorEditor::renderStaticChassisToCache()
{
    int w = juce::jmax (1, getWidth());
    int h = juce::jmax (1, getHeight());
    cachedChassisImage = juce::Image (juce::Image::RGB, w, h, false);
    juce::Graphics g (cachedChassisImage);

    float uiScale = (float)getWidth() / 920.0f;
    g.addTransform (juce::AffineTransform::scale (uiScale));

    g.fillAll (juce::Colour (0xff2c3038));

    g.setColour (juce::Colour (0xff1c1f24));
    g.fillRect (0, 0, 26, 220);
    g.fillRect (920 - 26, 0, 26, 220);

    g.setColour (juce::Colour (0xff0e1013));
    g.fillRoundedRectangle (6.0f, 22.0f, 14.0f, 8.0f, 4.0f);
    g.fillRoundedRectangle (6.0f, 220.0f - 30.0f, 14.0f, 8.0f, 4.0f);
    g.fillRoundedRectangle (920.0f - 20.0f, 22.0f, 14.0f, 8.0f, 4.0f);
    g.fillRoundedRectangle (920.0f - 20.0f, 220.0f - 30.0f, 14.0f, 8.0f, 4.0f);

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
        float forkAngle = static_cast<float> (f) * (juce::MathConstants<float>::twoPi / 3.0f);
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
    auto drawKnobScale = [&g, uiScale](const juce::Slider& knob, int styleType)
    {
        auto b = knob.getBounds().toFloat() / uiScale;
        if (b.isEmpty()) return;

        float cx = b.getCentreX();
        float cy = b.getCentreY();
        float baseR = (juce::jmin (b.getWidth(), b.getHeight()) * 0.5f) - 2.0f;
        const float startRad = juce::degreesToRadians (-135.0f);
        const float endRad   = juce::degreesToRadians (135.0f);

        g.setFont (juce::Font (8.2f, juce::Font::bold));

        for (int step = 0; step <= 10; ++step)
        {
            float norm = static_cast<float> (step) / 10.0f;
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
}

void SPX90_DSPAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (cachedChassisImage.isNull() || cachedChassisImage.getWidth() != getWidth() || cachedChassisImage.getHeight() != getHeight())
        renderStaticChassisToCache();

    g.drawImageAt (cachedChassisImage, 0, 0);

    float uiScale = juce::jmin ((float) getWidth() / 920.0f, (float) getHeight() / 220.0f);
    g.addTransform (juce::AffineTransform::scale (uiScale));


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

void SPX90_DSPAudioProcessorEditor::resized()
{
    cachedChassisImage = juce::Image();
    float uiScale = (float)getWidth() / 920.0f;
    audioProcessor.uiScaleFactor.store(uiScale);
    auto scaleRect = [uiScale](int x, int y, int w, int h) -> juce::Rectangle<int>
    {
        return juce::Rectangle<int>(
            juce::roundToInt(x * uiScale),
            juce::roundToInt(y * uiScale),
            juce::roundToInt(w * uiScale),
            juce::roundToInt(h * uiScale)
        );
    };

    const int baseW = 920;
    const int baseH = 220;
    int margin = 34;
    int meterW = 64;
    int meterH = 184;
    int meterY = (baseH - meterH) / 2;

    inputMeter.setBounds (scaleRect(margin, meterY, meterW, meterH));
    outputMeter.setBounds (scaleRect(baseW - margin - meterW, meterY, meterW, meterH));

    int knobSize = 54;
    int knobY = 120;

    inputGainKnob.setBounds (scaleRect(margin + meterW + 18, knobY, knobSize, knobSize));
    inputLabel.setBounds (scaleRect(margin + meterW + 12, knobY + knobSize + 2, knobSize + 12, 18));

    int outKnobX = baseW - margin - meterW - 18 - knobSize;
    outputGainKnob.setBounds (scaleRect(outKnobX, knobY, knobSize, knobSize));
    outputLabel.setBounds (scaleRect(outKnobX - 6, knobY + knobSize + 2, knobSize + 12, 18));

    int rightPanelX = 606;
    presetSelector.setBounds (scaleRect(rightPanelX, 18, 196, 26));

    // Grille 3x2 compacte (x = 606..739) parfaitement degagee du potentiometre OUTPUT (x = 750)
    int btnW = 42;
    int btnGap = 3;
    int btnH = 36;
    int btnYTop = 52;
    int btnYBot = 94;

    paramSelectButton.setBounds (scaleRect(rightPanelX, btnYTop, btnW, btnH));
    triggerButton.setBounds     (scaleRect(rightPanelX + (btnW + btnGap), btnYTop, btnW, btnH));
    bypassButton.setBounds      (scaleRect(rightPanelX + (btnW + btnGap) * 2, btnYTop, btnW, btnH));

    bit12Button.setBounds       (scaleRect(rightPanelX, btnYBot, btnW, btnH));
    monoSumButton.setBounds     (scaleRect(rightPanelX + (btnW + btnGap), btnYBot, btnW, btnH));
    storeButton.setBounds       (scaleRect(rightPanelX + (btnW + btnGap) * 2, btnYBot, btnW, btnH));

    int centerStartX = 298;
    int spacing = 98;

    param1Knob.setBounds (scaleRect(centerStartX, knobY, knobSize, knobSize));
    param1Label.setBounds (scaleRect(centerStartX - 8, knobY + knobSize + 2, knobSize + 16, 18));

    param2Knob.setBounds (scaleRect(centerStartX + spacing, knobY, knobSize, knobSize));
    param2Label.setBounds (scaleRect(centerStartX + spacing - 8, knobY + knobSize + 2, knobSize + 16, 18));

    balanceKnob.setBounds (scaleRect(centerStartX + spacing * 2, knobY, knobSize, knobSize));
    balanceLabel.setBounds (scaleRect(centerStartX + spacing * 2 - 8, knobY + knobSize + 2, knobSize + 16, 18));
}