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

    // 拍子設定UIの初期化
    createTimeSignatureControls();

    // 100msごとにUIを更新（ループマーカーの状態を反映する）
    startTimer(100);

    setSize(1600, 800);
}

void MainComponent::timerCallback()
{
    // 各小節のループマーカー設定を確認して表示を更新
    for (int i = 0; i < sequencerGrid->getNumBars(); ++i)
    {
        if (i < timeSignatureControls.size())
        {
            bool hasMarker = sequencerGrid->hasLoopMarker(i);
            
            // ループマーカーがある場合のみループカウント入力を表示
            timeSignatureControls[i]->loopCountSlider.setVisible(hasMarker);
            timeSignatureControls[i]->loopCountLabel.setVisible(hasMarker);
            
            if (hasMarker && !timeSignatureControls[i]->loopCountSlider.isMouseButtonDown())
            {
                int count = sequencerGrid->getLoopMarkerCount(i);
                timeSignatureControls[i]->loopCountSlider.setValue(count, juce::dontSendNotification);
            }
        }
    }
}

// --- LookAndFeelカスタムクラス ---
class StylishLookAndFeel : public juce::LookAndFeel_V4 {
public:
    StylishLookAndFeel() {
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xfafafa));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xcccccc));
        setColour(juce::ComboBox::textColourId, juce::Colours::black);
        setColour(juce::Slider::backgroundColourId, juce::Colour(0xfafafa));
        setColour(juce::Slider::trackColourId, juce::Colour(0x3399ff));
        setColour(juce::Slider::thumbColourId, juce::Colour(0x3399ff));
        setColour(juce::Slider::textBoxTextColourId, juce::Colours::black);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xfafafa));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xcccccc));
    }
    void drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override {
        auto bounds = box.getLocalBounds().toFloat();
        g.setColour(findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(bounds, 8.0f);
        g.setColour(findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(bounds, 8.0f, 1.5f);
    }
    void drawLinearSliderBackground(juce::Graphics& g, int x, int y, int width, int height,
        float /*sliderPos*/, float /*minSliderPos*/, float /*maxSliderPos*/, const juce::Slider::SliderStyle /*style*/, juce::Slider& slider) override {
        auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)width, (float)height).reduced(2);
        g.setColour(findColour(juce::Slider::backgroundColourId));
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(findColour(juce::Slider::trackColourId).withAlpha(0.2f));
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
    }
};

static StylishLookAndFeel stylishLNF;

