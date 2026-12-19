#include "PluginProcessor.h"
#include "OscBridge.h"
#include "../ui/PluginEditor.h"

namespace loopbro
{

LoopBroAudioProcessor::LoopBroAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    startThresholdParam = apvts.getRawParameterValue(ParameterIDs::startThresholdDb.getParamID());
    stopThresholdParam  = apvts.getRawParameterValue(ParameterIDs::stopThresholdDb.getParamID());
    preRollParam        = apvts.getRawParameterValue(ParameterIDs::preRollMs.getParamID());
    stopHoldParam       = apvts.getRawParameterValue(ParameterIDs::stopHoldMs.getParamID());

    oscBridge = std::make_unique<OscBridge>(*this, captureEngine, apvts);
    oscBridge->start();
}

LoopBroAudioProcessor::~LoopBroAudioProcessor()
{
    if (oscBridge != nullptr)
        oscBridge->stop();
    oscBridge.reset();
}

CaptureSettings LoopBroAudioProcessor::readCurrentCaptureSettings() const noexcept
{
    CaptureSettings settings;
    if (startThresholdParam != nullptr) settings.startThresholdDb = startThresholdParam->load();
    if (stopThresholdParam != nullptr)  settings.stopThresholdDb  = stopThresholdParam->load();
    if (preRollParam != nullptr)        settings.preRollMs        = preRollParam->load();
    if (stopHoldParam != nullptr)       settings.stopHoldMs       = stopHoldParam->load();
    return settings;
}

OscBridge* LoopBroAudioProcessor::getOscBridge() noexcept
{
    return oscBridge.get();
}

const juce::String LoopBroAudioProcessor::getName() const
{
    return "Loop Bro";
}

bool LoopBroAudioProcessor::acceptsMidi() const
{
    return false;
}

bool LoopBroAudioProcessor::producesMidi() const
{
    return false;
}

bool LoopBroAudioProcessor::isMidiEffect() const
{
    return false;
}

double LoopBroAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int LoopBroAudioProcessor::getNumPrograms()
{
    return 1;
}

int LoopBroAudioProcessor::getCurrentProgram()
{
    return 0;
}

void LoopBroAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String LoopBroAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void LoopBroAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

bool LoopBroAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    if (in.isDisabled() || out.isDisabled())
        return false;

    // Support Mono -> Mono, Mono -> Stereo (guitar DI), Stereo -> Stereo
    if (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::mono())
        return true;
    if (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo())
        return true;
    if (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::stereo())
        return true;

    return false;
}

void LoopBroAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int maxChannels = std::max(getTotalNumInputChannels(), getTotalNumOutputChannels());
    const int channels = std::max(2, maxChannels);

    captureEngine.prepare(sampleRate, samplesPerBlock, channels, 5.0f);
    dummyLoopBuffer.setSize(channels, samplesPerBlock, false, true, true);
}

void LoopBroAudioProcessor::releaseResources()
{
}

void LoopBroAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    if (numSamples <= 0)
        return;

    // Clear unused output channels
    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    // If mono input to stereo output, duplicate channel 0 to channel 1
    if (totalNumInputChannels == 1 && totalNumOutputChannels >= 2)
    {
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);
    }

    if (dummyLoopBuffer.getNumSamples() < numSamples)
        dummyLoopBuffer.setSize(std::max(2, totalNumOutputChannels), numSamples, false, false, true);

    captureEngine.processBlock(buffer, dummyLoopBuffer, readCurrentCaptureSettings());

    // Mute plugin output while Armed or Recording (when M4L temporarily switches track Monitor to In)
    // so live guitar isn't doubled. When Idle/Captured, pass track clips through untouched.
    const auto st = captureEngine.getState();
    if (st == State::Armed || st == State::Recording)
    {
        buffer.clear();
    }
}

juce::File LoopBroAudioProcessor::getStagedWavFile() const
{
    const juce::ScopedLock sl(stagedWavLock);
    return currentStagedWav;
}

void LoopBroAudioProcessor::setStagedWavFile(const juce::File& file)
{
    const juce::ScopedLock sl(stagedWavLock);
    currentStagedWav = file;
}

juce::File LoopBroAudioProcessor::stageCapturedTakeIfNeeded(int version)
{
    const juce::ScopedLock sl(stagedWavLock);
    if (version == lastStagedVersion && currentStagedWav.existsAsFile())
        return currentStagedWav;

    juce::AudioBuffer<float> temp;
    if (captureEngine.copyCapturedAudio(temp) && temp.getNumSamples() > 0)
    {
        auto staged = WavExporter::stageTempWavFile(temp, captureEngine.getSampleRate());
        if (staged.existsAsFile())
        {
            currentStagedWav = staged;
            lastStagedVersion = version;
            return currentStagedWav;
        }
    }

    return {};
}

bool LoopBroAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* LoopBroAudioProcessor::createEditor()
{
    return new LoopBroAudioProcessorEditor(*this);
}

void LoopBroAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void LoopBroAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

} // namespace loopbro

// JUCE plugin entry point
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new loopbro::LoopBroAudioProcessor();
}
