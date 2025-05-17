#include "MainComponent.h"

MainComponent::MainComponent()
{
    sequencerGrid = std::make_unique<SequencerGrid>(4);
    addAndMakeVisible(sequencerGrid.get());
    sequencerGrid->setWantsKeyboardFocus(true);
    sequencerGrid->grabKeyboardFocus();

    tempoSlider.setRange(20.0, 300.0, 1.0);
    tempoSlider.setValue(120.0, juce::dontSendNotification);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    addAndMakeVisible(tempoSlider);

    tempoLabel.setText("Tempo", juce::dontSendNotification);
    tempoLabel.attachToComponent(&tempoSlider, true);
    addAndMakeVisible(tempoLabel);

    // Bars slider settings
    barsSlider.setRange(1, 16, 1);
    barsSlider.setValue(4, juce::dontSendNotification);
    barsSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    addAndMakeVisible(barsSlider);

    barsLabel.setText("Bars", juce::dontSendNotification);
    barsLabel.attachToComponent(&barsSlider, true);
    addAndMakeVisible(barsLabel);

    playButton.setButtonText("Play");
    playButton.setToggleState(false, juce::dontSendNotification);
    addAndMakeVisible(playButton);

    // Register for keyboard events
    setWantsKeyboardFocus(true);

    // MIDI output device settings
    auto midiOutputs = juce::MidiOutput::getAvailableDevices();

    // Add available MIDI devices to combo box
    for (const auto& device : midiOutputs)
    {
        midiDeviceBox.addItem(device.name, midiDeviceBox.getNumItems() + 1);
    }
    midiDeviceBox.onChange = [this] { updateMidiOutput(); };
    addAndMakeVisible(midiDeviceBox);

    // Select default MIDI device
    for (int i = 0; i < midiOutputs.size(); ++i)
    {
        const auto& device = midiOutputs[i];
        // Prioritize loopMIDI or Microsoft GS Wavetable Synth
        if (device.name.containsIgnoreCase("loop") ||
            device.name.containsIgnoreCase("microsoft gs"))
        {
            midiDeviceBox.setSelectedItemIndex(i);
            break;
        }
    }

    // Initialize MIDI output device
    updateMidiOutput();

    tempoSlider.onValueChange = [this]
    {
        tempo = tempoSlider.getValue();
        sequencerGrid->setTempo(tempo);
    };

    barsSlider.onValueChange = [this]
    {
        sequencerGrid->setNumBars((int)barsSlider.getValue());
        updateTimeSignatureControls();
    };

    playButton.onClick = [this]
    {
        playButton.setToggleState(!playButton.getToggleState(), juce::dontSendNotification);
        if (playButton.getToggleState())
        {
            playButton.setButtonText("Stop");
            sequencerGrid->startPlayback();
        }
        else
        {
            playButton.setButtonText("Play");
            sequencerGrid->stopPlayback();
        }
    };

    sequencerGrid->onNoteEvent = [this](const SequencerGrid::NoteEvent& event)
    {
        if (midiOutput != nullptr)
        {
            if (event.isOn)
            {
                // Send Note On message
                midiOutput->sendMessageNow(juce::MidiMessage::noteOn(1, event.pitch, (juce::uint8) 100));
            }
            else
            {
                // Send Note Off message
                midiOutput->sendMessageNow(juce::MidiMessage::noteOff(1, event.pitch));
            }
        }
    };

    // 拍子設定UIの初期化
    createTimeSignatureControls();

    setSize(800, 600);
}

