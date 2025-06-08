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
            result += " on " + base;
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
    
    // グリッドサイズ更新
    void updateGridSize();
    
    // グリッド線位置計算
    void calculateGridLinePositions();
    
    // コードの調整（totalTicksに基づいて削除または右端を削る）
    void adjustChordsToTotalTicks();

    // ドラッグ状態
    bool isDragging;
    int dragStartTick;
    int dragCurrentTick;
    int dragRow;
    
    // コード設定ウィンドウを開くメソッド
    void openChordSettingsWindow(Chord& chord);

private:
    // メンバー変数
    std::vector<Chord> chords;
    std::vector<ChordGridLinePosition> gridLinePositions;
    std::vector<BarProperties> barProperties;
    float pixelsPerTick;
    int numBars;
    int gridWidth;
    int gridHeight;
    static constexpr int ROW_HEIGHT = 50;
    int ROW_LABEL_WIDTH;  // 見出し欄の幅（変更可能）
    static constexpr int NUM_ROWS = 2;
    
    // スクロール同期用
    int scrollOffsetX;
    
    // 選択されたコード
    Chord* selectedChord;
    
    // コード設定ウィンドウ
    std::unique_ptr<ChordSettingsWindow> currentSettingsWindow;
    
    // 参照
    MainComponent* mainComponent;
    SequencerGrid* sequencerGrid;
    
    // プライベートメソッド
    void createOrUpdateChord(int startTick, int endTick, int row);
    void selectChord(Chord* chord);
    void deselectChord();
    void deleteSelectedChord();
    void updateChordDisplay();
    
    // グリッド描画
    void drawGrid(juce::Graphics& g);
    void drawChords(juce::Graphics& g);
    void drawChord(juce::Graphics& g, const Chord& chord) const;
    void drawDragPreview(juce::Graphics& g) const;
    
    // コード検索
    Chord* findChordAt(int tick, int row);
    
    // コードテキスト生成
    juce::String formatChordText(const Chord& chord) const;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordRegistrationComponent)
}; 