#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <set>
#include "KeyConfig.h"

class MainComponent;
class SequencerGrid;
class ChordRegistrationComponent;

// 楽譜ウィンドウクラス
class SheetMusicWindow : public juce::DocumentWindow
{
public:
    SheetMusicWindow(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg);
    ~SheetMusicWindow() override;
    
    // 再生状態変化の通知
    void notifyPlaybackStateChanged(bool isPlaying);
    
    void closeButtonPressed() override;

private:
    class ContentComponent : public juce::Component,
                            private juce::Timer
    {
    public:
        ContentComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg);
        ~ContentComponent() override;
        
        void paint(juce::Graphics& g) override;
        void resized() override;
        
        // タイマーコールバック
        void timerCallback() override;
        
        // 再生状態変化の通知をOverviewに転送
        void notifyOverviewPlaybackStateChanged(bool isPlaying);
        
    private:
        // タブコンポーネント
        juce::TabbedComponent tabbedComponent;
        
        // 各タブのコンテンツコンポーネント
        class OverviewSheetComponent;
        class ChordMelodySheetComponent;
        class CompleteSheetComponent;
        
        std::unique_ptr<OverviewSheetComponent> overviewSheet;
        std::unique_ptr<ChordMelodySheetComponent> chordMelodySheet;
        std::unique_ptr<CompleteSheetComponent> completeSheet;
        
        // 参照（nullチェックを行う）
        MainComponent* mainComponent;
        SequencerGrid* sequencerGrid;
        ChordRegistrationComponent* chordRegistration;
    };
    
    std::unique_ptr<ContentComponent> content;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SheetMusicWindow)
};

// 全体構成楽譜コンポーネント
class SheetMusicWindow::ContentComponent::OverviewSheetComponent : public juce::Component,
                                                                  private juce::Timer,
                                                                  public juce::KeyListener
{
public:
    // 小節ボックス情報構造体（publicに移動）
    struct MeasureBox
    {
        int measureIndex;
        juce::Rectangle<int> bounds;
        juce::String rehearsalMark;
        bool isFirstInRehearsalSection;
        bool hasTimeSignatureChange;
        bool hasDoRelationChange;
        bool hasLoopMarker;
        int loopCount;
        juce::String timeSignature;
        juce::String doRelation;
        std::vector<juce::String> chordNames;  // 各拍のコード名
        std::vector<juce::Rectangle<int>> chordBounds;  // 各コードの描画範囲
        bool isLastInRow;  // その小節が行末であるかどうか
    };
    
    OverviewSheetComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg);
    ~OverviewSheetComponent() override;
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    
    // KeyListener のオーバーライド
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
    bool keyStateChanged(bool isKeyDown, juce::Component* originatingComponent) override;
    
    // タイマーコールバック
    void timerCallback() override;
    
    // レイアウト更新メソッド（外部からアクセス可能）
    void updateMeasureLayout();
    
    // ユーザー設定改行の管理（将来の拡張用）
    void setUserLineBreakAfterMeasure(int measureIndex, bool shouldBreak);
    bool hasUserLineBreakAfterMeasure(int measureIndex) const;
    void clearAllUserLineBreaks();

    // ワイド表示の管理
    void setRowWideDisplay(int rowIndex, bool isWide);
    bool isRowWideDisplay(int rowIndex) const;
    void clearAllWideDisplayRows();
    
    // 小節検索メソッド
    MeasureBox* findMeasureBoxAt(juce::Point<int> position);
    void jumpToMeasure(int measureIndex);
    
    // 行番号取得メソッド（ワイド表示用）
    int findRowIndexForMeasure(int measureIndex);

    // 現在の再生位置を更新
    void updateCurrentPlayingMeasure();
    
    // 再生状態変化の通知
    void onPlaybackStateChanged(bool isPlaying);
    
