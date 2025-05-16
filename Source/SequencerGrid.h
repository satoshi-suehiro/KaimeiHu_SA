#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

class SequencerGrid : public juce::Component,
                     public juce::Timer,
                     public juce::KeyListener
{
public:
    SequencerGrid(int numBars = 4);
    ~SequencerGrid() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    void setTempo(double newTempo);
    void startPlayback();
    void stopPlayback();
    void timerCallback() override;
    void setNumBars(int newNumBars);

    struct NoteEvent {
        int pitch;
        int position;
        int duration;  // 音符の長さ（16分音符単位）
        bool isOn;
    };

    std::function<void(const NoteEvent&)> onNoteEvent;

private:
    static constexpr int GRID_CELL_SIZE = 20;
    static constexpr int NOTES_PER_OCTAVE = 12;
    static constexpr int TOTAL_NOTES = 128;
    static constexpr int STEPS_PER_BAR = 16;

    int numBars;
    int totalSteps;
    struct Note {
        bool isOn = false;
        int duration = 1;  // デフォルトは16分音符
        bool isSelected = false;  // 選択状態を追加
    };

    struct ActiveNote {
        int startStep;
        int endStep;
    };

    std::vector<std::vector<Note>> grid;
    std::map<int, ActiveNote> activeNotes;  // ノートナンバーをキーとしたアクティブなノートの管理
    int currentPlayPosition = 0;
    int customPlayPosition = 0;      // カスタム再生開始位置
    bool useCustomPlayPosition = false; // カスタム再生位置を使用するかどうか
    double tempo = 120.0;
    bool isPlaying = false;

    // ドラッグ操作用の変数
    bool isDragging = false;
    int dragStartStep = -1;
    int dragStartNote = -1;
    int dragEndStep = -1;
    int dragEndNote = -1;
    bool isSelectionDrag = false;  // 選択モードのドラッグかどうか

    // グリッドコンテンツクラス
    class GridContent : public juce::Component
    {
    public:
        void paint(juce::Graphics& g) override;

        std::vector<std::vector<Note>>& grid;
        int& currentPlayPosition;
        bool& isPlaying;
        const int& totalSteps;
        bool& useCustomPlayPosition;
        int& customPlayPosition;

        GridContent(std::vector<std::vector<Note>>& g, int& pos, bool& playing, const int& steps,
                   bool& useCustomPos, int& customPos)
            : grid(g), currentPlayPosition(pos), isPlaying(playing), totalSteps(steps),
              useCustomPlayPosition(useCustomPos), customPlayPosition(customPos) {}
    } gridContent{grid, currentPlayPosition, isPlaying, totalSteps, useCustomPlayPosition, customPlayPosition};

    juce::Viewport viewport;

    void updateGridSize();
    int xToStep(int x) const;
    int yToNote(int y) const;
    void updateTimerInterval();
    void setNoteDuration(int note, int startStep, int endStep);
    void clearSelectedNotes();  // 選択されたノートを削除するメソッド
    void selectNotesInRange(int startStep, int startNote, int endStep, int endNote);  // 範囲内のノートを選択するメソッド

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SequencerGrid)
};