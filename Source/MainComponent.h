#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "SequencerGrid.h"
#include "TimeSignature.h"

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
        // First let the sequencer handle it
        if (sequencerGrid->keyPressed(key, this))
            return true;
            
        return juce::Component::keyPressed(key);
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        grabKeyboardFocus();
    }

private:
    void updateMidiOutput();
    void updateTimeSignatureControls();
    void createTimeSignatureControls();
    void updateTimeSignature(int barIndex);

    std::unique_ptr<SequencerGrid> sequencerGrid;
    juce::Slider tempoSlider;
    juce::Label tempoLabel;
    juce::TextButton playButton;
    juce::TextButton autoRestartButton;  // 曲の最後で自動的に最初から再生するボタン
    juce::TextButton clearLoopMarkersButton;  // ループマーカーをクリアするボタン
    juce::ComboBox midiDeviceBox;
    std::unique_ptr<juce::MidiOutput> midiOutput;
    double tempo = 120.0;

    // 小節数コントロール
    juce::Label barsLabel;
    juce::Slider barsSlider;

    // 拍子設定用のUIコントロール
    struct TimeSignatureControls
    {
        juce::ComboBox denominatorBox;    // 拍子の分母（音符の種類）
        juce::ComboBox numeratorBox;      // 拍子の分子（拍数）
        juce::ComboBox subdivisionBox;    // 細分数
        juce::Label barLabel;             // 小節番号
        juce::Slider loopCountSlider;     // ループ回数スライダー
        juce::Label loopCountLabel;       // ループ回数ラベル
        juce::Label tsLabel;              // 拍子(ts:)ラベル
        juce::Label splitLabel;           // 分割(split:)ラベル
        std::unique_ptr<juce::Label> slashLabel; // 分子/分母のスラッシュ
    };
    std::vector<std::unique_ptr<TimeSignatureControls>> timeSignatureControls;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