private:
    // スクロール可能なコンテンツコンポーネント
    class ScrollableContent : public juce::Component,
                             public juce::KeyListener
    {
    public:
        ScrollableContent(OverviewSheetComponent* parent);
        ~ScrollableContent() override;
        
        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& event) override;
        
        // KeyListener のオーバーライド
        bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
        bool keyStateChanged(bool isKeyDown, juce::Component* originatingComponent) override;
        
        // コンテンツサイズを更新
        void updateContentSize();
        
    private:
        OverviewSheetComponent* parentComponent;
        
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScrollableContent)
    };
    
    // リハーサルセクション情報構造体
    struct RehearsalSection
    {
        juce::String markName;
        std::vector<MeasureBox> measures;
        juce::Rectangle<int> bounds;
        int startMeasure;
        int endMeasure;
    };
    
    MainComponent* mainComponent;
    SequencerGrid* sequencerGrid;
    ChordRegistrationComponent* chordRegistration;
    
    // UI コントロール
    juce::ComboBox measuresPerRowCombo;
    juce::Label measuresPerRowLabel;
    
    // スクロール関連
    juce::Viewport viewport;
    std::unique_ptr<ScrollableContent> scrollableContent;
    
    // レイアウト設定
    int measuresPerRow = 4;
    int measureBoxHeight = 60;  // 80から60に縮小
    int measureBoxMargin = 10;
    int rehearsalMarkHeight = 30;
    
    // 行ベースレイアウト定数
    static constexpr int ROW_HEIGHT = 100;           // 120から100に縮小
    static constexpr int DO_RELATION_HEIGHT = 20;    // DoRelation表示エリアの高さ
    static constexpr int REHEARSAL_OFFSET = 5;       // リハーサルマーク表示のオフセット
    static constexpr int REHEARSAL_MARK_WIDTH = 80;  // リハーサルマーク表示エリアの幅
    static constexpr int TIME_SIGNATURE_WIDTH = 25;  // 時刻記号の幅（小節幅の1/10の固定値）
    
    // データ
    std::vector<RehearsalSection> rehearsalSections;
    int currentPlayingMeasure = -1;
    
    // ユーザー設定改行小節番号（将来の拡張用）
    std::set<int> userDefinedLineBreaks;  // ユーザーが改行を設定した小節番号のセット
    
    // ワイド表示行番号
    std::set<int> wideDisplayRows;  // ワイド表示に設定された行番号のセット
    
    // キー状態管理
    bool isLineBreakKeyPressed = false;  // aキーが押されているかどうか
    bool isWideDisplayKeyPressed = false;  // tキーが押されているかどうか
    
    // メソッド
    void calculateMeasureBoxes();
    void drawRehearsalSection(juce::Graphics& g, const RehearsalSection& section);
    void drawDoRelationForSection(juce::Graphics& g, const RehearsalSection& section);
    void drawMeasureBox(juce::Graphics& g, const MeasureBox& measure);
    void drawMeasureNumber(juce::Graphics& g, const MeasureBox& measure);
    void drawTimeSignature(juce::Graphics& g, const MeasureBox& measure);
    void drawLoopMarker(juce::Graphics& g, const MeasureBox& measure);
    void drawChords(juce::Graphics& g, const MeasureBox& measure);
    
    // コード分析
    void analyzeChordsForMeasure(MeasureBox& measure);
    juce::String getDominantChordForBeat(int measureIndex, int beatIndex);
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OverviewSheetComponent)
};

// コード+メロディ楽譜コンポーネント
class SheetMusicWindow::ContentComponent::ChordMelodySheetComponent : public juce::Component
                                                                     // private juce::Timer  // 削除：タイマー不要
{
public:
    ChordMelodySheetComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg);
    ~ChordMelodySheetComponent() override;
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    
    // タイマーコールバック（削除：ContentComponentの強制再描画に依存）
    // void timerCallback() override;
    
    // レイアウト更新メソッド（外部からアクセス可能）
    void updateLayout() { updateZoom(); }
    
    // 現在の再生位置を更新
    void updateCurrentPlayingMeasure();
    
    // 再生状態変化の通知
    void onPlaybackStateChanged(bool isPlaying);
    
    // スクロール位置の同期（ContentComponentから呼び出し）
    void updateScrollPosition();
    
    // 現在の再生小節を取得
    int getCurrentPlayingMeasure() const { return currentPlayingMeasure; }
    
    // 個別小節スケール管理
    void initializeBarScales(int numBars);  // 小節数に応じてスケール配列を初期化
    void setBarScale(int barIndex, float scale);  // 指定小節のスケールを設定
    float getBarScale(int barIndex) const;  // 指定小節のスケールを取得
    float getEffectiveScale(int barIndex) const;  // 全体スケール×個別スケールの実効値を取得
    void resetAllBarScales();  // 全ての個別小節スケールを1.0にリセット
    
