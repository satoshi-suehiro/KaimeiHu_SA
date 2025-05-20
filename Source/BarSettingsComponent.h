#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "TimeSignature.h"

class SequencerGrid;

// Bar settings component for time signature and loop settings
class BarSettingsComponent : public juce::Component,
                            public juce::Slider::Listener,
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
    
    // Canvas component for bar settings
    class BarSettingsCanvas : public juce::Component
    {
    public:
        BarSettingsCanvas(SequencerGrid* grid);
        ~BarSettingsCanvas() override = default;

        void paint(juce::Graphics& g) override;
        void resized() override;
        void updateSize();
        
        // Bar settings panel class - UI for each bar's settings
        class BarSettingsPanel : public juce::Component,
                                public juce::Slider::Listener,
                                public juce::ComboBox::Listener
        {
        public:
            BarSettingsPanel(SequencerGrid* grid, int barIndex);
            ~BarSettingsPanel() override = default;

            void paint(juce::Graphics& g) override;
            void resized() override;
            void updateSettings();
            void updateLoopCountVisibility();
            
            // Get the current TimeSignature for this bar
            TimeSignature getTimeSignature() const;
            
            int getBarIndex() const { return barIndex; }
        
        private:
            // Slider::Listener
            void sliderValueChanged(juce::Slider* slider) override;
            // ComboBox::Listener
            void comboBoxChanged(juce::ComboBox* comboBox) override;
            
            SequencerGrid* grid;
            int barIndex;
            
            juce::ComboBox numeratorCombo;      // Time signature numerator (1-64)
            juce::ComboBox denominatorCombo;    // Time signature denominator (2, 4, 8, 16, 32, 64)
            juce::ComboBox subdivisionCombo;    // Division count (1-16)
            juce::ComboBox loopCountCombo;      // Loop count (0-64)
            juce::Label numeratorLabel;
            juce::Label denominatorLabel;
            juce::Label subdivisionLabel;
            juce::Label loopCountLabel;
            
            bool isUpdating = false;
        };
        
        juce::OwnedArray<BarSettingsPanel> barPanels;
        SequencerGrid* grid;
    };

private:
    // Slider::Listener
    void sliderValueChanged(juce::Slider* slider) override;
    // ComboBox::Listener
    void comboBoxChanged(juce::ComboBox* comboBox) override;
    
    SequencerGrid* grid;
    juce::Viewport viewport;
    BarSettingsCanvas canvas;
}; 