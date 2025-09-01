#include "MainComponent.h"
#include "SequencerGrid.h"

MainComponent::MainComponent()
{
    sequencerGrid = std::make_unique<SequencerGrid>(4);
    addAndMakeVisible(sequencerGrid.get());
    sequencerGrid->setWantsKeyboardFocus(true);
    sequencerGrid->grabKeyboardFocus();
    sequencerGrid->setMainComponent(this);

    // ピッチインジケーターを初期化
    pitchIndicator = std::make_unique<PitchIndicator>(sequencerGrid.get());
    addAndMakeVisible(pitchIndicator.get());

    // 小節設定コンポーネントを初期化
    barSettings = std::make_unique<BarSettingsComponent>(sequencerGrid.get(), this);
    addAndMakeVisible(barSettings.get());
    
    // コード登録コンポーネントを初期化
    chordRegistration = std::make_unique<ChordRegistrationComponent>(4);
    addAndMakeVisible(chordRegistration.get());
    chordRegistration->setMainComponent(this);
    chordRegistration->setSequencerGrid(sequencerGrid.get());
    
    // SequencerGridにBarSettingsComponentへの参照を設定
    sequencerGrid->setBarSettingsComponent(barSettings.get());

    tempoSlider.setRange(20.0, 300.0, 1.0);
    tempoSlider.setValue(120.0, juce::dontSendNotification);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    addAndMakeVisible(tempoSlider);

    tempoLabel.setText("Tempo", juce::dontSendNotification);
    tempoLabel.attachToComponent(&tempoSlider, true);
    addAndMakeVisible(tempoLabel);

    // テンポ増減ボタンの設定
    tempoIncButton.setButtonText("+");
    tempoIncButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightblue);
    tempoIncButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(tempoIncButton);
    
    tempoDecButton.setButtonText("-");
    tempoDecButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightblue);
    tempoDecButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(tempoDecButton);

    // 小節スライダーの設定
    barsSlider.setRange(1, 500, 1);
    barsSlider.setValue(4, juce::dontSendNotification);
    barsSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    addAndMakeVisible(barsSlider);

    barsLabel.setText("Bars", juce::dontSendNotification);
    barsLabel.attachToComponent(&barsSlider, true);
    addAndMakeVisible(barsLabel);
    
    // 小節数増減ボタンの設定
    barsIncButton.setButtonText("+");
    barsIncButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightblue);
    barsIncButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(barsIncButton);
    
    barsDecButton.setButtonText("-");
    barsDecButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightblue);
    barsDecButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(barsDecButton);
    
    // ズームスライダーの設定
    zoomSlider.setRange(0.1, 5.0, 0.1);
    zoomSlider.setValue(sequencerGrid->getPixelsPerTick(), juce::dontSendNotification);
    zoomSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    zoomSlider.setDoubleClickReturnValue(true, 0.5); // ダブルクリックでデフォルト値に戻る
    addAndMakeVisible(zoomSlider);
    
    // ズームラベルの設定（アタッチしない）
    zoomLabel.setText("Zoom", juce::dontSendNotification);
    // zoomLabel.attachToComponent(&zoomSlider, true); // アタッチを削除
    addAndMakeVisible(zoomLabel);
    
    // ズームボタンの設定
    zoomInButton.setButtonText("+");
    zoomInButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightblue);
    zoomInButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(zoomInButton);
    
    zoomOutButton.setButtonText("-");
    zoomOutButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightblue);
    zoomOutButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(zoomOutButton);

    // 全体の基準ピッチコンボボックスの設定
    static const char* noteNames[] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
    for (int i = 0; i < 12; ++i)
    {
        globalBasePitchCombo.addItem(noteNames[i], i + 1);
    }
    globalBasePitchCombo.setSelectedId(globalBasePitch + 1, juce::dontSendNotification);
    addAndMakeVisible(globalBasePitchCombo);
    
    globalBasePitchLabel.setText("Global Do", juce::dontSendNotification);
    // globalBasePitchLabel.attachToComponent(&globalBasePitchCombo, true); // アタッチしない
    addAndMakeVisible(globalBasePitchLabel);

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

    // ロックボタンの設定
    lockButton.setButtonText("Lock");
    lockButton.setToggleState(false, juce::dontSendNotification);
    lockButton.setColour(juce::TextButton::buttonOnColourId, juce::Colours::red);
    lockButton.setTooltip("Lock editing operations - only test play, playhead setting, and playback control remain available");
    addAndMakeVisible(lockButton);

    // 楽譜ボタンの設定
    sheetMusicButton.setButtonText("Sheet Music");
    sheetMusicButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightcyan);
    sheetMusicButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    sheetMusicButton.setTooltip("Open sheet music window with KaimeiHu notation");
    addAndMakeVisible(sheetMusicButton);

    // キーボードイベントの登録
    setWantsKeyboardFocus(true);
    addKeyListener(sequencerGrid.get());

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
    
    // テンポ増減ボタンのイベントハンドラ
    tempoIncButton.onClick = [this]
    {
        double newTempo = tempoSlider.getValue() + 1.0;
        tempoSlider.setValue(newTempo, juce::sendNotificationAsync);
    };
    
    tempoDecButton.onClick = [this]
    {
        double newTempo = tempoSlider.getValue() - 1.0;
        tempoSlider.setValue(newTempo, juce::sendNotificationAsync);
    };

    barsSlider.onValueChange = [this]
    {
        int newNumBars = static_cast<int>(barsSlider.getValue());
        int oldNumBars = sequencerGrid->getNumBars();
        
        // 小節数を変更する前に、最後の小節の設定を保存（追加用）
        BarProperties lastBarSettings;
        if (newNumBars > oldNumBars && oldNumBars > 0) {
            // 増加する場合、最後の小節の設定を取得
            lastBarSettings = sequencerGrid->getBarProperties(oldNumBars - 1);
        }
        
        // 小節数を変更（SequencerGridを先に変更）
        sequencerGrid->setNumBars(newNumBars);
        
        // 増加した小節に最後の小節と同じ設定を適用（SequencerGridのみ）
        if (newNumBars > oldNumBars) {
            for (int i = oldNumBars; i < newNumBars; ++i) {
                sequencerGrid->setBarProperties(i, lastBarSettings);
            }
        }
        
        // SequencerGridのグリッド線を再計算
        sequencerGrid->recalculateGridLines();
        sequencerGrid->updateGridLayout();
        
        // ChordRegistrationComponentの小節数を変更
        chordRegistration->setNumBars(newNumBars);
        
        // ChordRegistrationComponentに全ての小節プロパティを同期
        for (int i = 0; i < newNumBars; ++i) {
            BarProperties barProperty = sequencerGrid->getBarProperties(i);
            chordRegistration->setBarProperties(i, barProperty);
        }
        
        // ChordRegistrationComponentのグリッド線を再計算
        chordRegistration->calculateGridLinePositions();
        chordRegistration->updateGridSize();
        
        updateBarSettings();
    };
    
    // 小節数増減ボタンのイベントハンドラ
    barsIncButton.onClick = [this]
    {
        int newBarsValue = static_cast<int>(barsSlider.getValue()) + 1;
        barsSlider.setValue(newBarsValue, juce::sendNotificationAsync);
    };
    
    barsDecButton.onClick = [this]
    {
        int newBarsValue = static_cast<int>(barsSlider.getValue()) - 1;
        barsSlider.setValue(newBarsValue, juce::sendNotificationAsync);
    };
    
    // ズームコントロールのイベントハンドラ
    zoomSlider.onValueChange = [this]
    {
        updateZoom();
    };
    
    zoomInButton.onClick = [this]
    {
        float newZoom = zoomSlider.getValue() + 0.1f;
        zoomSlider.setValue(newZoom, juce::sendNotificationAsync);
    };
    
    zoomOutButton.onClick = [this]
    {
        float newZoom = zoomSlider.getValue() - 0.1f;
        zoomSlider.setValue(newZoom, juce::sendNotificationAsync);
    };

    // 全体のDoピッチコンボボックスのイベントハンドラ
    globalBasePitchCombo.onChange = [this]
    {
        setGlobalBasePitch(globalBasePitchCombo.getSelectedId() - 1);
    };

    playButton.onClick = [this]
    {
        playButton.setToggleState(!playButton.getToggleState(), juce::dontSendNotification);
        if (playButton.getToggleState())
        {
            playButton.setButtonText("Stop");
            sequencerGrid->startPlayback();
            
            // SheetMusicWindow のOverviewに再生開始を通知
            if (sheetMusicWindow != nullptr)
            {
                sheetMusicWindow->notifyPlaybackStateChanged(true);
            }
        }
        else
        {
            playButton.setButtonText("Play");
            sequencerGrid->stopPlayback();
            
            // SheetMusicWindow のOverviewに再生停止を通知
            if (sheetMusicWindow != nullptr)
            {
                sheetMusicWindow->notifyPlaybackStateChanged(false);
            }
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
        updateBarSettings();
    };

    // ロックボタンのイベントハンドラ
    lockButton.onClick = [this]
    {
        isEditingLocked = !isEditingLocked;
        lockButton.setToggleState(isEditingLocked, juce::dontSendNotification);
        if (isEditingLocked)
        {
            lockButton.setButtonText("Unlock");
        }
        else
        {
            lockButton.setButtonText("Lock");
        }
        // ロック状態変更時にグリッドを再描画してロックオーバーレイを更新
        sequencerGrid->repaint();
    };

    // 楽譜ボタンのイベントハンドラ
    sheetMusicButton.onClick = [this]
    {
        if (sheetMusicWindow == nullptr)
        {
            sheetMusicWindow = std::make_unique<SheetMusicWindow>(this, sequencerGrid.get(), chordRegistration.get());
        }
        else
        {
            sheetMusicWindow->setVisible(true);
            sheetMusicWindow->toFront(true);
        }
    };

    // チャンネル設定コンポーネントを初期化
    channelSettings = std::make_unique<ChannelSettingsComponent>();
    addAndMakeVisible(channelSettings.get());
    
    // SequencerGridにチャンネル設定コンポーネントへの参照を設定
    sequencerGrid->setChannelSettingsComponent(channelSettings.get());
    
    // チャンネル設定コンポーネントにSequencerGridへの参照を設定
    channelSettings->setSequencerGrid(sequencerGrid.get());

    sequencerGrid->onNoteEvent = [this](const SequencerGrid::NoteEvent& event)
    {
        if (midiOutput != nullptr)
        {
            // チャンネルとベロシティを取得（チャンネルを0ベースに変換）
            int channel = event.channel;  // 1-16を0-15に変換
            int velocity = channelSettings->getChannelVelocity(event.channel);

            if (event.isOn)
            {
                // Note Onメッセージを送信
                midiOutput->sendMessageNow(
                    juce::MidiMessage::noteOn(channel, event.pitch, (juce::uint8)velocity)
                );
            }
            else
            {
                // Note Offメッセージを送信（ベロシティは0を使用）
                midiOutput->sendMessageNow(
                    juce::MidiMessage::noteOff(channel, event.pitch, (juce::uint8)0)
                );
            }
        }
    };

    // コード登録UIの初期ズーム設定
    chordRegistration->setPixelsPerTick(sequencerGrid->getPixelsPerTick());

    // 200msごとにUIを更新（ループマーカーの状態を反映する）
    // 100ms → 200msに変更してMIDI負荷を軽減
    startTimer(200);

    setSize(1920, 1080);
    
    // コンポーネントのレイアウトが完了した後で、C4音（MIDIノート番号60）が中央に来るように
    // スクロール位置を設定する
    juce::MessageManager::callAsync([this]()
    {
        // C4音のY座標を計算（TOTAL_NOTES-1から60を引いて、グリッドセルサイズを掛ける）
        int c4Y = (sequencerGrid->TOTAL_NOTES - 1 - 60) * sequencerGrid->GRID_CELL_SIZE;
        
        // ビューポートの高さの半分
        int viewportHalfHeight = sequencerGrid->getViewport()->getHeight() / 2;
        
        // C4音がビューポートの中央に来るようにスクロール位置を設定
        sequencerGrid->getViewport()->setViewPosition(
            sequencerGrid->getViewport()->getViewPositionX(), 
            c4Y - viewportHalfHeight
        );
    });
}

