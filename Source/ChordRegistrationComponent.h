#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "BarProperties.h"
#include "GridVisualConfig.h"

// 前方宣言
class MainComponent;
class SequencerGrid;

// コードの構造体
struct Chord {
    int startTick;
    int endTick;
    int row;  // 0: メイン, 1: オルタナティブ
    bool isSelected;
    
    // コードの設定
    juce::String prefix;
    juce::String root;
    juce::String chord3and7;
    juce::StringArray tensions;
    juce::String base;
    juce::String baseChord3and7;
    
    Chord(int start, int end, int r, bool selected = false)
        : startTick(start), endTick(end), row(r), isSelected(selected),
          prefix(""), root("?"), chord3and7(""), base(""), baseChord3and7("") {}
    
    // コードが有効かどうかをチェック
    bool isValid() const {
        return startTick >= 0 && endTick > startTick;
    }
    
    // コード表示文字列を生成
    juce::String getDisplayString() const {
        juce::String result;
        
        // Prefix
        if (prefix.isNotEmpty()) {
            result += "(" + prefix + "): ";
        }
        
        // Root + 3&7
        result += root;
        if (chord3and7.isNotEmpty()) {
            result += " " + chord3and7;
        }
        
        // Tensions
        if (!tensions.isEmpty()) {
            result += " (";
            for (int i = 0; i < tensions.size(); ++i) {
                if (i > 0) result += ", ";
                result += tensions[i];
            }
            result += ")";
        }
        
        // Base + BaseChord3&7
        if (base.isNotEmpty() || baseChord3and7.isNotEmpty()) {
            result += " / " + base;
            if (baseChord3and7.isNotEmpty()) {
                result += " " + baseChord3and7;
            }
        }
        
        return result;
    }
};

// グリッド線位置情報の構造体
struct ChordGridLinePosition {
    int tick;
    enum Type { Bar, Beat, Division } type;
    
    ChordGridLinePosition(int t, Type tp) : tick(t), type(tp) {}
};

// コード設定ウィンドウクラス
class ChordSettingsWindow : public juce::DocumentWindow,
                           public juce::ComboBox::Listener,
                           public juce::Button::Listener
{
public:
    ChordSettingsWindow(Chord& chord, std::function<void()> onUpdate, std::function<void()> onDelete);
    ~ChordSettingsWindow() override;
    
    void closeButtonPressed() override;
    void comboBoxChanged(juce::ComboBox* comboBoxThatHasChanged) override;
    void buttonClicked(juce::Button* button) override;

private:
    class ContentComponent : public juce::Component
    {
    public:
        ContentComponent(Chord& chord, std::function<void()> onUpdate, std::function<void()> onDelete);
        void paint(juce::Graphics& g) override;
        void resized() override;
        
        juce::ComboBox prefixCombo;
        juce::ComboBox rootCombo;
        juce::ComboBox chord3and7Combo;
        juce::ComboBox baseCombo;
        juce::ComboBox baseChord3and7Combo;
        
        // Tensions用のチェックボックス
        std::vector<std::unique_ptr<juce::ToggleButton>> tensionButtons;
        
        juce::TextButton applyButton;
        juce::TextButton deleteButton;
        
        // ChordSettingsWindowからアクセスするためpublicに移動
        Chord& chordRef;
        std::function<void()> updateCallback;
        
    private:
        std::function<void()> deleteCallback;
        
        void setupComboBoxes();
        void updateTensions();
    };
    
    std::unique_ptr<ContentComponent> content;
};

