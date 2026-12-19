#include "DirectInputCapture.h"

namespace loopbro
{

DirectInputCapture::DirectInputCapture(CaptureEngine& engine, SettingsProvider settingsProvider)
    : captureEngine(engine), getSettings(std::move(settingsProvider))
{
}

DirectInputCapture::~DirectInputCapture()
{
    disable();
}

juce::StringArray DirectInputCapture::getAvailableInputDevices()
{
    juce::StringArray result;
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
    {
        type->scanForDevices();
        result = type->getDeviceNames(true); // true = input devices only
    }
    else
    {
        // Initialize device types with input channels enabled
        deviceManager.initialise(2, 0, nullptr, false);
        if (auto* t = deviceManager.getCurrentDeviceTypeObject())
        {
            t->scanForDevices();
            result = t->getDeviceNames(true);
        }
    }
    return result;
}

juce::StringArray DirectInputCapture::getChannelOptionsForDevice(const juce::String& deviceName)
{
    juce::StringArray options;
    if (deviceName.isEmpty())
        return options;

    int numInputs = 2;

    if (auto* currentDev = deviceManager.getCurrentAudioDevice();
        currentDev != nullptr && currentDev->getName() == deviceName)
    {
        numInputs = currentDev->getInputChannelNames().size();
    }
    else if (auto* type = deviceManager.getCurrentDeviceTypeObject())
    {
        if (std::unique_ptr<juce::AudioIODevice> probe(type->createDevice({}, deviceName)); probe != nullptr)
        {
            numInputs = probe->getInputChannelNames().size();
        }
    }

    numInputs = std::max(1, numInputs);

    // Individual mono channels first (most common for guitar DI)
    for (int ch = 0; ch < numInputs; ++ch)
        options.add("In " + juce::String(ch + 1) + " (Mono)");

    // Stereo pairs
    for (int ch = 0; ch + 1 < numInputs; ch += 2)
        options.add("In " + juce::String(ch + 1) + "-" + juce::String(ch + 2) + " (Stereo)");

    return options;
}

void DirectInputCapture::resolveChannelMapping(int numDeviceChannels, int optionIndex)
{
    const int n = std::max(1, numDeviceChannels);
    if (optionIndex < 0)
        optionIndex = 0;

    if (optionIndex < n)
    {
        // Mono channel
        leftChannelIndex.store(optionIndex, std::memory_order_relaxed);
        rightChannelIndex.store(optionIndex, std::memory_order_relaxed);
    }
    else
    {
        // Stereo pair
        const int pairIdx = optionIndex - n;
        const int chL = std::min(pairIdx * 2, n - 1);
        const int chR = std::min(chL + 1, n - 1);
        leftChannelIndex.store(chL, std::memory_order_relaxed);
        rightChannelIndex.store(chR, std::memory_order_relaxed);
    }
}

bool DirectInputCapture::selectInputDevice(const juce::String& deviceName, int channelOptionIndex)
{
    const juce::ScopedLock sl(stateLock);

    if (deviceName.isEmpty())
    {
        disable();
        return true;
    }

    // Ensure device types are registered with input channels enabled
    if (deviceManager.getCurrentDeviceTypeObject() == nullptr)
        deviceManager.initialise(2, 0, nullptr, false);

    deviceManager.removeAudioCallback(this);
    active.store(false, std::memory_order_release);

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);
    setup.inputDeviceName = deviceName;
    setup.outputDeviceName = {};
    setup.useDefaultInputChannels = false;
    setup.inputChannels.clear();
    setup.inputChannels.setRange(0, 64, true);
    setup.useDefaultOutputChannels = false;
    setup.outputChannels.clear();

    const auto err = deviceManager.setAudioDeviceSetup(setup, true);
    if (err.isNotEmpty())
    {
        currentDeviceName.clear();
        return false;
    }

    auto* dev = deviceManager.getCurrentAudioDevice();
    if (dev == nullptr)
    {
        currentDeviceName.clear();
        return false;
    }

    const int numDeviceInputs = dev->getInputChannelNames().size();
    selectedChannelOption.store(channelOptionIndex, std::memory_order_relaxed);
    resolveChannelMapping(numDeviceInputs, channelOptionIndex);

    currentDeviceName = deviceName;
    deviceManager.addAudioCallback(this);
    active.store(true, std::memory_order_release);
    return true;
}

bool DirectInputCapture::activateDefaultInputDevice()
{
    if (isActive())
        return true;

    const auto devices = getAvailableInputDevices();
    if (devices.isEmpty())
        return false;

    juce::String defaultName = devices[0];
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
    {
        const int defIdx = type->getDefaultDeviceIndex(true);
        if (defIdx >= 0 && defIdx < devices.size())
            defaultName = devices[defIdx];
    }

    return selectInputDevice(defaultName, 0);
}

void DirectInputCapture::disable()
{
    const juce::ScopedLock sl(stateLock);
    active.store(false, std::memory_order_release);
    deviceManager.removeAudioCallback(this);
    deviceManager.closeAudioDevice();
    currentDeviceName.clear();
}

juce::String DirectInputCapture::getSelectedDeviceName() const
{
    const juce::ScopedLock sl(stateLock);
    return currentDeviceName;
}

void DirectInputCapture::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    if (device == nullptr)
        return;

    const double sr = device->getCurrentSampleRate();
    const int blockSize = device->getCurrentBufferSizeSamples();

    inputScratch.setSize(2, std::max(512, blockSize), false, true, true);
    dummyLoopOut.setSize(2, std::max(512, blockSize), false, true, true);

    captureEngine.prepare(sr > 0.0 ? sr : 44100.0, std::max(512, blockSize), 2, 5.0f);
}

void DirectInputCapture::audioDeviceStopped()
{
}

void DirectInputCapture::audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                                          int numInputChannels,
                                                          float* const* outputChannelData,
                                                          int numOutputChannels,
                                                          int numSamples,
                                                          const juce::AudioIODeviceCallbackContext& context)
{
    juce::ignoreUnused(context);

    // Never emit audio directly to CoreAudio outputs
    for (int ch = 0; ch < numOutputChannels; ++ch)
    {
        if (outputChannelData[ch] != nullptr)
            juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);
    }

    if (!active.load(std::memory_order_acquire) || numSamples <= 0 || numInputChannels <= 0)
        return;

    if (inputScratch.getNumSamples() < numSamples)
    {
        inputScratch.setSize(2, numSamples, false, false, true);
        dummyLoopOut.setSize(2, numSamples, false, false, true);
    }

    const int chL = std::clamp(leftChannelIndex.load(std::memory_order_relaxed), 0, numInputChannels - 1);
    const int chR = std::clamp(rightChannelIndex.load(std::memory_order_relaxed), 0, numInputChannels - 1);

    if (inputChannelData[chL] != nullptr)
        inputScratch.copyFrom(0, 0, inputChannelData[chL], numSamples);
    else
        inputScratch.clear(0, 0, numSamples);

    if (inputChannelData[chR] != nullptr)
        inputScratch.copyFrom(1, 0, inputChannelData[chR], numSamples);
    else
        inputScratch.copyFrom(1, 0, inputScratch, 0, 0, numSamples);

    const CaptureSettings settings = getSettings ? getSettings() : CaptureSettings{};

    juce::AudioBuffer<float> inputView(inputScratch.getArrayOfWritePointers(), 2, numSamples);
    juce::AudioBuffer<float> outputView(dummyLoopOut.getArrayOfWritePointers(), 2, numSamples);

    captureEngine.processBlock(inputView, outputView, settings);
}

} // namespace loopbro
