#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "BarProperties.h"

class MainComponent;  // 前方宣言を追加
class BarSettingsComponent; // Forward declaration

class SequencerGrid : public juce::Component,
                     public juce::Timer,
                     public juce::KeyListener
{
public:
    // 定数
    static constexpr int GRID_CELL_SIZE = 20;
    static constexpr int NOTES_PER_OCTAVE = 12;
    static constexpr int TOTAL_NOTES = 128;

    // 新しいノート構造体（単一のノートを表現）
    struct Note {
        int pitch;            // ノートの高さ（MIDI番号）
        int startTick;        // 開始位置（tick）
        int endTick;          // 終了位置（tick）
        bool isSelected;      // 選択状態
        
        Note(int p, int start, int end, bool selected = false)
            : pitch(p), startTick(start), endTick(end), isSelected(selected) {}
            
        int getDuration() const { return endTick - startTick + 1; }
    };

    // ノートイベント（再生時用）
    struct NoteEvent {
        int pitch;
        int position;
        int duration;  // 音符の長さ（tick単位）
        bool isOn;
    };

    // ループマーカーの構造体
    struct LoopMarker {
        int barIndex;        // 小節番号
        int loopCount;       // ループ回数
        int initialLoopCount; // 初期ループ回数（リセット用）
        int tickPosition;    // マーカーのtick位置
        int currentIteration; // 現在の反復回数（表示用）
        
        LoopMarker(int bar, int count, int initial, int tick)
            : barIndex(bar), loopCount(count), initialLoopCount(initial), 
              tickPosition(tick), currentIteration(0) {}
    };

    // ドラッグプレビュー用
    struct NotePreview {
        int pitch;
        int startTick;
        int endTick;
        bool isActive;
    };

    // グリッド線タイプの列挙型
    enum class GridLineType
    {
        Bar,      // 小節線
        Beat,     // 拍線
        Division  // 分割線
    };
    
    // グリッド線位置情報の構造体
    struct GridLinePosition
    {
        int tick;          // tick位置
        GridLineType type; // グリッド線の種類
        
        GridLinePosition(int t, GridLineType tp) : tick(t), type(tp) {}
    };

    // コンストラクタとデストラクタ
    SequencerGrid(int numBars = 4);
    ~SequencerGrid() override;

    // Component のオーバーライド
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    
    // KeyListener のオーバーライド
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
    
    // Timer のオーバーライド
    void timerCallback() override;

    // 再生関連のメソッド
    void setTempo(double newTempo);
    void startPlayback();
    void stopPlayback();
    
    // 小節関連のメソッド
    void setNumBars(int newNumBars);
    int getNumBars() const { return numBars; }

    // 拍子関連のメソッド
    void setTimeSignature(int barIndex, const BarProperties& barProperty);
    BarProperties getTimeSignature(int barIndex) const;
    int getTotalTicks() const;  // 全小節の総tick数を計算
    
    // 全体自動リスタート機能の制御（曲の最後に達した時に最初から再生するかどうか）
    void setAutoRestartEnabled(bool enabled) { isLoopEnabled = enabled; }
    bool isAutoRestartEnabled() const { return isLoopEnabled; }

    // ループマーカー操作メソッド（部分的なループ）
    void toggleLoopMarker(int barIndex);
    int getLoopMarkerCount(int barIndex) const;
    void setLoopMarkerCount(int barIndex, int count);
    bool hasLoopMarker(int barIndex) const;
    void clearAllLoopMarkers();
    
    // 小節ごとの関係性とベースピッチの操作
    void setDoRelationId(int barIndex, int relationId);
    int getDoRelationId(int barIndex) const;
    void setBasePitch(int barIndex, int basePitch);
    int getBasePitch(int barIndex) const;
    
    // 全小節のbasePitchの更新
    void updateAllBarsBasePitch(int globalBasePitch);

    // 参照設定
    void setBarSettingsComponent(BarSettingsComponent* barSettings) { barSettingsComponent = barSettings; }

    // ノート操作時のコールバック
    std::function<void(const NoteEvent&)> onNoteEvent;

    // tick位置と座標変換
    int tickToX(int tick) const;
    int xToTick(int x) const;
    int yToNote(int y) const;
    
    // 小節のtick位置を取得
    int getTickPositionForBar(int barIndex) const;
    
    // Viewportへのアクセス
    juce::Viewport* getViewport() { return &viewport; }
    
    // ズーム関連メソッド
    void setPixelsPerTick(float newValue);
    float getPixelsPerTick() const { return pixelsPerTick; }

    // MainComponentへの参照を設定
    void setMainComponent(MainComponent* main) { mainComponent = main; }

private:
    // アクティブなノートの情報（再生中）
    struct ActiveNote {
        int startTick;
        int endTick;
    };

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

    // ループイベントの事前計算用構造体
    struct PrecalculatedLoopEvent {
        int tick;           // イベント発生tick
        int targetTick;     // ジャンプ先tick
        int remainingLoops; // 残りループ回数
    };

    // グリッドコンテンツクラス
    class GridContent : public juce::Component
    {
    public:
        GridContent(std::vector<Note>& notes, int& pos, bool& playing,
                   const std::vector<BarProperties>& barProperties,
                   const std::vector<GridLinePosition>& gridPositions,
                   bool& useCustomPos, int& customPos,
                   const std::vector<PrecalculatedBarEvent>& barEvents,
                   int& barIdx, int& displayPos, int& loopIterationCount,
                   const std::vector<LoopMarker>& loopMarkers,
                   NotePreview& preview, float& pixelsPerTick)
            : notes(notes), currentPlayTick(pos), isPlaying(playing),
              barProperties(barProperties), gridLinePositions(gridPositions),
              useCustomPlayPosition(useCustomPos),
              customPlayTick(customPos), precalculatedBarEvents(barEvents),
              currentBarIndex(barIdx), displayPlayTick(displayPos),
              currentLoopIteration(loopIterationCount), loopMarkers(loopMarkers),
              currentPreview(preview), pixelsPerTick(pixelsPerTick) {}

        void paint(juce::Graphics& g) override;

        std::vector<Note>& notes;
        int& currentPlayTick;
        bool& isPlaying;
        const std::vector<BarProperties>& barProperties;
        const std::vector<GridLinePosition>& gridLinePositions;
        bool& useCustomPlayPosition;
        int& customPlayTick;
        const std::vector<PrecalculatedBarEvent>& precalculatedBarEvents;
        int& currentBarIndex;
        int& displayPlayTick;
        int& currentLoopIteration;
        const std::vector<LoopMarker>& loopMarkers;
        NotePreview& currentPreview;
        float& pixelsPerTick; // 参照を追加
    };

    // メンバ変数
    int numBars;
    int totalTicks;  // 全小節の総tick数
    double tempo = 120.0;
    bool isPlaying = false;
    float pixelsPerTick = 0.5f; // 定数から変数に変更
    
    // ノート管理（新しい方式）
    std::vector<Note> notes;                // ノートのリスト
    std::vector<GridLinePosition> gridLinePositions;  // グリッド線のtick位置と種類を保存
    std::vector<BarProperties> barProperties;  // 小節ごとの設定情報
    
    // 再生関連
    int currentPlayTick = 0;
    int customPlayTick = 0;
    bool useCustomPlayPosition = false;
    int previousTick = 0;      // 前回のtick値
    int displayPlayTick = 0;   // 表示用の再生位置（tick）
    
    // ループ関連
    bool isLoopEnabled = false;      // 全体自動リスタートが有効かどうか
    std::vector<LoopMarker> loopMarkers;  // 部分ループマーカーのリスト
    std::vector<PrecalculatedLoopEvent> precalculatedLoopEvents;  // 事前計算された部分ループイベント
    int allTicksPerLoop = 0;         // 1ループあたりの総tick数
    int currentLoopIteration = 0;    // 現在のループ回数
    
    // イベント関連
    std::vector<PrecalculatedNoteEvent> precalculatedEvents;  // 事前計算されたイベントリスト
    std::vector<PrecalculatedBarEvent> precalculatedBarEvents;  // 事前計算された小節変更イベントリスト
    int currentBarIndex = 0;         // 現在の小節インデックス
    std::map<int, ActiveNote> activeNotes;
    int currentEventIndex = 0;  // 現在処理中のイベントのインデックス
    int currentLoopEventIndex = 0;  // 現在処理中のループイベントのインデックス
    
    // 時間計測用
    double accumulatedTimeMs = 0.0;  // 累積経過時間（ミリ秒）
    double msPerTick = 0.0;          // 1tickあたりの時間（ミリ秒）
    double lastTimeMs = 0.0;
    double fractionalTick = 0.0;
    
    // ドラッグ操作用
    bool isDragging = false;
    bool isDragMoved = false;        // ドラッグ中に位置が変わったかどうか
    bool isDeleteOperation = false;  // 削除操作を行っているかどうか
    bool isSelectionDrag = false;    // 選択操作を行っているかどうか
    juce::Point<int> dragStartPos;   // ドラッグ開始位置
    juce::Point<int> dragEndPos;     // ドラッグ終了位置
    int dragStartTick = 0;           // ドラッグ開始tick
    int dragEndTick = 0;             // ドラッグ終了tick
    int dragStartNote = 0;           // ドラッグ開始ノート
    int dragEndNote = 0;             // ドラッグ終了ノート
    int editingNotePitch = -1;       // 編集中のノートのピッチ
    int clickedNoteIndex = -1;       // クリックされたノートのインデックス
    
    // ビューポート関連
    juce::Viewport viewport;
    GridContent gridContent;
    
    // ドラッグプレビュー用
    NotePreview currentPreview = { 0, 0, 0, false };
    
    // UIコンポーネント間通信用
    BarSettingsComponent* barSettingsComponent = nullptr;

    // ユーティリティメソッド
    void updateGridSize();
    void updateTimerInterval();
    void updateMsPerTick();
    
    // ノート操作関連
    void createOrUpdateNote(int pitch, int startTick, int endTick);
    void createContinuousNotes(int pitch, int startTick, int endTick);
    void selectNotesInRange(int startTick, int startNote, int endTick, int endNote);
    void clearSelectedNotes();
    
    // グリッド線位置関連
    void calculateGridLinePositions();    // グリッド線の位置を計算
    int findLeftGridPosition(int tick) const;     // 左側の最も近いグリッド位置を探す
    int findRightGridPosition(int tick) const;    // 右側の最も近いグリッド位置を探す
    void adjustNotesToTotalTicks();       // ノートの長さをtotalTicksに合わせて調整
    
    // 小節関連
    static int getBarFromTick(int tick, const std::vector<BarProperties>& barProperties);
    int getTickInBar(int tick) const;
    
    // イベント処理関連
    void precalculateEvents();  // イベントの事前計算
    int findNextLoopMarkerTick(int currentTick) const;  // 次のループマーカーを探す
    void processLoopEvents(int currentTick);  // ループイベントを処理
    void precalculateLoopEvents();  // ループイベントを事前計算

    MainComponent* mainComponent = nullptr;  // MainComponentへのポインタ
};
