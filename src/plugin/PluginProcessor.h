#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "../dsp/CaptureEngine.h"
#include "PluginParameters.h"
#include "WavExporter.h"
#include "DirectInputCapture.h"

namespace loopbro
{

class LoopBroAudioProcessor : public juce::AudioProcessor
{
public:
    LoopBroAudioProcessor();
    ~LoopBroAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    CaptureEngine& getCaptureEngine() noexcept { return captureEngine; }
    DirectInputCapture& getDirectInputCapture() noexcept { return directInputCapture; }
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    CaptureSettings readCurrentCaptureSettings() const noexcept;

    // OSC Bridge for M4L & external control
    class OscBridge* getOscBridge() noexcept;

    // Path to the currently staged WAV file for Drag-to-DAW
    juce::File getStagedWavFile() const;
    void setStagedWavFile(const juce::File& file);

private:
    juce::AudioProcessorValueTreeState apvts;
    CaptureEngine captureEngine;
    DirectInputCapture directInputCapture;

    juce::AudioBuffer<float> fallbackLoopBuffer;

    std::atomic<float>* startThresholdParam = nullptr;
    std::atomic<float>* stopThresholdParam = nullptr;
    std::atomic<float>* preRollParam = nullptr;
    std::atomic<float>* stopHoldParam = nullptr;

    juce::CriticalSection stagedWavLock;
    juce::File currentStagedWav;

    std::unique_ptr<class OscBridge> oscBridge;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopBroAudioProcessor)
};

} // namespace loopbro
