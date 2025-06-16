#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "SequencerGrid.h"
#include "BarProperties.h"
#include "BarSettingsComponent.h"
#include "PitchIndicator.h"
#include "ChannelSettingsComponent.h"
#include "ChordRegistrationComponent.h"
#include "SheetMusicWindow.h"

class SequencerGrid;  // 前方宣言を追加

class MainComponent : public juce::Component,
                     private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    
    // タイマーコールバック（ループマーカーUIの更新用）
    void timerCallback() override;

    // キーボードイベントの処理
    bool keyPressed(const juce::KeyPress& key) override
    {
        // ロック状態でも許可されるキー（SequencerGridで処理されるもの）は
        // SequencerGridに渡す
        bool sequencerHandled = sequencerGrid->keyPressed(key, this);
        
        if (sequencerHandled)
            return true;
            
        return juce::Component::keyPressed(key);
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        grabKeyboardFocus();
    }
    
    // 全体のbasePitchをセットする関数
    void setGlobalBasePitch(int newBasePitch);
    
    // 全体のbasePitchを取得する関数
    int getGlobalBasePitch() const { return globalBasePitch; }

    // テンポを取得する関数
    double getTempo() const { return tempo; }

    // ロック状態の取得
    bool isLocked() const { return isEditingLocked; }

    // BarSettings変更時の通知
    void onBarSettingsChanged(int barIndex);
    
    // 全小節変更時の通知
    void onAllBarsSettingsChanged(int fromBarIndex);

private:
    void updateMidiOutput();
    void updateBarSettings();
    void updateZoom();
    void updateAllBarsBasePitch();

    std::unique_ptr<SequencerGrid> sequencerGrid;
    std::unique_ptr<BarSettingsComponent> barSettings;
    std::unique_ptr<ChordRegistrationComponent> chordRegistration;
    std::unique_ptr<PitchIndicator> pitchIndicator;
    
    juce::Slider tempoSlider;
    juce::Label tempoLabel;
    juce::TextButton tempoIncButton;    // テンポを1ずつ増加させるボタン
    juce::TextButton tempoDecButton;    // テンポを1ずつ減少させるボタン
    juce::TextButton playButton;
    juce::TextButton autoRestartButton;  // 曲の最後で自動的に最初から再生するボタン
    juce::TextButton clearLoopMarkersButton;  // ループマーカーをクリアするボタン
    juce::TextButton lockButton;        // 編集ロックボタン
    juce::TextButton sheetMusicButton;  // 楽譜ボタン
    juce::ComboBox midiDeviceBox;
    std::unique_ptr<juce::MidiOutput> midiOutput;
    double tempo = 120.0;

    // 小節数コントロール
    juce::Label barsLabel;
    juce::Slider barsSlider;
    juce::TextButton barsIncButton;     // 小節数を1ずつ増加させるボタン
    juce::TextButton barsDecButton;     // 小節数を1ずつ減少させるボタン
    
    // ズームコントロール
    juce::Slider zoomSlider;
    juce::Label zoomLabel;
    juce::TextButton zoomInButton;
    juce::TextButton zoomOutButton;
    
    // 全体のDo設定用
    juce::ComboBox globalBasePitchCombo;
    juce::Label globalBasePitchLabel;
    int globalBasePitch = 0; // デフォルトはC

    // チャンネル設定コンポーネント
    std::unique_ptr<ChannelSettingsComponent> channelSettings;

    // ロック状態管理
    bool isEditingLocked = false;
    
    // 楽譜ウィンドウ
    std::unique_ptr<SheetMusicWindow> sheetMusicWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
