#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "SequencerGrid.h"

class MainComponent : public juce::Component
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // キーボード入力処理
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

    std::unique_ptr<SequencerGrid> sequencerGrid;
    juce::Slider tempoSlider;
    juce::Label tempoLabel;
    juce::TextButton playButton;
    juce::ComboBox midiDeviceBox;
    std::unique_ptr<juce::MidiOutput> midiOutput;
    double tempo = 120.0;

    // Bar count control
    juce::Label barsLabel;
    juce::Slider barsSlider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};