// コード登録UIコンポーネント
class ChordRegistrationComponent : public juce::Component,
                                 public juce::Timer
{
public:
    ChordRegistrationComponent(int numBars = 4);
    ~ChordRegistrationComponent() override;
    
    // Component のオーバーライド
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    
    // Timer のオーバーライド
    void timerCallback() override;
    
    // 小節関連のメソッド
    void setNumBars(int newNumBars);
    int getNumBars() const { return numBars; }
    
    // 小節プロパティの設定
    void setBarProperties(int barIndex, const BarProperties& barProperty);
    BarProperties getBarProperties(int barIndex) const;
    
    // スクロール位置同期
    void syncViewportPosition(int newX, int newY);
    
    // 参照設定
    void setMainComponent(MainComponent* main) { mainComponent = main; }
    void setSequencerGrid(SequencerGrid* grid) { sequencerGrid = grid; }
    
    // 座標変換
    int tickToX(int tick) const;
    int tickToXWithoutScroll(int tick) const;  // スクロールオフセットを考慮しない座標計算
    int xToTick(int x) const;
    int yToRow(int y) const;
    int rowToY(int row) const;
    
    // ピクセル/ティック設定
    void setPixelsPerTick(float newValue);
    float getPixelsPerTick() const { return pixelsPerTick; }
    
    // 総ティック数を計算
    int getTotalTicks() const;
    
    // グリッド線位置を探すメソッド
    int findLeftGridPosition(int tick) const;
    int findRightGridPosition(int tick) const;
    
    // コード重複処理メソッド
    void removeOverlappingChords(int startTick, int endTick, int row);
    
    // コード検索メソッド（public）
    Chord* getChordAt(int tick, int row);
    
    // 指定tickでのコード取得メソッド
    Chord getChordAtTick(int tick) const;
    Chord getAlternativeChordAtTick(int tick) const;
    
    // コードフォーマット（public）
    juce::String formatChordText(const Chord& chord) const;
    
    // グリッドサイズ更新
    void updateGridSize();
    
    // グリッド線位置計算
    void calculateGridLinePositions();
    
    // コードの調整（totalTicksに基づいて削除または右端を削る）
    void adjustChordsToTotalTicks();

    // ドラッグ関連の状態
    bool isDragging = false;
    int dragStartX = 0;
    int dragStartY = 0;
    int dragStartTick = 0;
    int dragEndTick = 0;
    int dragRow = 0;
    
    // コード伸張関連の状態
    bool isChordResizeMode = false;
    bool isResizing = false;
    Chord* resizingChord = nullptr;
    bool isResizingStart = false;  // true: 開始位置をリサイズ, false: 終了位置をリサイズ
    int originalStartTick = 0;
    int originalEndTick = 0;
    
    // 選択状態
    Chord* selectedChord = nullptr;
    
    // コンポーネント参照
    MainComponent* mainComponent = nullptr;
    SequencerGrid* sequencerGrid = nullptr;
    
    // 表示関連
    float pixelsPerTick = 0.5f;
    int scrollOffsetX = 0;
    int scrollOffsetY = 0;
    
    // 小節関連
    int numBars = 4;
    std::vector<BarProperties> barProperties;
    std::vector<ChordGridLinePosition> gridLinePositions;
    
    // コード管理
    std::vector<Chord> chords;
    
    // コード伸張機能のメソッド
    bool isChordResizeModeActive() const;
    bool isPointOnChordEdge(int x, int y, Chord& chord, bool& isStartEdge);
    void updateMouseCursor(const juce::MouseEvent& event);
    void startChordResize(Chord* chord, bool isStartEdge);
    void updateChordResize(int newTick);
    void finishChordResize();

    // コード設定ウィンドウを開くメソッド
    void openChordSettingsWindow(Chord& chord);

private:
    // プライベートメソッド
    void createOrUpdateChord(int startTick, int endTick, int row);
    void selectChord(Chord* chord);
    void deselectChord();
    void deleteSelectedChord();
    void updateChordDisplay();
    
    // 描画メソッド
    void drawGrid(juce::Graphics& g);
    void drawChords(juce::Graphics& g);
    void drawChord(juce::Graphics& g, const Chord& chord) const;
    void drawDragPreview(juce::Graphics& g) const;
    
    // ユーティリティメソッド
    Chord* findChordAt(int tick, int row);
    
    // 定数
    static constexpr int ROW_HEIGHT = 50;
    int ROW_LABEL_WIDTH = 100;  // 見出し欄の幅（変更可能）
    static constexpr int NUM_ROWS = 2;
    int gridWidth = 0;
    int gridHeight = 0;
    
    // コード設定ウィンドウ
    std::unique_ptr<ChordSettingsWindow> currentSettingsWindow;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordRegistrationComponent)
}; 