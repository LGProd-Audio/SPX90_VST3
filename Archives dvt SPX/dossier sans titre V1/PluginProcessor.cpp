#include "PluginProcessor.h"
#include "PluginEditor.h"

SPX90AudioProcessor::SPX90AudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    apvts.addParameterListener("PROGRAM", this);
}

SPX90AudioProcessor::~SPX90AudioProcessor()
{
    apvts.removeParameterListener("PROGRAM", this);
}

juce::AudioProcessorValueTreeState::ParameterLayout SPX90AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    juce::StringArray presetNames;
    for (const auto& p : kSPX90FactoryPresets)
        presetNames.add(p.name);

    // Index 14 = Preset 15 ("15: SYMPHONIC") par defaut
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("PROGRAM", 1), "Program", presetNames, 14));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("PARAM_1", 1), "Param 1",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.15f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("PARAM_2", 1), "Param 2",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("MIX", 1), "Balance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.50f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("VINTAGE_MODE", 1), "16-Bit Vintage", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("BYPASS", 1), "Bypass", false));

    return { params.begin(), params.end() };
}

void SPX90AudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "PROGRAM" && !isLoadingPreset.load()) {
        applyFactoryPresetDefaults(static_cast<int>(newValue));
    }
}

void SPX90AudioProcessor::applyFactoryPresetDefaults(int presetIndex)
{
    int idx = juce::jlimit(0, 29, presetIndex);
    const auto& preset = kSPX90FactoryPresets[idx];

    isLoadingPreset.store(true);
    if (auto* p1 = apvts.getParameter("PARAM_1"))
        p1->setValueNotifyingHost(preset.defaultP1);
    if (auto* p2 = apvts.getParameter("PARAM_2"))
        p2->setValueNotifyingHost(preset.defaultP2);
    if (auto* mix = apvts.getParameter("MIX"))
        mix->setValueNotifyingHost(preset.defaultMix);
    isLoadingPreset.store(false);
}

juce::AudioProcessorParameter* SPX90AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter("BYPASS");
}

const juce::String SPX90AudioProcessor::getName() const { return JucePlugin_Name; }
bool SPX90AudioProcessor::acceptsMidi() const { return false; }
bool SPX90AudioProcessor::producesMidi() const { return false; }
bool SPX90AudioProcessor::isMidiEffect() const { return false; }
double SPX90AudioProcessor::getTailLengthSeconds() const { return 1.5; }
int SPX90AudioProcessor::getNumPrograms() { return 30; }
int SPX90AudioProcessor::getCurrentProgram() { return static_cast<int>(apvts.getRawParameterValue("PROGRAM")->load()); }
void SPX90AudioProcessor::setCurrentProgram(int index) {
    if (auto* param = apvts.getParameter("PROGRAM"))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(index)));
}
const juce::String SPX90AudioProcessor::getProgramName(int index) {
    return kSPX90FactoryPresets[juce::jlimit(0, 29, index)].name;
}
void SPX90AudioProcessor::changeProgramName(int, const juce::String&) {}

void SPX90AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    spxEngine.prepare(sampleRate, samplesPerBlock);
}

void SPX90AudioProcessor::releaseResources() {}

bool SPX90AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
         || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo())
        && (layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet());
}

void SPX90AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    bool isBypassed = apvts.getRawParameterValue("BYPASS")->load() > 0.5f;
    int prog = static_cast<int>(apvts.getRawParameterValue("PROGRAM")->load());
    float p1 = apvts.getRawParameterValue("PARAM_1")->load();
    float p2 = apvts.getRawParameterValue("PARAM_2")->load();
    float mix = isBypassed ? 0.0f : apvts.getRawParameterValue("MIX")->load();
    bool vintage = apvts.getRawParameterValue("VINTAGE_MODE")->load() > 0.5f;

    spxEngine.setParameters(prog, p1, p2, mix, vintage);
    spxEngine.processBlock(buffer);
}

bool SPX90AudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* SPX90AudioProcessor::createEditor() { return new SPX90AudioProcessorEditor(*this); }

void SPX90AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SPX90AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    isLoadingPreset.store(true);
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    isLoadingPreset.store(false);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SPX90AudioProcessor(); }
