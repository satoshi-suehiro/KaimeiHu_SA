#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "ChannelProperties.h"

// 前方宣言
class SequencerGrid;

class ChannelSettingsComponent : public juce::Component,
                                public juce::Button::Listener,
                                public juce::Slider::Listener,
                                public juce::TextEditor::Listener
{
public:
    ChannelSettingsComponent();
    ~ChannelSettingsComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    
    // 現在選択されているチャンネル番号を取得
    int getSelectedChannel() const { return selectedChannel; }
    
    // チャンネルのプロパティを取得
    const ChannelProperties& getChannelProperties(int channelNumber) const;
    
    // ベロシティを取得
    int getChannelVelocity(int channelNumber) const;

    // SequencerGridへの参照を設定
    void setSequencerGrid(SequencerGrid* grid) { sequencerGrid = grid; }

    // Button::Listener
    void buttonClicked(juce::Button* button) override;
    
    // Slider::Listener
    void sliderValueChanged(juce::Slider* slider) override;
    
    // TextEditor::Listener
    void textEditorReturnKeyPressed(juce::TextEditor& editor) override;

private:
    class ChannelPanel : public juce::Component
    {
    public:
        ChannelPanel(ChannelSettingsComponent& parent, int channelNumber);
        
        void paint(juce::Graphics& g) override;
        void resized() override;
        void updateFromProperties();
        
        ChannelSettingsComponent& owner;
        ChannelProperties properties;
        
        juce::ToggleButton selectButton;
        juce::Label channelLabel;  // チャンネル番号表示用
        juce::TextEditor nameEditor;
        juce::Slider velocitySlider;
        juce::TextButton velocityDecButton;
        juce::TextButton velocityIncButton;
    };

    std::vector<std::unique_ptr<ChannelPanel>> channelPanels;
    int selectedChannel = 1; // デフォルトでチャンネル1を選択
    SequencerGrid* sequencerGrid = nullptr; // SequencerGridへの参照

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelSettingsComponent)
}; 