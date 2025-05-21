#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "BarProperties.h"

class SequencerGrid;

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
    BarSettingsComponent(SequencerGrid* grid);
    ~BarSettingsComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Method to synchronize viewport position
    void syncViewportPosition(int newX, int newY);
    
    // Method to update loop marker UI when loop marker is toggled
    void updateLoopMarkerUI(int barIndex);
    
    // Method to update loop iteration count
    void updateLoopIterationCount(int barIndex, int currentIteration, int maxIterations);

    // Canvas component for bar settings
    class BarSettingsCanvas : public juce::Component
    {
    public:
        BarSettingsCanvas(SequencerGrid* grid);
        ~BarSettingsCanvas() override = default;

        void paint(juce::Graphics& g) override;
        void resized() override;
        void updateSize();
        
        // Method to update loop iteration count
        void updateLoopIterationCount(int barIndex, int currentIteration, int maxIterations);
        
        // Bar settings panel class - UI for each bar's settings
        class BarSettingsPanel : public juce::Component,
                                public juce::ComboBox::Listener
        {
        public:
            BarSettingsPanel(SequencerGrid* grid, int barIndex);
            ~BarSettingsPanel() override;

            void paint(juce::Graphics& g) override;
            void resized() override;
            void updateSettings();
            void updateLoopCountVisibility();
            void updateLoopIterationCount(int currentIteration, int maxIterations);
            
            // Get the current BarProperties for this bar
            BarProperties getTimeSignature() const;
            
            // Apply current settings to all subsequent bars
            void applySettingsToAllSubsequentBars();
            
            int getBarIndex() const { return barIndex; }
        
            // ComboBox::Listener
            void comboBoxChanged(juce::ComboBox* comboBox) override;
            
            SequencerGrid* grid;
            int barIndex;
            
            juce::ComboBox numeratorCombo;      // Time signature numerator (1-64)
            juce::ComboBox denominatorCombo;    // Time signature denominator (2, 4, 8, 16, 32, 64)
            juce::ComboBox subdivisionCombo;    // Division count (1-16)
            juce::ComboBox loopCountCombo;      // Loop count (0-64)
            juce::ComboBox notePitchCombo;      // 'Do' note pitch selection
            juce::Label numeratorLabel;
            juce::Label denominatorLabel;
            juce::Label subdivisionLabel;
            juce::Label loopCountLabel;
            juce::Label notePitchLabel;
            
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
    };

private:
    // ComboBox::Listener
    void comboBoxChanged(juce::ComboBox* comboBox) override;
    
    SequencerGrid* grid;
    juce::Viewport viewport;
    std::unique_ptr<BarSettingsCanvas> canvas;
}; 