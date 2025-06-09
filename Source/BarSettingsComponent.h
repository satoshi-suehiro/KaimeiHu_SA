#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "BarProperties.h"

class SequencerGrid;
class MainComponent;

// カスタムLookAndFeel - ボタン用に小さいフォントを提供
class SmallButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SmallButtonLookAndFeel()
    {
        setDefaultSansSerifTypefaceName("Arial");
    }
    
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
    {
        return juce::Font(juce::jmin(12.0f, static_cast<float>(buttonHeight) * 0.6f));
    }
};

// Bar settings component for time signature and loop settings
class BarSettingsComponent : public juce::Component,
                            public juce::ComboBox::Listener
{
public:
    BarSettingsComponent(SequencerGrid* grid, MainComponent* mainComp);
    ~BarSettingsComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Method to synchronize viewport position
    void syncViewportPosition(int newX, int newY);
    
    // Method to update loop marker UI when loop marker is toggled
    void updateLoopMarkerUI(int barIndex);
    
    // Method to update loop iteration count
    void updateLoopIterationCount(int barIndex, int currentIteration, int maxIterations);
    
    // 全体のDoが変更されたときに呼び出す
    void globalBasePitchChanged();

    // Canvas component for bar settings
    class BarSettingsCanvas : public juce::Component
    {
    public:
        BarSettingsCanvas(SequencerGrid* grid, MainComponent* mainComp);
        ~BarSettingsCanvas() override = default;

        void paint(juce::Graphics& g) override;
        void resized() override;
        void updateSize();
        
        // Method to update loop iteration count
        void updateLoopIterationCount(int barIndex, int currentIteration, int maxIterations);
        
        // 全体のDoが変更されたときに呼び出す
        void globalBasePitchChanged();
        
        // Bar settings panel class - UI for each bar's settings
        class BarSettingsPanel : public juce::Component,
                                public juce::ComboBox::Listener,
                                public juce::TextEditor::Listener
        {
        public:
            BarSettingsPanel(SequencerGrid* grid, MainComponent* mainComp, int barIndex);
            ~BarSettingsPanel() override;

            void paint(juce::Graphics& g) override;
            void resized() override;
            void updateSettings();
            void updateLoopCountVisibility();
            void updateLoopIterationCount(int currentIteration, int maxIterations);
            
            // 実際のbasePitchを更新して表示を反映
            void updateActualBasePitch();
            
            // Get the current BarProperties for this bar
            BarProperties getBarProperties() const;
            
            // Apply current settings to all subsequent bars
            void applySettingsToAllSubsequentBars();
            
            // Get the rehearsal mark for this bar (considering inheritance from previous bars)
            juce::String getCurrentRehearsalMark() const;
            
            int getBarIndex() const { return barIndex; }
        
            // ComboBox::Listener
            void comboBoxChanged(juce::ComboBox* comboBox) override;
            
            // TextEditor::Listener
            void textEditorTextChanged(juce::TextEditor& editor) override;
            void textEditorReturnKeyPressed(juce::TextEditor& editor) override;
            void textEditorFocusLost(juce::TextEditor& editor) override;
            
            SequencerGrid* grid;
            MainComponent* mainComponent;
            int barIndex;
            
            juce::ComboBox numeratorCombo;      // Time signature numerator (1-64)
            juce::ComboBox denominatorCombo;    // Time signature denominator (2, 4, 8, 16, 32, 64)
            juce::ComboBox subdivisionCombo;    // Division count (1-16)
            juce::ComboBox doRelationCombo;     // Do relation to global base pitch
            juce::ComboBox loopCountCombo;      // Loop count (0-64)
            juce::TextEditor rehearsalMarkEditor; // Rehearsal mark text input
            juce::Label numeratorLabel;
            juce::Label denominatorLabel;
            juce::Label subdivisionLabel;
            juce::Label doRelationLabel;
            juce::Label actualPitchLabel;       // 実際の計算されたbasePitchを表示
            juce::Label loopCountLabel;
            juce::Label rehearsalMarkLabel;     // Rehearsal mark label
            
            // 「Apply to All」ボタン - 後続の小節に設定を適用
            juce::TextButton applyToAllButton;
            SmallButtonLookAndFeel smallButtonLookAndFeel; // 小さいフォント用LookAndFeel
            
            // Loop iteration display variables
            int currentLoopIteration = 0;
            int maxLoopIterations = 0;
            bool showLoopIteration = false;
            
            bool isUpdating = false;
        };
        
        juce::OwnedArray<BarSettingsPanel> panels;
        SequencerGrid* grid;
        MainComponent* mainComponent;
    };

private:
    // ComboBox::Listener
    void comboBoxChanged(juce::ComboBox* comboBox) override;
    
    SequencerGrid* grid;
    MainComponent* mainComponent;
    juce::Viewport viewport;
    std::unique_ptr<BarSettingsCanvas> canvas;
}; 