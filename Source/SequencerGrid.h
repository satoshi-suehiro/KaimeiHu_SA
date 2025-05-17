#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "TimeSignature.h"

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
    int getNumBars() const { return numBars; }

    // 拍子関連の新しいメソッド
    void setTimeSignature(int barIndex, const TimeSignature& timeSig);
    TimeSignature getTimeSignature(int barIndex) const;
    int getTotalTicks() const;  // 全小節の総tick数を計算

    struct NoteEvent {
        int pitch;
        int position;
        int duration;  // 音符の長さ（tick単位）
        bool isOn;
    };

    std::function<void(const NoteEvent&)> onNoteEvent;

private:
    static constexpr int GRID_CELL_SIZE = 20;
    static constexpr int NOTES_PER_OCTAVE = 12;
    static constexpr int TOTAL_NOTES = 128;

    // ノートイベントの事前計算用構造体
    struct PrecalculatedNoteEvent {
        int tick;           // 累積tick
        int note;           // ノート番号
        int duration;       // 音符の長さ
        bool isOn;          // ノートオン/オフ
    };

    // 小節変更イベントの事前計算用構造体
    struct PrecalculatedBarEvent {
        int tick;           // 累積tick
        int barIndex;       // 小節番号
        int barStartTick;   // 小節の開始tick
        int barTicks;       // 小節のtick数
    };

    std::vector<PrecalculatedNoteEvent> precalculatedEvents;  // 事前計算されたイベントリスト
    std::vector<PrecalculatedBarEvent> precalculatedBarEvents;  // 事前計算された小節変更イベントリスト
    double accumulatedTimeMs = 0.0;  // 累積経過時間（ミリ秒）
    double msPerTick = 0.0;          // 1tickあたりの時間（ミリ秒）
    int currentBarIndex = 0;         // 現在の小節インデックス

    int numBars;
    std::vector<TimeSignature> timeSignatures;  // 小節ごとの拍子情報
    int totalTicks;  // 全小節の総tick数

    struct Note {
        bool isOn = false;
        int duration = 480;  // デフォルトは4分音符（480tick）
        bool isSelected = false;
    };

    struct ActiveNote {
        int startTick;
        int endTick;
    };

    std::vector<std::vector<Note>> grid;  // グリッドデータ（tickベース）
    std::map<int, ActiveNote> activeNotes;
    int currentPlayTick = 0;
    int customPlayTick = 0;
    bool useCustomPlayPosition = false;
    double tempo = 120.0;
    bool isPlaying = false;
    
    // 時間計測用の変数
    double lastTimeMs = 0.0;
    double fractionalTick = 0.0;

    // ドラッグ操作用の変数
    bool isDragging = false;
    int dragStartTick = -1;
    int dragStartNote = -1;
    int dragEndTick = -1;
    int dragEndNote = -1;
    bool isSelectionDrag = false;

    // グリッドコンテンツクラス
    class GridContent : public juce::Component
    {
    public:
        void paint(juce::Graphics& g) override;

        std::vector<std::vector<Note>>& grid;
        int& currentPlayTick;
        bool& isPlaying;
        const std::vector<TimeSignature>& timeSignatures;
        bool& useCustomPlayPosition;
        int& customPlayTick;
        const std::vector<PrecalculatedBarEvent>& precalculatedBarEvents;
        int& currentBarIndex;

        GridContent(std::vector<std::vector<Note>>& g, int& pos, bool& playing,
                   const std::vector<TimeSignature>& ts,
                   bool& useCustomPos, int& customPos,
                   const std::vector<PrecalculatedBarEvent>& barEvents,
                   int& barIdx)
            : grid(g), currentPlayTick(pos), isPlaying(playing),
              timeSignatures(ts), useCustomPlayPosition(useCustomPos),
              customPlayTick(customPos), precalculatedBarEvents(barEvents),
              currentBarIndex(barIdx) {}
    } gridContent{grid, currentPlayTick, isPlaying, timeSignatures,
                 useCustomPlayPosition, customPlayTick,
                 precalculatedBarEvents, currentBarIndex};

    juce::Viewport viewport;

    void updateGridSize();
    int xToTick(int x) const;
    static int tickToX(int tick);
    int yToNote(int y) const;
    void updateTimerInterval();
    void setNoteDuration(int note, int startTick, int endTick);
    void clearSelectedNotes();
    void selectNotesInRange(int startTick, int startNote, int endTick, int endNote);
    static int getBarFromTick(int tick, const std::vector<TimeSignature>& timeSignatures);
    int getTickInBar(int tick) const;
    void precalculateEvents();  // イベントの事前計算

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SequencerGrid)
};