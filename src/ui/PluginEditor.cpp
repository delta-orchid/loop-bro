#include "PluginEditor.h"
#include "../plugin/PluginProcessor.h"

namespace loopbro
{

CustomKnobLook::CustomKnobLook()
{
}

void CustomKnobLook::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPosProportional, float rotaryStartAngle,
                                      float rotaryEndAngle, juce::Slider& slider)
{
    juce::ignoreUnused(slider);

    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.46f;
    const auto center = bounds.getCentre();

    // Background track arc
    juce::Path bgArc;
    bgArc.addCentredArc(center.x, center.y, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff22262d));
    g.strokePath(bgArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Value active arc
    const float currentAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    if (currentAngle > rotaryStartAngle)
    {
        juce::Path valArc;
        valArc.addCentredArc(center.x, center.y, radius, radius, 0.0f, rotaryStartAngle, currentAngle, true);
        g.setColour(juce::Colour(0xff0a84ff));
        g.strokePath(valArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Inner dial body
    const float dialRadius = radius * 0.78f;
    g.setColour(juce::Colour(0xff1e2229));
    g.fillEllipse(center.x - dialRadius, center.y - dialRadius, dialRadius * 2.0f, dialRadius * 2.0f);

    g.setColour(juce::Colour(0xff333a46));
    g.drawEllipse(center.x - dialRadius, center.y - dialRadius, dialRadius * 2.0f, dialRadius * 2.0f, 1.2f);

    // Indicator pointer line
    const float ptrLen = dialRadius * 0.85f;
    const float ptrX = center.x + ptrLen * std::sin(currentAngle);
    const float ptrY = center.y - ptrLen * std::cos(currentAngle);

    g.setColour(juce::Colours::white);
    g.drawLine(center.x, center.y, ptrX, ptrY, 2.0f);
}

LoopBroAudioProcessorEditor::LoopBroAudioProcessorEditor(LoopBroAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setLookAndFeel(&customKnobLook);

    // Header controls: Direct Audio Input Device & Channel selectors + ARM button
    inputDeviceBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff242933));
    inputDeviceBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff38404f));
    inputDeviceBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    inputDeviceBox.setTextWhenNothingSelected("Select Audio Input...");
    inputDeviceBox.onChange = [this]
    {
        auto& directIn = processorRef.getDirectInputCapture();
        const int id = inputDeviceBox.getSelectedId();
        if (id == 1)
        {
            // "DAW Track Input" fallback
            directIn.disable();
            inputChannelBox.clear(juce::dontSendNotification);
            inputChannelBox.setEnabled(false);
        }
        else if (id > 1)
        {
            const auto devName = inputDeviceBox.getText();
            if (directIn.selectInputDevice(devName, 0))
            {
                populateInputChannels(devName, 0);
            }
        }
    };
    addAndMakeVisible(inputDeviceBox);

    inputChannelBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff242933));
    inputChannelBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff38404f));
    inputChannelBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    inputChannelBox.onChange = [this]
    {
        auto& directIn = processorRef.getDirectInputCapture();
        const int idx = inputChannelBox.getSelectedItemIndex();
        const auto devName = directIn.getSelectedDeviceName();
        if (idx >= 0 && devName.isNotEmpty())
            directIn.selectInputDevice(devName, idx);
    };
    addAndMakeVisible(inputChannelBox);

    // Auto-activate default CoreAudio input device on first open if none selected
    if (!processorRef.getDirectInputCapture().isActive())
        processorRef.getDirectInputCapture().activateDefaultInputDevice();

    populateInputDevices();

    armButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff303642));
    armButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    armButton.onClick = [this]
    {
        auto& engine = processorRef.getCaptureEngine();
        const auto st = engine.getState();
        if (st == State::Recording)
            engine.cmdStopCaptureEarly();
        else if (st == State::Armed)
            engine.cmdDisarm();
        else
            engine.cmdArm();
    };
    addAndMakeVisible(armButton);

    // Center Components
    addAndMakeVisible(levelMeter);
    addAndMakeVisible(waveformDisplay);

    // Bottom parameter sliders helper
    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha(0.9f));
        addAndMakeVisible(s);

        l.setText(text, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
        l.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.6f));
        addAndMakeVisible(l);
    };

    setupSlider(startThreshSlider, startThreshLabel, "START THRESH");
    setupSlider(stopThreshSlider,  stopThreshLabel,  "STOP THRESH");
    setupSlider(preRollSlider,     preRollLabel,     "PRE-ROLL");
    setupSlider(stopHoldSlider,    stopHoldLabel,    "STOP HOLD");

    // Attachments
    auto& apvts = processorRef.getAPVTS();
    startThreshAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, ParameterIDs::startThresholdDb.getParamID(), startThreshSlider);
    stopThreshAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, ParameterIDs::stopThresholdDb.getParamID(), stopThreshSlider);
    preRollAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, ParameterIDs::preRollMs.getParamID(), preRollSlider);
    stopHoldAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, ParameterIDs::stopHoldMs.getParamID(), stopHoldSlider);

    setSize(760, 440);
    setResizable(true, true);
    setResizeLimits(640, 380, 1100, 700);

    startTimerHz(40); // 40 Hz smooth UI update
}

LoopBroAudioProcessorEditor::~LoopBroAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void LoopBroAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Background gradient
    g.fillAll(juce::Colour(0xff121316));

    // Top Header Bar
    const auto headerBounds = juce::Rectangle<int>(0, 0, getWidth(), 56);
    g.setColour(juce::Colour(0xff1a1d24));
    g.fillRect(headerBounds);

    g.setColour(juce::Colour(0xff292e39));
    g.drawHorizontalLine(55, 0.0f, static_cast<float>(getWidth()));

    // Title & Branding
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(20.0f).withStyle("Bold"));
    g.drawText("LOOP BRO", 18, 0, 130, 56, juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
    g.setColour(juce::Colour(0xff0a84ff));
    g.drawText("SMART GUITAR CAPTURE", 140, 6, 160, 44, juce::Justification::centredLeft);
}

void LoopBroAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();

    // Top Header Controls
    int x = w - 16;
    const int btnH = 30;
    const int btnY = 13;

    x -= 96;
    armButton.setBounds(x, btnY, 96, btnH);

    x -= 124;
    inputChannelBox.setBounds(x, btnY, 116, btnH);

    x -= 188;
    inputDeviceBox.setBounds(x, btnY, 180, btnH);

    // Center area (from Y=68 to Y=h-148)
    const int centerTop = 68;
    const int bottomControlsH = 138;
    const int centerH = h - centerTop - bottomControlsH;

    const int meterW = 34;
    levelMeter.setBounds(18, centerTop, meterW, centerH);

    const int waveX = 18 + meterW + 12;
    const int waveW = w - waveX - 18;
    waveformDisplay.setBounds(waveX, centerTop, waveW, centerH);

    // Bottom Knobs (4 knobs evenly distributed)
    const int knobY = h - bottomControlsH + 12;
    const int knobW = (w - 36) / 4;
    const int dialH = 74;

    for (int i = 0; i < 4; ++i)
    {
        const int colX = 18 + i * knobW;
        juce::Label* l = nullptr;
        juce::Slider* s = nullptr;

        switch (i)
        {
            case 0: l = &startThreshLabel; s = &startThreshSlider; break;
            case 1: l = &stopThreshLabel;  s = &stopThreshSlider;  break;
            case 2: l = &preRollLabel;     s = &preRollSlider;     break;
            case 3: l = &stopHoldLabel;    s = &stopHoldSlider;    break;
        }

        if (l != nullptr && s != nullptr)
        {
            l->setBounds(colX, knobY, knobW, 16);
            s->setBounds(colX + (knobW - 84) / 2, knobY + 18, 84, dialH);
        }
    }
}

void LoopBroAudioProcessorEditor::timerCallback()
{
    auto& engine = processorRef.getCaptureEngine();
    const State state = engine.getState();
    const double sr = engine.getSampleRate();

    // Update Meter
    levelMeter.setLevelDb(engine.getCurrentEnvelopeDb());
    levelMeter.setThresholds(static_cast<float>(startThreshSlider.getValue()),
                             static_cast<float>(stopThreshSlider.getValue()));

    // Update Waveform & Playhead
    waveformDisplay.setPlaybackInfo(state, engine.getPlaybackPos(), engine.getRecordingSamples(), sr);

    // If new capture take completed, stage WAV and refresh waveform
    const int ver = engine.getCaptureVersion();
    if (ver != lastCaptureVersion)
    {
        lastCaptureVersion = ver;
        juce::AudioBuffer<float> temp;
        if (engine.copyCapturedAudio(temp))
        {
            waveformDisplay.updateWaveform(temp, temp.getNumSamples(), sr);
            auto stagedFile = processorRef.getStagedWavFile();
            if (!stagedFile.existsAsFile())
            {
                stagedFile = WavExporter::stageTempWavFile(temp, sr);
                processorRef.setStagedWavFile(stagedFile);
            }
            waveformDisplay.setStagedFile(stagedFile);
        }
    }

    if (state != lastState)
    {
        lastState = state;
        updateStatusUI(state);
    }
}

void LoopBroAudioProcessorEditor::populateInputDevices()
{
    auto& directIn = processorRef.getDirectInputCapture();
    const auto devices = directIn.getAvailableInputDevices();
    const auto selectedName = directIn.getSelectedDeviceName();

    inputDeviceBox.clear(juce::dontSendNotification);
    inputDeviceBox.addItem("DAW Track Input", 1);

    int selectedId = 1;
    for (int i = 0; i < devices.size(); ++i)
    {
        const int itemId = i + 2;
        inputDeviceBox.addItem(devices[i], itemId);
        if (directIn.isActive() && devices[i] == selectedName)
            selectedId = itemId;
    }

    inputDeviceBox.setSelectedId(selectedId, juce::dontSendNotification);

    if (selectedId > 1)
    {
        populateInputChannels(selectedName, directIn.getSelectedChannelOption());
    }
    else
    {
        inputChannelBox.clear(juce::dontSendNotification);
        inputChannelBox.setEnabled(false);
    }
}

void LoopBroAudioProcessorEditor::populateInputChannels(const juce::String& deviceName, int selectedOption)
{
    auto& directIn = processorRef.getDirectInputCapture();
    const auto channels = directIn.getChannelOptionsForDevice(deviceName);

    inputChannelBox.clear(juce::dontSendNotification);
    for (int i = 0; i < channels.size(); ++i)
        inputChannelBox.addItem(channels[i], i + 1);

    inputChannelBox.setEnabled(!channels.isEmpty());
    if (!channels.isEmpty())
    {
        const int clamped = std::clamp(selectedOption, 0, channels.size() - 1);
        inputChannelBox.setSelectedItemIndex(clamped, juce::dontSendNotification);
    }
}

void LoopBroAudioProcessorEditor::updateStatusUI(State currentState)
{
    switch (currentState)
    {
        case State::Idle:
            armButton.setButtonText("ARM");
            armButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff303642));
            break;

        case State::Armed:
            armButton.setButtonText("DISARM");
            armButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffff9f0a));
            break;

        case State::Recording:
            armButton.setButtonText("STOP REC");
            armButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffff453a));
            break;

        case State::Captured:
        case State::Playing:
            armButton.setButtonText("ARM");
            armButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff303642));
            break;
    }
}

} // namespace loopbro
