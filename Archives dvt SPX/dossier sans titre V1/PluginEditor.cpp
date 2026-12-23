#include "PluginProcessor.h"
#include "PluginEditor.h"

SPX90AudioProcessorEditor::SPX90AudioProcessorEditor(SPX90AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&customLookAndFeel);

    logoInfoButton.setComponentID("LOGO_BTN");
    logoInfoButton.setButtonText("");
    logoInfoButton.setTooltip("Cliquez pour afficher les infos & raccourcis");
    logoInfoButton.onClick = [this] {
        showInfoScreen = !showInfoScreen;
        repaint();
    };
    addAndMakeVisible(logoInfoButton);

    // Remplissage des 30 presets d'usine Yamaha SPX90
    for (int i = 0; i < 30; ++i) {
        programSelector.addItem(kSPX90FactoryPresets[i].name, i + 1);
    }
    programSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff141517));
    programSelector.setColour(juce::ComboBox::textColourId, juce::Colour(0xff76ff03));
    programSelector.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff444448));
    programSelector.onChange = [this] { showInfoScreen = false; };
    addAndMakeVisible(programSelector);

    memDownButton.onClick = [this] { showInfoScreen = false; changeProgramBy(-1); };
    memUpButton.onClick   = [this] { showInfoScreen = false; changeProgramBy(1); };
    addAndMakeVisible(memDownButton);
    addAndMakeVisible(memUpButton);

    bypassButton.setClickingTogglesState(true);
    addAndMakeVisible(bypassButton);

    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& text) {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, slider.getDoubleClickReturnValue());
        addAndMakeVisible(slider);

        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        label.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
        addAndMakeVisible(label);
    };

    setupSlider(p1Slider, p1Label, "MOD FREQ");
    setupSlider(p2Slider, p2Label, "MOD DEPTH");
    setupSlider(mixSlider, mixLabel, "BALANCE");

    vintageButton.setButtonText("16-BIT / 31.25kHz");
    vintageButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffcccccc));
    vintageButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff76ff03));
    addAndMakeVisible(vintageButton);

    programAttachment = std::make_unique<ComboAttachment>(audioProcessor.apvts, "PROGRAM", programSelector);
    p1Attachment      = std::make_unique<SliderAttachment>(audioProcessor.apvts, "PARAM_1", p1Slider);
    p2Attachment      = std::make_unique<SliderAttachment>(audioProcessor.apvts, "PARAM_2", p2Slider);
    mixAttachment     = std::make_unique<SliderAttachment>(audioProcessor.apvts, "MIX", mixSlider);
    vintageAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "VINTAGE_MODE", vintageButton);
    bypassAttachment  = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "BYPASS", bypassButton);

    setSize(730, 240);
    startTimerHz(24);
}

SPX90AudioProcessorEditor::~SPX90AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void SPX90AudioProcessorEditor::changeProgramBy(int delta)
{
    int numItems = programSelector.getNumItems();
    int currentIdx = programSelector.getSelectedItemIndex();
    int nextIdx = (currentIdx + delta + numItems) % numItems;
    programSelector.setSelectedItemIndex(nextIdx, juce::sendNotification);
}

void SPX90AudioProcessorEditor::timerCallback()
{
    int prog = juce::jlimit(0, 29, static_cast<int>(audioProcessor.apvts.getRawParameterValue("PROGRAM")->load()));
    const auto& preset = kSPX90FactoryPresets[prog];
    p1Label.setText(preset.p1Label, juce::dontSendNotification);
    p2Label.setText(preset.p2Label, juce::dontSendNotification);
    repaint();
}

void SPX90AudioProcessorEditor::drawInputLedMeter(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    g.setColour(juce::Colour(0xffaaaaaa));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("INPUT", bounds.getX() - 6, bounds.getY() - 16, bounds.getWidth() + 12, 14, juce::Justification::centred);

    float level = audioProcessor.getInputLevel();
    float db = juce::Decibels::gainToDecibels(level, -36.0f);

    const int numLeds = 8;
    const float thresholds[numLeds] = { -30.0f, -24.0f, -18.0f, -12.0f, -6.0f, -3.0f, -1.0f, 0.0f };
    int ledHeight = (bounds.getHeight() - (numLeds - 1) * 3) / numLeds;

    for (int i = 0; i < numLeds; ++i) {
        int yPos = bounds.getBottom() - (i + 1) * ledHeight - i * 3;
        juce::Rectangle<int> ledRect(bounds.getX(), yPos, bounds.getWidth(), ledHeight);

        bool isLit = (db >= thresholds[i]);
        juce::Colour ledColor;

        if (i < 5)      ledColor = isLit ? juce::Colour(0xff39ff14) : juce::Colour(0xff143310);
        else if (i < 7) ledColor = isLit ? juce::Colour(0xffffea00) : juce::Colour(0xff383308);
        else            ledColor = isLit ? juce::Colour(0xffff1744) : juce::Colour(0xff3b0b12);

        g.setColour(ledColor);
        g.fillRoundedRectangle(ledRect.toFloat(), 1.5f);
    }
}

