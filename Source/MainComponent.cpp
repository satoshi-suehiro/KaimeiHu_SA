#include "MainComponent.h"

MainComponent::MainComponent()
{
    sequencerGrid = std::make_unique<SequencerGrid>(4);
    addAndMakeVisible(sequencerGrid.get());

    tempoSlider.setRange(20.0, 300.0, 1.0);
    tempoSlider.setValue(120.0, juce::dontSendNotification);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    addAndMakeVisible(tempoSlider);

    tempoLabel.setText("Tempo", juce::dontSendNotification);
    tempoLabel.attachToComponent(&tempoSlider, true);
    addAndMakeVisible(tempoLabel);

    // 小節数スライダーの設定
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
        // loopMIDIまたはMicrosoft GS Wavetable Synthを優先的に選択
        if (device.name.containsIgnoreCase("loop") ||
            device.name.containsIgnoreCase("microsoft gs"))
        {
            midiDeviceBox.setSelectedItemIndex(i);
            break;
        }
    }

    // 初期のMIDI出力デバイスを設定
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

    sequencerGrid->onNoteEvent = [this](const SequencerGrid::NoteEvent& event)
    {
        if (midiOutput != nullptr)
        {
            if (event.isOn)
            {
                // ノートオンメッセージを送信
                midiOutput->sendMessageNow(juce::MidiMessage::noteOn(1, event.pitch, (juce::uint8) 100));

                // 音符の長さに基づいてノートオフメッセージをスケジュール
                double noteDurationMs = (60000.0 / tempo) * (event.duration / 4.0);  // duration は16分音符単位
                juce::Timer::callAfterDelay(static_cast<int>(noteDurationMs), [this, event]
                {
                    if (midiOutput != nullptr)
                    {
                        midiOutput->sendMessageNow(juce::MidiMessage::noteOff(1, event.pitch));
                    }
                });
            }
        }
    };

    setSize(800, 600);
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
    // std::unique_ptrを使用しているため、明示的な削除は不要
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
    midiDeviceBox.setBounds(topArea.removeFromLeft(200).reduced(5));

    barsSlider.setBounds(topArea2.removeFromLeft(200).withTrimmedLeft(50));

    sequencerGrid->setBounds(area);
}