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

    // 小節スライダーの設定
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

    // 全体ループボタンの設定（名前を変更）
    autoRestartButton.setButtonText("Auto Restart");
    autoRestartButton.setToggleState(false, juce::dontSendNotification);
    autoRestartButton.setColour(juce::TextButton::buttonOnColourId, juce::Colours::green);
    autoRestartButton.setTooltip("When enabled, playback will automatically restart from the beginning when reaching the end");
    addAndMakeVisible(autoRestartButton);

    // ループマーカークリアボタンの設定
    clearLoopMarkersButton.setButtonText("Clear Loop Markers");
    clearLoopMarkersButton.setColour(juce::TextButton::buttonColourId, juce::Colours::red);
    clearLoopMarkersButton.setTooltip("Remove all section loop markers");
    addAndMakeVisible(clearLoopMarkersButton);

    // キーボードイベントの登録
    setWantsKeyboardFocus(true);

    // MIDI出力デバイスの設定
    auto midiOutputs = juce::MidiOutput::getAvailableDevices();

    // 利用可能なMIDIデバイスをコンボボックスに追加
    for (const auto& device : midiOutputs)
    {
        midiDeviceBox.addItem(device.name, midiDeviceBox.getNumItems() + 1);
    }
    midiDeviceBox.onChange = [this] { updateMidiOutput(); };
    addAndMakeVisible(midiDeviceBox);

    // デフォルトのMIDIデバイスを選択
    for (int i = 0; i < midiOutputs.size(); ++i)
    {
        const auto& device = midiOutputs[i];
        // loopMIDIまたはMicrosoft GS Wavetable Synthを優先
        if (device.name.containsIgnoreCase("loop") ||
            device.name.containsIgnoreCase("microsoft gs"))
        {
            midiDeviceBox.setSelectedItemIndex(i);
            break;
        }
    }

    // MIDI出力デバイスの初期化
    updateMidiOutput();

    tempoSlider.onValueChange = [this]
    {
        tempo = tempoSlider.getValue();
        sequencerGrid->setTempo(tempo);
    };

    barsSlider.onValueChange = [this]
    {
        sequencerGrid->setNumBars((int)barsSlider.getValue());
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

    autoRestartButton.onClick = [this]
    {
        autoRestartButton.setToggleState(!autoRestartButton.getToggleState(), juce::dontSendNotification);
        sequencerGrid->setAutoRestartEnabled(autoRestartButton.getToggleState());
    };

    clearLoopMarkersButton.onClick = [this]
    {
        sequencerGrid->clearAllLoopMarkers();
    };

    sequencerGrid->onNoteEvent = [this](const SequencerGrid::NoteEvent& event)
    {
        if (midiOutput != nullptr)
        {
            if (event.isOn)
            {
                // Note Onメッセージを送信
                midiOutput->sendMessageNow(juce::MidiMessage::noteOn(1, event.pitch, (juce::uint8) 100));
            }
            else
            {
                // Note Offメッセージを送信
                midiOutput->sendMessageNow(juce::MidiMessage::noteOff(1, event.pitch));
            }
        }
    };

    // 各小節にデフォルト設定を適用（4/4拍子、4分割、ループカウント1）
    for (int i = 0; i < sequencerGrid->getNumBars(); ++i)
    {
        TimeSignature defaultTimeSig(TimeSignatureDenominator::QUARTER_NOTE, 4, 4);
        sequencerGrid->setTimeSignature(i, defaultTimeSig);
    }

    // 100msごとにUIを更新（ループマーカーの状態を反映する）
    startTimer(100);

    setSize(1600, 800);
}

void MainComponent::timerCallback()
{
    // ループマーカー関連のUI表示更新はなし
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
    stopTimer();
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

    tempoSlider.setBounds(topArea.removeFromLeft(200).withTrimmedLeft(50));
    playButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    autoRestartButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    clearLoopMarkersButton.setBounds(topArea.removeFromLeft(150).reduced(5));
    midiDeviceBox.setBounds(topArea.removeFromLeft(200).reduced(5));
    barsSlider.setBounds(topArea2.removeFromLeft(200).withTrimmedLeft(50));

    sequencerGrid->setBounds(area);
}
