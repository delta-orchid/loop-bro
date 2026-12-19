#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <functional>
#include "../dsp/CaptureEngine.h"

namespace loopbro
{

class DirectInputCapture : private juce::AudioIODeviceCallback
{
public:
    using SettingsProvider = std::function<CaptureSettings()>;

    DirectInputCapture(CaptureEngine& engine, SettingsProvider settingsProvider);
    ~DirectInputCapture() override;

    // Enumerate CoreAudio / system input devices that have >= 1 input channel
    juce::StringArray getAvailableInputDevices();

    // Enumerate channel options for a given device:
    // e.g. "Ch 1 (Mono)", "Ch 2 (Mono)", ..., "Ch 1-2 (Stereo)", ...
    juce::StringArray getChannelOptionsForDevice(const juce::String& deviceName);

    // Open the specified input device & channel option index (0-based into getChannelOptionsForDevice)
    // Pass empty deviceName to disable direct input (fall back to DAW track input)
    bool selectInputDevice(const juce::String& deviceName, int channelOptionIndex = 0);

    // Convenience: select the system default input device (channel 0) if not already active
    bool activateDefaultInputDevice();

    // Close the direct input device
    void disable();

    bool isActive() const noexcept { return active.load(std::memory_order_acquire); }
    juce::String getSelectedDeviceName() const;
    int getSelectedChannelOption() const noexcept { return selectedChannelOption.load(std::memory_order_relaxed); }

private:
    // juce::AudioIODeviceCallback
    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                          int numInputChannels,
                                          float* const* outputChannelData,
                                          int numOutputChannels,
                                          int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    void resolveChannelMapping(int numDeviceChannels, int optionIndex);

    CaptureEngine& captureEngine;
    SettingsProvider getSettings;

    juce::AudioDeviceManager deviceManager;
    juce::CriticalSection stateLock;

    juce::String currentDeviceName;
    std::atomic<int> selectedChannelOption { 0 };
    std::atomic<int> leftChannelIndex { 0 };
    std::atomic<int> rightChannelIndex { 0 }; // same as leftChannelIndex for mono
    std::atomic<bool> active { false };

    juce::AudioBuffer<float> inputScratch;
    juce::AudioBuffer<float> dummyLoopOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DirectInputCapture)
};

} // namespace loopbro