void MainComponent::createTimeSignatureControls()
{
    // 既存のコントロールをクリア
    timeSignatureControls.clear();

    // 各小節の拍子設定UIを作成
    for (int i = 0; i < sequencerGrid->getNumBars(); ++i)
    {
        auto controls = std::make_unique<TimeSignatureControls>();

        // 分母（何分音符か）の設定
        controls->denominatorBox.addItem("Whole Note", 1);
        controls->denominatorBox.addItem("Half Note", 2);
        controls->denominatorBox.addItem("Quarter Note", 3);
        controls->denominatorBox.addItem("Eighth Note", 4);
        controls->denominatorBox.addItem("16th Note", 5);
        controls->denominatorBox.addItem("32nd Note", 6);
        controls->denominatorBox.addItem("64th Note", 7);
        controls->denominatorBox.setSelectedId(3, juce::dontSendNotification); // デフォルトは4分音符

        // 分子（拍数）の設定
        for (int j = 1; j <= 12; ++j)
        {
            controls->numeratorBox.addItem(juce::String(j), j);
        }
        controls->numeratorBox.setSelectedId(4, juce::dontSendNotification); // デフォルトは4拍

        // 分割数の設定
        for (int j = 1; j <= 16; ++j)
        {
            controls->subdivisionBox.addItem(juce::String(j), j);
        }
        controls->subdivisionBox.setSelectedId(4, juce::dontSendNotification); // デフォルトは4分割

        // 小節番号のラベル
        controls->barLabel.setText("Bar " + juce::String(i + 1), juce::dontSendNotification);

        // コンポーネントの追加
        addAndMakeVisible(controls->denominatorBox);
        addAndMakeVisible(controls->numeratorBox);
        addAndMakeVisible(controls->subdivisionBox);
        addAndMakeVisible(controls->barLabel);

        // 値変更時のコールバック設定
        controls->denominatorBox.onChange = [this, i] { updateTimeSignature(i); };
        controls->numeratorBox.onChange = [this, i] { updateTimeSignature(i); };
        controls->subdivisionBox.onChange = [this, i] { updateTimeSignature(i); };

        timeSignatureControls.push_back(std::move(controls));
    }
}

void MainComponent::updateTimeSignature(int barIndex)
{
    if (barIndex >= 0 && barIndex < timeSignatureControls.size())
    {
        const auto& controls = timeSignatureControls[barIndex];
        
        // 分母の設定
        TimeSignatureDenominator denominator;
        switch (controls->denominatorBox.getSelectedId())
        {
            case 1: denominator = TimeSignatureDenominator::WHOLE_NOTE; break;
            case 2: denominator = TimeSignatureDenominator::HALF_NOTE; break;
            case 3: denominator = TimeSignatureDenominator::QUARTER_NOTE; break;
            case 4: denominator = TimeSignatureDenominator::EIGHTH_NOTE; break;
            case 5: denominator = TimeSignatureDenominator::SIXTEENTH_NOTE; break;
            case 6: denominator = TimeSignatureDenominator::THIRTY_SECOND_NOTE; break;
            case 7: denominator = TimeSignatureDenominator::SIXTY_FOURTH_NOTE; break;
            default: denominator = TimeSignatureDenominator::QUARTER_NOTE;
        }

        // 拍子の設定
        TimeSignature timeSig(
            denominator,
            controls->numeratorBox.getSelectedId(),
            controls->subdivisionBox.getSelectedId()
        );

        sequencerGrid->setTimeSignature(barIndex, timeSig);
    }
}

void MainComponent::updateTimeSignatureControls()
{
    createTimeSignatureControls();
    resized();
}

void MainComponent::updateMidiOutput()
{
    auto selectedDevice = midiDeviceBox.getSelectedItemIndex();
    auto midiOutputs = juce::MidiOutput::getAvailableDevices();

    if (selectedDevice >= 0 && selectedDevice < midiOutputs.size())
    {
        midiOutput = juce::MidiOutput::openDevice(midiOutputs[selectedDevice].identifier);
    }
}

MainComponent::~MainComponent()
{
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    auto topArea = area.removeFromTop(30);
    auto topArea2 = area.removeFromTop(30);
    auto timeSigArea = area.removeFromTop(30);

    // 上部コントロールの配置
    tempoSlider.setBounds(topArea.removeFromLeft(200).withTrimmedLeft(50));
    playButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    midiDeviceBox.setBounds(topArea.removeFromLeft(200).reduced(5));

    // 小節数スライダーの配置
    barsSlider.setBounds(topArea2.removeFromLeft(200).withTrimmedLeft(50));

    // 拍子設定UIの配置
    int controlWidth = timeSigArea.getWidth() / timeSignatureControls.size();
    for (size_t i = 0; i < timeSignatureControls.size(); ++i)
    {
        auto controlArea = timeSigArea.removeFromLeft(controlWidth);
        auto& controls = timeSignatureControls[i];

        // 小節番号ラベル
        controls->barLabel.setBounds(controlArea.removeFromTop(15));
        
        // 分母、分子、分割数のコンボボックス
        int comboWidth = controlArea.getWidth() / 3;
        controls->denominatorBox.setBounds(controlArea.removeFromLeft(comboWidth).reduced(2));
        controls->numeratorBox.setBounds(controlArea.removeFromLeft(comboWidth).reduced(2));
        controls->subdivisionBox.setBounds(controlArea.removeFromLeft(comboWidth).reduced(2));
    }

    // シーケンサーグリッドの配置
    sequencerGrid->setBounds(area);
}