void MainComponent::createTimeSignatureControls()
{
    // 既存のコントロールをクリア
    timeSignatureControls.clear();

    // 各小節の拍子設定UIを作成
    for (int i = 0; i < sequencerGrid->getNumBars(); ++i)
    {
        auto controls = std::make_unique<TimeSignatureControls>();

        float labelFontSize = 16.0f;
        int controlHeight = 36;
        int comboW = 56;
        int sliderW = 80;
        int spacing = 10;

        // LookAndFeel適用
        controls->denominatorBox.setLookAndFeel(&stylishLNF);
        controls->numeratorBox.setLookAndFeel(&stylishLNF);
        controls->subdivisionBox.setLookAndFeel(&stylishLNF);
        controls->loopCountSlider.setLookAndFeel(&stylishLNF);

        // ComboBox設定
        controls->denominatorBox.addItem("1", 1);
        controls->denominatorBox.addItem("2", 2);
        controls->denominatorBox.addItem("4", 3);
        controls->denominatorBox.addItem("8", 4);
        controls->denominatorBox.addItem("16", 5);
        controls->denominatorBox.addItem("32", 6);
        controls->denominatorBox.addItem("64", 7);
        controls->denominatorBox.setJustificationType(juce::Justification::centred);

        for (int j = 1; j <= 12; ++j)
            controls->numeratorBox.addItem(juce::String(j), j);
        controls->numeratorBox.setJustificationType(juce::Justification::centred);

        for (int j = 1; j <= 16; ++j)
            controls->subdivisionBox.addItem(juce::String(j), j);
        controls->subdivisionBox.setJustificationType(juce::Justification::centred);

        // 現在の設定を取得して反映
        TimeSignature timeSig = sequencerGrid->getTimeSignature(i);
        
        // 分母の設定
        int denomId = 3; // デフォルトは4分音符
        switch (static_cast<int>(timeSig.denominator))
        {
            case static_cast<int>(TimeSignatureDenominator::WHOLE_NOTE): denomId = 1; break;
            case static_cast<int>(TimeSignatureDenominator::HALF_NOTE): denomId = 2; break;
            case static_cast<int>(TimeSignatureDenominator::QUARTER_NOTE): denomId = 3; break;
            case static_cast<int>(TimeSignatureDenominator::EIGHTH_NOTE): denomId = 4; break;
            case static_cast<int>(TimeSignatureDenominator::SIXTEENTH_NOTE): denomId = 5; break;
            case static_cast<int>(TimeSignatureDenominator::THIRTY_SECOND_NOTE): denomId = 6; break;
            case static_cast<int>(TimeSignatureDenominator::SIXTY_FOURTH_NOTE): denomId = 7; break;
        }
        controls->denominatorBox.setSelectedId(denomId, juce::dontSendNotification);
        
        // 分子と分割数
        controls->numeratorBox.setSelectedId(timeSig.numerator, juce::dontSendNotification);
        controls->subdivisionBox.setSelectedId(timeSig.subdivisions, juce::dontSendNotification);

        // Barラベル
        controls->barLabel.setText("Bar " + juce::String(i + 1), juce::dontSendNotification);
        controls->barLabel.setFont(juce::Font(labelFontSize, juce::Font::bold));
        controls->barLabel.setColour(juce::Label::textColourId, juce::Colours::darkgrey);

        // 区切り線ラベル
        if (!controls->slashLabel) controls->slashLabel = std::make_unique<juce::Label>();
        controls->slashLabel->setText("/", juce::dontSendNotification);
        controls->slashLabel->setFont(juce::Font(labelFontSize));
        controls->slashLabel->setColour(juce::Label::textColourId, juce::Colours::darkgrey);
        controls->slashLabel->setJustificationType(juce::Justification::centred);

        // Splitラベル
        controls->splitLabel.setText("Split", juce::dontSendNotification);
        controls->splitLabel.setFont(juce::Font(labelFontSize));
        controls->splitLabel.setColour(juce::Label::textColourId, juce::Colours::darkgrey);
        controls->splitLabel.setJustificationType(juce::Justification::centredRight);

        // Loopラベル
        controls->loopCountLabel.setText("Loop", juce::dontSendNotification);
        controls->loopCountLabel.setFont(juce::Font(labelFontSize));
        controls->loopCountLabel.setColour(juce::Label::textColourId, juce::Colours::darkgrey);
        controls->loopCountLabel.setJustificationType(juce::Justification::centredRight);

        // ループカウントスライダー
        controls->loopCountSlider.setRange(0, 32, 1);
        controls->loopCountSlider.setValue(1, juce::dontSendNotification);
        controls->loopCountSlider.setSliderStyle(juce::Slider::SliderStyle::LinearHorizontal);
        controls->loopCountSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 40, controlHeight);
        controls->loopCountSlider.setVisible(false);
        controls->loopCountSlider.setTooltip("Number of times to repeat this section (0 = no loop)");
        controls->loopCountSlider.setPopupDisplayEnabled(true, true, this);

        controls->loopCountSlider.onValueChange = [this, i]() {
            int count = static_cast<int>(timeSignatureControls[i]->loopCountSlider.getValue());
            sequencerGrid->setLoopMarkerCount(i, count);
        };

        // コントロールを表示
        addAndMakeVisible(controls->barLabel);
        addAndMakeVisible(controls->numeratorBox);
        addAndMakeVisible(*controls->slashLabel);
        addAndMakeVisible(controls->denominatorBox);
        addAndMakeVisible(controls->splitLabel);
        addAndMakeVisible(controls->subdivisionBox);
        addAndMakeVisible(controls->loopCountLabel);
        addAndMakeVisible(controls->loopCountSlider);

        // 値変更時にグリッドへ反映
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

        // 拍子を設定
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
    auto timeSigArea = area.removeFromTop(60);

    tempoSlider.setBounds(topArea.removeFromLeft(200).withTrimmedLeft(50));
    playButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    autoRestartButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    clearLoopMarkersButton.setBounds(topArea.removeFromLeft(150).reduced(5));
    midiDeviceBox.setBounds(topArea.removeFromLeft(200).reduced(5));
    barsSlider.setBounds(topArea2.removeFromLeft(200).withTrimmedLeft(50));

    int controlWidth = timeSigArea.getWidth() / timeSignatureControls.size();
    for (size_t i = 0; i < timeSignatureControls.size(); ++i)
    {
        auto controlArea = timeSigArea.removeFromLeft(controlWidth).reduced(8);
        auto& controls = timeSignatureControls[i];
        int x = controlArea.getX();
        int y = controlArea.getY();
        int h = controlArea.getHeight();
        int labelW = 48;
        int comboW = 56;
        int splitW = 48;
        int sliderW = 80;
        int spacing = 10;
        int sepW = 18;

        controls->barLabel.setBounds(x, y, labelW, h);
        x += labelW + spacing;
        controls->numeratorBox.setBounds(x, y, comboW, h);
        x += comboW;
        controls->slashLabel->setBounds(x, y, sepW, h);
        x += sepW;
        controls->denominatorBox.setBounds(x, y, comboW, h);
        x += comboW + spacing;
        controls->splitLabel.setBounds(x, y, splitW, h);
        x += splitW;
        controls->subdivisionBox.setBounds(x, y, comboW, h);
        x += comboW + spacing;
        controls->loopCountLabel.setBounds(x, y, splitW, h);
        x += splitW;
        controls->loopCountSlider.setBounds(x, y, sliderW, h);
    }
    sequencerGrid->setBounds(area);
}