private:
    // スクロール可能なコンテンツコンポーネント
    class ScrollableContent : public juce::Component
    {
    public:
        ScrollableContent(ChordMelodySheetComponent* parent);
        ~ScrollableContent() override;
        
        void paint(juce::Graphics& g) override;
        void resized() override;
        
        // マウスイベント処理
        void mouseDown(const juce::MouseEvent& event) override;
        void mouseDrag(const juce::MouseEvent& event) override;
        void mouseUp(const juce::MouseEvent& event) override;
        
    private:
        ChordMelodySheetComponent* parentComponent;
        
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScrollableContent)
    };
    
    MainComponent* mainComponent;
    SequencerGrid* sequencerGrid;
    ChordRegistrationComponent* chordRegistration;
    
    // UI要素
    juce::Slider zoomSlider;
    juce::Label zoomLabel;
    juce::TextButton resetScalesButton;
    
    // 表示定数
    static constexpr int MELODY_MIN_PITCH = 36;  // C2
    static constexpr int MELODY_MAX_PITCH = 84;  // C6
    static constexpr int PITCH_LINE_HEIGHT = 8; // 各ピッチラインの高さ（さらに縮小、12の2/3）
    static constexpr int STAFF_HEIGHT = (MELODY_MAX_PITCH - MELODY_MIN_PITCH + 1) * PITCH_LINE_HEIGHT;  // 音域に応じて自動計算
    static constexpr int LEFT_MARGIN = 80;       // 1小節目前の余白
    
    // レイアウト定数（行の高さと位置）
    static constexpr int ROW1_HEIGHT = 40;  // 1行目：40px（幅広く）
    static constexpr int ROW2_HEIGHT = 35;  // 2行目：35px（1行目よりも小さく）
    static constexpr int ROW3_HEIGHT = 30;  // 3行目：30px（2行目よりも小さく）
    static constexpr int ROW4_HEIGHT = 15;  // 4行目：15px（さらに小さく）
    static constexpr int ROW_Y_OFFSET = 5;   // 最初の行のyOffsetからの距離
    static constexpr int ROW_SPACING = 3;    // 行間の間隔（調整）
    
    // 計算された定数（上記の定数を使用）
    static constexpr int INFO_AREA_HEIGHT = ROW_Y_OFFSET + ROW1_HEIGHT + ROW_SPACING + ROW2_HEIGHT + ROW_SPACING + ROW3_HEIGHT + ROW_SPACING + ROW4_HEIGHT;  // 4行分の高さを定数で計算
    
    // スクロール関連
    juce::Viewport viewport;
    std::unique_ptr<ScrollableContent> scrollableContent;
    
    // 描画設定
    float pixelsPerTick = 1.0f;  // ChordMelody専用のズーム
    
    // 個別小節スケール設定
    std::vector<float> barScales;  // 各小節の個別スケール倍率（デフォルト1.0f）
    int draggingBarIndex = -1;     // 現在ドラッグ中の小節インデックス（-1は非ドラッグ状態）
    int lastMouseX = 0;            // ドラッグ開始時のマウスX座標
    
    // 再生状態
    int currentPlayingMeasure = -1;
    
    // メソッド
    void updateZoom();
    // void updateScrollPosition();  // publicセクションに移動
    void drawMelodyStaff(juce::Graphics& g, int startTick, int endTick, int yOffset);
    void drawMelodyNotes(juce::Graphics& g, int startTick, int endTick, int yOffset);
    void drawChordInfo(juce::Graphics& g, int startTick, int endTick, int yOffset);
    void drawInfoLabels(juce::Graphics& g, int startTick, int endTick, int yOffset);
    
    // ピッチ変換ヘルパー
    int pitchToY(int pitch, int staffYOffset) const;
    int getTransposedPitch(int originalPitch, int& octaveOffset) const;
    juce::String getOctaveOffsetString(int octaveOffset) const;
    
    // 個別スケール対応位置計算ヘルパー
    int tickToX(int tick) const;  // tickを個別スケールを考慮したX座標に変換
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordMelodySheetComponent)
};

// 完全版楽譜コンポーネント
class SheetMusicWindow::ContentComponent::CompleteSheetComponent : public juce::Component,
                                                                  private juce::Timer
{
public:
    CompleteSheetComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg);
    ~CompleteSheetComponent() override;
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    
    // タイマーコールバック
    void timerCallback() override;
    
private:
    MainComponent* mainComponent;
    SequencerGrid* sequencerGrid;
    ChordRegistrationComponent* chordRegistration;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CompleteSheetComponent)
}; 