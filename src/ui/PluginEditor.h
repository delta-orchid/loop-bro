#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "LevelMeterComponent.h"
#include "WaveformDragComponent.h"

namespace loopbro
{

class LoopBroAudioProcessor;

class CustomKnobLook : public juce::LookAndFeel_V4
{
public:
    CustomKnobLook();
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;
};

class LoopBroAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    public juce::Timer
{
public:
    explicit LoopBroAudioProcessorEditor(LoopBroAudioProcessor&);
    ~LoopBroAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    LoopBroAudioProcessor& processorRef;

    CustomKnobLook customKnobLook;

    // Header controls
    juce::ComboBox inputDeviceBox;
    juce::ComboBox inputChannelBox;
    juce::TextButton armButton { "ARM" };

    // Center Display
    LevelMeterComponent levelMeter;
    WaveformDragComponent waveformDisplay;

    // Bottom parameter sliders
    juce::Slider startThreshSlider;
    juce::Slider stopThreshSlider;
    juce::Slider preRollSlider;
    juce::Slider stopHoldSlider;

    juce::Label startThreshLabel;
    juce::Label stopThreshLabel;
    juce::Label preRollLabel;
    juce::Label stopHoldLabel;

    // APVTS Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> startThreshAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> stopThreshAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preRollAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> stopHoldAttach;

    // State tracking
    State lastState = State::Idle;
    int lastCaptureVersion = -1;

    void populateInputDevices();
    void populateInputChannels(const juce::String& deviceName, int selectedOption);
    void updateStatusUI(State currentState);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopBroAudioProcessorEditor)
};

} // namespace loopbro
