#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <memory>
#include "BarProperties.h"
#include "ChannelSettingsComponent.h"
#include "KeyConfig.h"
#include "KaimeiUtils.h"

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
        int channel;          // MIDIチャンネル (1-16)
        bool useSecondaryKaimei; // 階名の第二候補を使用するかどうか
        juce::String alternativeKaimei; // 第二の階名（手動選択）
        bool isMelody;        // メロディノートかどうか
        
        Note(int p, int start, int end, bool selected = false, int ch = 1)
            : pitch(p), startTick(start), endTick(end), isSelected(selected), channel(ch), 
              useSecondaryKaimei(false), alternativeKaimei(""), isMelody(false) {}
            
        int getDuration() const { return endTick - startTick; }
        
        // 階名を取得するメソッド（第二階名も含む）
        juce::String getKaimei(int basePitch) const
        {
            int kaimeiPitchClass = KaimeiUtils::calculateKaimeiPitchClass(pitch, basePitch);
            juce::String primaryKaimei = KaimeiUtils::getKaimei(kaimeiPitchClass, useSecondaryKaimei ? 1 : 0);
            
            if (!alternativeKaimei.isEmpty())
            {
                return primaryKaimei + "(" + alternativeKaimei + ")";
            }
            
            return primaryKaimei;
        }
        
        // 階名候補を切り替えるメソッド
        void toggleKaimei(int basePitch)
        {
            int kaimeiPitchClass = KaimeiUtils::calculateKaimeiPitchClass(pitch, basePitch);
            if (KaimeiUtils::hasMultipleCandidates(kaimeiPitchClass))
            {
                useSecondaryKaimei = !useSecondaryKaimei;
            }
        }
    };

    // ノートイベント（再生時用）
    struct NoteEvent {
        int pitch;
        int position;
        int duration;  // 音符の長さ（tick単位）
        bool isOn;
        int channel;   // MIDIチャンネル (1-16)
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
        int channel;  // MIDIチャンネル (1-16)

        NotePreview() : pitch(0), startTick(0), endTick(0), isActive(false), channel(1) {}
        
        NotePreview(int p, int start, int end, bool active, int ch)
            : pitch(p), startTick(start), endTick(end), isActive(active), channel(ch) {}
    };

    // テスト演奏用（qキー押下時のプレビュー演奏）
    struct TestNote {
        int pitch;
        int channel;
        int velocity;
        bool isActive;

        TestNote() : pitch(-1), channel(1), velocity(100), isActive(false) {}
        
        TestNote(int p, int ch, int vel)
            : pitch(p), channel(ch), velocity(vel), isActive(true) {}
            
        void clear() { pitch = -1; isActive = false; }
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
    bool keyStateChanged(bool isKeyDown, juce::Component* originatingComponent) override;
    
    // Timer のオーバーライド
    void timerCallback() override;

    // 再生関連のメソッド
    void setTempo(double newTempo);
    void startPlayback();
    void stopPlayback();
    
    // 再生状態の取得
    bool getIsPlaying() const { return isPlaying; }
    int getCurrentPlayTick() const { return currentPlayTick; }
    int getCurrentBarIndex() const { return currentBarIndex; }
    
    // 小節関連のメソッド
    void setNumBars(int newNumBars);
    int getNumBars() const { return numBars; }

    // 拍子関連のメソッド
    void setBarProperties(int barIndex, const BarProperties& barProperty);
    BarProperties getBarProperties(int barIndex) const;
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

    // 階名関連のメソッド
    void updateAllNotesKaimei();                                    // 全ノートの階名を第一候補にリセット
    void updateNotesKaimeiForBar(int barIndex);                     // 指定小節のノートの階名を第一候補にリセット
    void toggleNoteKaimei(Note& note);                             // 指定ノートの階名候補を切り替え
    void toggleNoteKaimeiAtPosition(int tick, int pitch);          // 位置指定でノートの階名候補を切り替え
    void showAlternativeKaimeiSelector(int tick, int pitch);       // 第二階名選択UIを表示
    void closeCurrentKaimeiSelector();                             // 現在の第二階名選択UIを閉じる

    // コピー・ペースト機能
    void copySelectedNotes();                                      // 選択されたノートをコピー
    void pasteNotes();                                             // コピーしたノートをペースト
    void pasteNotesAtPosition(int targetTick);                     // 指定位置にノートをペースト

    // メロディノート関連のメソッド
    void toggleSelectedNotesMelody();                              // 選択されたノートのメロディ状態を切り替え
    void setNoteMelody(int tick, int pitch, int channel, bool isMelody);  // 指定ノートのメロディ状態を設定
    std::vector<Note> getMelodyNotes() const;                     // メロディノートのリストを取得

    // プレビュー演奏機能関連（qキー機能）
    void startTestPlayAtPosition(int x, int y);                    // 指定位置でテスト演奏を開始
    void stopTestPlay();                                           // テスト演奏を停止

    // テスト用スタート位置機能
    void setTestStartPosition(int tick);                               // テスト用スタート位置を設定
    void clearTestStartPosition();                                     // テスト用スタート位置をクリア
    int getTestStartPosition() const { return testStartTick; }         // テスト用スタート位置を取得
    bool hasTestStartPosition() const { return testStartTick >= 0; }   // テスト用スタート位置が設定されているか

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

    // グリッド更新メソッド（MainComponentから呼び出し可能）
    void updateGridLayout() { updateGridSize(); }
    void recalculateGridLines() { calculateGridLinePositions(); }

    // MainComponentへの参照を設定
    void setMainComponent(MainComponent* main) { mainComponent = main; }

    // チャンネル設定コンポーネントへの参照を設定
    void setChannelSettingsComponent(ChannelSettingsComponent* channelSettings) 
    { 
        channelSettingsComponent = channelSettings; 
    }

    ChannelSettingsComponent* getChannelSettingsComponent() const
    {
        return channelSettingsComponent;
    }

    // チャンネルの色を取得するヘルパーメソッド
    juce::Colour getChannelColour(int channelNumber) const
    {
        if (channelSettingsComponent != nullptr)
        {
            return channelSettingsComponent->getChannelProperties(channelNumber).getColour();
        }
        return juce::Colours::white; // デフォルトカラー
    }

    // ロック状態をチェックするヘルパーメソッド
    bool isEditingLocked() const;

    // 小節関連の座標・位置取得
    static int getBarFromTick(int tick, const std::vector<BarProperties>& barProperties);  // privateから移動

private:
    // アクティブなノートの情報（再生中）
    struct ActiveNote {
        int startTick;
        int endTick;
        int channel;  // MIDIチャンネル (1-16)
        
        ActiveNote(int start = 0, int end = 0, int ch = 1)
            : startTick(start), endTick(end), channel(ch) {}
    };

    // ノートイベントの事前計算用構造体
    struct PrecalculatedNoteEvent {
        int tick;           // 累積tick
        int note;           // ノート番号
        int duration;       // 音符の長さ
        bool isOn;          // ノートオン/オフ
        int channel;        // MIDIチャンネル (1-16)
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
        int barIndex;       // ジャンプ先の小節インデックス
    };

    // グリッドコンテンツクラス
    class GridContent : public juce::Component
    {
    public:
        GridContent(std::vector<Note>& n, int& cpt, bool& ip, std::vector<BarProperties>& bp,
                   std::vector<GridLinePosition>& glp, bool& ucp, int& ct,
                   std::vector<PrecalculatedBarEvent>& pbe, int& cbi,
                   int& dpt, std::vector<LoopMarker>& lm,
                   NotePreview& cp, float& ppt, int& tst)
            : notes(n), currentPlayTick(cpt), isPlaying(ip), barProperties(bp),
              gridLinePositions(glp), useCustomPlayPosition(ucp), customPlayTick(ct),
              precalculatedBarEvents(pbe), currentBarIndex(cbi),
              displayPlayTick(dpt), loopMarkers(lm),
              currentPreview(cp), pixelsPerTick(ppt), testStartTick(tst),
              ownerGrid(nullptr) // 初期化
        {
        }

        void setOwnerGrid(SequencerGrid* owner) { ownerGrid = owner; }
        
        void paint(juce::Graphics& g) override;

    private:
        std::vector<Note>& notes;
        int& currentPlayTick;
        bool& isPlaying;
        std::vector<BarProperties>& barProperties;
        std::vector<GridLinePosition>& gridLinePositions;
        bool& useCustomPlayPosition;
        int& customPlayTick;
        std::vector<PrecalculatedBarEvent>& precalculatedBarEvents;
        int& currentBarIndex;
        int& displayPlayTick;
        std::vector<LoopMarker>& loopMarkers;
        NotePreview& currentPreview;
        float& pixelsPerTick;
        int& testStartTick;
        
        SequencerGrid* ownerGrid; // 追加: 所有者への参照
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
    
    // イベント関連
    std::vector<PrecalculatedNoteEvent> precalculatedEvents;  // 事前計算されたイベントリスト
    std::vector<PrecalculatedBarEvent> precalculatedBarEvents;  // 事前計算された小節変更イベントリスト
    int currentBarIndex = 0;         // 現在の小節インデックス
    std::map<std::pair<int, int>, ActiveNote> activeNotes;  // キー: (pitch, channel)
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
    NotePreview currentPreview = { 0, 0, 0, false, 1 };
    
    // プレビュー演奏機能関連（qキー機能）
    TestNote currentTestNote;
    
    // UIコンポーネント間通信用
    BarSettingsComponent* barSettingsComponent = nullptr;
    
    // ユーティリティメソッド
    void updateGridSize();
    void updateTimerInterval();
    void updateMsPerTick();
    
    // ノート操作関連
    void createOrUpdateNote(int pitch, int startTick, int endTick, 
                           bool isSelected = false, 
                           bool useSecondaryKaimei = false, 
                           const juce::String& alternativeKaimei = "");
    void createContinuousNotes(int pitch, int startTick, int endTick);
    void selectNotesInRange(int startTick, int startNote, int endTick, int endNote);
    void clearSelectedNotes();
    
    // グリッド線位置関連
    void calculateGridLinePositions();    // グリッド線の位置を計算
    int findLeftGridPosition(int tick) const;     // 左側の最も近いグリッド位置を探す
    int findRightGridPosition(int tick) const;    // 右側の最も近いグリッド位置を探す
    void adjustNotesToTotalTicks();       // ノートの長さをtotalTicksに合わせて調整
    
    // 小節関連
    int getTickInBar(int tick) const;
    
    // イベント処理関連
    void precalculateEvents();  // イベントの事前計算
    int findNextLoopMarkerTick(int currentTick) const;  // 次のループマーカーを探す
    void processLoopEvents(int currentTick);  // ループイベントを処理
    void precalculateLoopEvents();  // ループイベントを事前計算
    
    // 動的イベント管理（再生中のノート追加・削除用）
    void addNoteToPrecalculatedEvents(const Note& note);      // 再生中にノートを追加
    void removeNoteFromPrecalculatedEvents(const Note& note); // 再生中にノートを削除
    void updatePrecalculatedEventsForNote(const Note& oldNote, const Note& newNote); // ノート更新時

    // ノート移動関連
    void moveSelectedNotesUp();      // 選択されたノートを上に移動（+1ピッチ）
    void moveSelectedNotesDown();    // 選択されたノートを下に移動（-1ピッチ）
    void moveSelectedNotesLeft();    // 選択されたノートを左に移動（前のグリッド線）
    void moveSelectedNotesRight();   // 選択されたノートを右に移動（次のグリッド線）

    // ログ出力メソッド
    void outputPlaybackLogToFile();  // 再生時のログをファイルに出力
    
    // デバッグ用メソッド
    void writeDebugMessage(const juce::String& message, bool append = false);  // デバッグメッセージをファイルに書き込み

    MainComponent* mainComponent = nullptr;  // MainComponentへのポインタ

    // チャンネル設定コンポーネントへの参照
    ChannelSettingsComponent* channelSettingsComponent = nullptr;

    // ノートが編集可能かどうかをチェック
    bool isNoteEditable(const Note& note) const;

    // ノートの色を取得
    juce::Colour getNoteColour(const Note& note) const
    {
        if (channelSettingsComponent != nullptr)
        {
            return channelSettingsComponent->getChannelProperties(note.channel).getColour();
        }
        return juce::Colours::white;
    }

    // 現在選択されているチャンネルを取得
    int getCurrentChannel() const
    {
        return channelSettingsComponent != nullptr ? 
               channelSettingsComponent->getSelectedChannel() : 1;
    }

    // 現在のチャンネルのベロシティを取得
    int getCurrentChannelVelocity() const
    {
        return channelSettingsComponent != nullptr ? 
               channelSettingsComponent->getChannelVelocity(getCurrentChannel()) : 100;
    }

    // 第二階名選択用のポップアップクラス
    class AlternativeKaimeiSelector : public juce::Component,
                                     public juce::Button::Listener
    {
    public:
        AlternativeKaimeiSelector(SequencerGrid* owner, int tick, int pitch);
        ~AlternativeKaimeiSelector() override;
        
        void paint(juce::Graphics& g) override;
        void resized() override;
        void buttonClicked(juce::Button* button) override;
        
        // 全ての階名候補
        static const std::vector<juce::String> getAllKaimeiOptions()
        {
            return {"d", "di", "ra", "r", "ri", "ma", "m", "f", "i*", "fi", "sa", "s", "si", "lo", "l", "li", "ta", "t"};
        }
        
    private:
        SequencerGrid* ownerGrid;
        int targetTick;
        int targetPitch;
        std::vector<std::unique_ptr<juce::TextButton>> kaimeiButtons;
        std::unique_ptr<juce::TextButton> clearButton;
        
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AlternativeKaimeiSelector)
    };

    // 第二階名選択ポップアップの管理
    AlternativeKaimeiSelector* currentKaimeiSelector = nullptr;

    // テスト用スタート位置機能
    int testStartTick = -1;

    // コピー・ペースト機能用
    std::vector<Note> copiedNotes;                                 // コピーされたノートのリスト
};