void SPX90AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1e1f22));

    g.setColour(juce::Colour(0xffd94e34));
    g.fillRect(0, 0, getWidth(), 4);
    g.fillRect(0, getHeight() - 4, getWidth(), 4);

    g.setColour(juce::Colour(0xff141416));
    g.fillRect(0, 4, 24, getHeight() - 8);
    g.fillRect(getWidth() - 24, 4, 24, getHeight() - 8);

    g.setColour(logoInfoButton.isMouseOver() ? juce::Colour(0xff76ff03) : juce::Colours::white);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("YAMAHA", 40, 16, 110, 24, juce::Justification::left);

    g.setColour(juce::Colour(0xffaaaaaa));
    g.setFont(juce::FontOptions(13.0f, juce::Font::plain));
    g.drawText("DIGITAL SOUND PROCESSOR  SPX90  [30 ROM PRESETS]", 145, 19, 360, 20, juce::Justification::left);

    drawInputLedMeter(g, juce::Rectangle<int>(44, 62, 16, 108));

    juce::Rectangle<int> lcdBezel(76, 52, 260, 120);
    g.setColour(juce::Colour(0xff0d0e10));
    g.fillRoundedRectangle(lcdBezel.toFloat(), 6.0f);

    juce::Rectangle<int> lcdScreen = lcdBezel.reduced(8);
    juce::ColourGradient lcdGrad(juce::Colour(0xff528c3a), (float)lcdScreen.getX(), (float)lcdScreen.getY(),
                                 juce::Colour(0xff3e6e2b), (float)lcdScreen.getRight(), (float)lcdScreen.getBottom(), false);
    g.setGradientFill(lcdGrad);
    g.fillRect(lcdScreen);

    g.setColour(juce::Colour(0xff233d18));
    g.drawRect(lcdScreen, 2);

    g.setColour(juce::Colour(0xff101f0a));

    if (showInfoScreen) {
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::bold));
        g.drawText("SPX90 DSP v1.1 [30 ROM]", lcdScreen.getX() + 10, lcdScreen.getY() + 8, lcdScreen.getWidth() - 20, 20, juce::Justification::left);

        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        int sr = static_cast<int>(audioProcessor.getSampleRate());
        g.drawText("HOST SR: " + juce::String(sr) + "Hz -> 31.25k", lcdScreen.getX() + 10, lcdScreen.getY() + 34, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        g.drawText("ALL 30 ROM PRESETS LOADED", lcdScreen.getX() + 10, lcdScreen.getY() + 54, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        g.drawText("[CLICK LOGO TO EXIT]", lcdScreen.getX() + 10, lcdScreen.getY() + 76, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        return;
    }

    int prog = juce::jlimit(0, 29, static_cast<int>(audioProcessor.apvts.getRawParameterValue("PROGRAM")->load()));
    float p1 = audioProcessor.apvts.getRawParameterValue("PARAM_1")->load();
    float p2 = audioProcessor.apvts.getRawParameterValue("PARAM_2")->load();
    int mixPct = static_cast<int>(audioProcessor.apvts.getRawParameterValue("MIX")->load() * 100.0f);
    bool isBypassed = audioProcessor.apvts.getRawParameterValue("BYPASS")->load() > 0.5f;

    const auto& preset = kSPX90FactoryPresets[prog];

    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 16.0f, juce::Font::bold));
    g.drawText("P" + juce::String(preset.name), lcdScreen.getX() + 10, lcdScreen.getY() + 8, lcdScreen.getWidth() - 20, 24, juce::Justification::left);

    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::bold));
    juce::String line1 = juce::String(preset.p1Label).substring(0, 4) + ":" + juce::String(static_cast<int>(p1 * 100)) + "%  "
                       + juce::String(preset.p2Label).substring(0, 4) + ":" + juce::String(static_cast<int>(p2 * 100)) + "%";
    juce::String line2 = isBypassed ? "** EFFECT BYPASSED **"
                                    : "BAL :" + juce::String(mixPct) + "% WET  [31.25kHz]";

    g.drawText(line1, lcdScreen.getX() + 10, lcdScreen.getY() + 44, lcdScreen.getWidth() - 20, 20, juce::Justification::left);
    g.drawText(line2, lcdScreen.getX() + 10, lcdScreen.getY() + 68, lcdScreen.getWidth() - 20, 20, juce::Justification::left);
}

void SPX90AudioProcessorEditor::resized()
{
    logoInfoButton.setBounds(40, 14, 105, 28);

    memDownButton.setBounds(348, 54, 68, 34);
    memUpButton.setBounds(348, 94, 68, 34);
    bypassButton.setBounds(348, 136, 68, 34);

    int knobSize = 74;
    int startX = 434;
    int spacing = 92;
    int knobY = 65;

    p1Slider.setBounds(startX, knobY, knobSize, knobSize);
    p1Label.setBounds(startX - 5, knobY + knobSize + 2, knobSize + 10, 20);

    p2Slider.setBounds(startX + spacing, knobY, knobSize, knobSize);
    p2Label.setBounds(startX + spacing - 5, knobY + knobSize + 2, knobSize + 10, 20);

    mixSlider.setBounds(startX + spacing * 2, knobY, knobSize, knobSize);
    mixLabel.setBounds(startX + spacing * 2 - 5, knobY + knobSize + 2, knobSize + 10, 20);

    programSelector.setBounds(76, 188, 185, 26);
    vintageButton.setBounds(272, 189, 160, 24);
}