void MainComponent::setGlobalBasePitch(int newBasePitch)
{
    // 範囲チェック
    if (newBasePitch < 0 || newBasePitch > 11)
        return;
        
    // 値が変わった場合のみ更新
    if (globalBasePitch != newBasePitch)
    {
        globalBasePitch = newBasePitch;
        
        // UIの更新（コンボボックスの値を変更）
        globalBasePitchCombo.setSelectedId(globalBasePitch + 1, juce::dontSendNotification);
        
        // 全小節のbasePitchを更新
        sequencerGrid->updateAllBarsBasePitch(globalBasePitch);
        
        // BarSettingsComponentに通知
        barSettings->globalBasePitchChanged();
        
        // グリッド表示の更新
        sequencerGrid->repaint();
    }
}

void MainComponent::updateAllBarsBasePitch()
{
    sequencerGrid->updateAllBarsBasePitch(globalBasePitch);
}

void MainComponent::timerCallback()
{
    // スクロール位置同期
    auto* viewport = sequencerGrid->getViewport();
    if (viewport != nullptr)
    {
        auto pos = viewport->getViewPosition();
        auto viewedComponent = viewport->getViewedComponent();
        
        // 小節設定コンポーネントのスクロール位置を同期
        barSettings->syncViewportPosition(pos.getX(), 0);
        
        // コード登録コンポーネントのスクロール位置を同期
        chordRegistration->syncViewportPosition(pos.getX(), 0);
        
        // シーケンサーグリッドのサイズが変わった場合、小節設定コンポーネントも更新
        static juce::Rectangle<int> lastGridSize;
        juce::Rectangle<int> currentGridSize(viewedComponent->getWidth(), viewedComponent->getHeight());
        
        if (lastGridSize != currentGridSize)
        {
            // 小節設定の更新（ループマーカーの状態やサイズが変わった場合）
            updateBarSettings();
            lastGridSize = currentGridSize;
        }
    }

    // 注意: updateBarSettings()は毎回呼ぶ必要はない
    // 必要に応じてサイズ変更時のみ呼ぶように変更
}

