#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "SequencerGrid.h"
#include "TimeSignature.h"
#include "BarSettingsComponent.h"
#include "PitchIndicator.h"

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
    void updateBarSettings();
    void updateZoom();

    std::unique_ptr<SequencerGrid> sequencerGrid;
    std::unique_ptr<BarSettingsComponent> barSettings;
    std::unique_ptr<PitchIndicator> pitchIndicator;
    
    juce::Slider tempoSlider;
    juce::Label tempoLabel;
    juce::TextButton tempoIncButton;    // テンポを1ずつ増加させるボタン
    juce::TextButton tempoDecButton;    // テンポを1ずつ減少させるボタン
    juce::TextButton playButton;
    juce::TextButton autoRestartButton;  // 曲の最後で自動的に最初から再生するボタン
    juce::TextButton clearLoopMarkersButton;  // ループマーカーをクリアするボタン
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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