void MainComponent::updateBarSettings()
{
    // 小節設定パネルを更新
    barSettings->repaint();
}

void MainComponent::updateZoom()
{
    // スライダーの値からpixelsPerTickを設定
    float newZoom = static_cast<float>(zoomSlider.getValue());
    sequencerGrid->setPixelsPerTick(newZoom);
    chordRegistration->setPixelsPerTick(newZoom);
    
    // ChordRegistrationComponentのグリッドサイズも更新
    chordRegistration->updateGridSize();
}

void MainComponent::onBarSettingsChanged(int barIndex)
{
    // SequencerGridから変更されたBarPropertiesを取得してChordRegistrationComponentに同期
    BarProperties barProperty = sequencerGrid->getBarProperties(barIndex);
    chordRegistration->setBarProperties(barIndex, barProperty);
    
    // グリッド線の再計算を強制実行
    sequencerGrid->recalculateGridLines();
    chordRegistration->calculateGridLinePositions();
    
    // ChordRegistrationComponentのグリッドサイズとグリッド線を更新
    chordRegistration->updateGridSize();
    chordRegistration->repaint();
}

void MainComponent::onAllBarsSettingsChanged(int fromBarIndex)
{
    // 指定された小節以降のすべての小節を同期
    for (int i = fromBarIndex; i < sequencerGrid->getNumBars(); ++i)
    {
        BarProperties barProperty = sequencerGrid->getBarProperties(i);
        chordRegistration->setBarProperties(i, barProperty);
    }
    
    // グリッド線の再計算を強制実行
    sequencerGrid->recalculateGridLines();
    chordRegistration->calculateGridLinePositions();
    
    // ChordRegistrationComponentのグリッドサイズとグリッド線を更新
    chordRegistration->updateGridSize();
    chordRegistration->repaint();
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
    // auto topArea3 = area.removeFromTop(30); // 削除: 不要になったエリア

    // 1行目: テンポスライダー、再生ボタン、自動リスタートボタン、ループマーカークリアボタン、ロックボタン、MIDIデバイス、Sheet Music
    auto tempoArea = topArea.removeFromLeft(200);
    tempoSlider.setBounds(tempoArea.withTrimmedLeft(50));
    
    // テンポ増減ボタンをスライダーの右側に配置
    auto tempoButtonArea = topArea.removeFromLeft(80);
    tempoDecButton.setBounds(tempoButtonArea.removeFromLeft(30).reduced(5));
    tempoIncButton.setBounds(tempoButtonArea.removeFromLeft(30).reduced(5));
    
    playButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    autoRestartButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    clearLoopMarkersButton.setBounds(topArea.removeFromLeft(150).reduced(5));
    lockButton.setBounds(topArea.removeFromLeft(80).reduced(5));
    midiDeviceBox.setBounds(topArea.removeFromLeft(200).reduced(5));
    sheetMusicButton.setBounds(topArea.removeFromLeft(100).reduced(5));
    
    // 2行目: 小節スライダー、ズームコントロール、全体のDo設定
    auto barsArea = topArea2.removeFromLeft(200);
    barsSlider.setBounds(barsArea.withTrimmedLeft(50));
    
    // 小節数増減ボタンをスライダーの右側に配置
    auto barsButtonArea = topArea2.removeFromLeft(80);
    barsDecButton.setBounds(barsButtonArea.removeFromLeft(30).reduced(5));
    barsIncButton.setBounds(barsButtonArea.removeFromLeft(30).reduced(5));
    
    // ズームコントロールを2行目に配置（小節スライダーの右側）
    auto zoomArea = topArea2.removeFromLeft(250); // ズーム領域の幅をさらに広げる
    zoomLabel.setBounds(zoomArea.removeFromLeft(50));
    zoomSlider.setBounds(zoomArea.removeFromLeft(120));
    
    // ズームボタンが確実に表示されるようにする
    auto zoomButtonArea = zoomArea.removeFromLeft(80);
    zoomOutButton.setBounds(zoomButtonArea.removeFromLeft(30).reduced(5));
    zoomInButton.setBounds(zoomButtonArea.removeFromLeft(30).reduced(5));
    
    // 全体のDo設定を2行目の右側に配置
    auto globalDoArea = topArea2.removeFromLeft(200);
    globalBasePitchLabel.setBounds(globalDoArea.removeFromLeft(80));
    globalBasePitchCombo.setBounds(globalDoArea.removeFromLeft(100).reduced(5));

    // チャンネル設定コンポーネントを配置（高さ70ピクセル）
    channelSettings->setBounds(area.removeFromTop(70));

    // 小節設定コンポーネントとシーケンサーグリッドを配置
    auto barSettingsHeight = 240;
    barSettings->setBounds(area.removeFromTop(barSettingsHeight));
    
    // コード登録コンポーネントを小節設定とシーケンサーグリッドの間に配置
    auto chordRegistrationHeight = 100; // 2行 × 50ピクセル
    chordRegistration->setBounds(area.removeFromTop(chordRegistrationHeight)); // オフセットを削除
    
    // ピッチインジケーターの幅を設定
    int pitchIndicatorWidth = 60;
    
    // ピッチインジケーターを左側に配置
    pitchIndicator->setBounds(area.removeFromLeft(pitchIndicatorWidth));
    
    // シーケンサーグリッドを残りのスペースに配置
    sequencerGrid->setBounds(area);
}
