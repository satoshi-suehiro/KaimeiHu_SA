#include "BarSettingsComponent.h"
#include "SequencerGrid.h"
#include "GridVisualConfig.h"

//==============================================================================
// BarSettingsComponent
//==============================================================================

BarSettingsComponent::BarSettingsComponent(SequencerGrid* g)
    : grid(g)
{
    canvas = std::make_unique<BarSettingsCanvas>(g);
    addAndMakeVisible(viewport);
    viewport.setViewedComponent(canvas.get(), false);
    viewport.setScrollBarsShown(false, false);
}

BarSettingsComponent::~BarSettingsComponent()
{
}

void BarSettingsComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(
        GridVisualConfig::BACKGROUND_COLOR_R,
        GridVisualConfig::BACKGROUND_COLOR_G,
        GridVisualConfig::BACKGROUND_COLOR_B
    ));
}

void BarSettingsComponent::resized()
{
    viewport.setBounds(getLocalBounds());
    canvas->updateSize();
}

void BarSettingsComponent::syncViewportPosition(int newX, int newY)
{
    // まずキャンバスサイズが最新か確認
    int expectedWidth = grid->tickToX(grid->getTotalTicks());
    if (canvas->getWidth() != expectedWidth)
    {
        // サイズが異なる場合は更新
        canvas->updateSize();
    }
    
    // スクロール位置を設定
    viewport.setViewPosition(newX, newY);
}

void BarSettingsComponent::comboBoxChanged(juce::ComboBox*)
{
    // 親クラスからのコンボボックス変更はなし
}

//==============================================================================
// BarSettingsCanvas
//==============================================================================

BarSettingsComponent::BarSettingsCanvas::BarSettingsCanvas(SequencerGrid* g)
    : grid(g)
{
    // 小節ごとにパネルを作成
    updateSize();
}

void BarSettingsComponent::BarSettingsCanvas::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(
        GridVisualConfig::BACKGROUND_COLOR_R,
        GridVisualConfig::BACKGROUND_COLOR_G,
        GridVisualConfig::BACKGROUND_COLOR_B
    ));
}

void BarSettingsComponent::BarSettingsCanvas::resized()
{
    // 小節パネルの位置更新
    int x = 0;
    for (int i = 0; i < grid->getNumBars(); ++i)
    {
        // 小節の位置と幅を計算
        int barStartTick = grid->getTickPositionForBar(i);
        int barEndTick = (i < grid->getNumBars() - 1) ? 
                         grid->getTickPositionForBar(i + 1) : 
                         grid->getTotalTicks();
        int barWidth = grid->tickToX(barEndTick) - grid->tickToX(barStartTick);
        
        // パネルの位置設定
        int panelX = grid->tickToX(barStartTick);
        if (i < panels.size())
        {
            panels[i]->setBounds(panelX, 0, barWidth, getHeight());
        }
    }
}

void BarSettingsComponent::BarSettingsCanvas::updateSize()
{
    // 小節数に応じてパネルを調整
    int numBars = grid->getNumBars();
    
    // 小節数が変わった場合、パネルを追加または削除
    while (panels.size() < numBars)
    {
        auto panel = new BarSettingsPanel(grid, panels.size());
        panels.add(panel);
        addAndMakeVisible(panel);
    }
    
    while (panels.size() > numBars)
    {
        panels.removeLast();
    }
    
    // キャンバスのサイズを計算（各小節の幅の合計）
    int totalWidth = grid->tickToX(grid->getTotalTicks());
    
    // 各小節パネルの位置とサイズを更新
    for (int i = 0; i < panels.size(); ++i)
    {
        // 小節の位置と幅を計算
        int barStartTick = grid->getTickPositionForBar(i);
        int barEndTick = (i < grid->getNumBars() - 1) ? 
                        grid->getTickPositionForBar(i + 1) : 
                        grid->getTotalTicks();
        
        // グリッドの座標系でのX位置に変換
        int startX = grid->tickToX(barStartTick);
        int endX = grid->tickToX(barEndTick);
        int barWidth = endX - startX;
        
        // パネルの位置設定
        panels[i]->setBounds(startX, 0, barWidth, getHeight());
    }
    
    // キャンバスのサイズを更新
    setSize(totalWidth, 120);
}

//==============================================================================
// BarSettingsPanel
//==============================================================================

BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::BarSettingsPanel(SequencerGrid* g, int index)
    : grid(g),
      barIndex(index)
{
    // 拍子の分子コンボボックス
    numeratorCombo.addItemList({"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"}, 1);
    numeratorCombo.addListener(this);
    addAndMakeVisible(numeratorCombo);
    
    // 日本語の代わりに英語表記を使用
    numeratorLabel.setText("Beats", juce::dontSendNotification);
    numeratorLabel.attachToComponent(&numeratorCombo, false);
    addAndMakeVisible(numeratorLabel);
    
    // 拍子の分母コンボボックス
    denominatorCombo.addItem("2", 2);
    denominatorCombo.addItem("4", 4);
    denominatorCombo.addItem("8", 8);
    denominatorCombo.addItem("16", 16);
    denominatorCombo.addItem("32", 32);
    denominatorCombo.addItem("64", 64);
    denominatorCombo.addListener(this);
    addAndMakeVisible(denominatorCombo);
    
    // 日本語の代わりに英語表記を使用
    denominatorLabel.setText("Note Value", juce::dontSendNotification);
    denominatorLabel.attachToComponent(&denominatorCombo, false);
    addAndMakeVisible(denominatorLabel);
    
    // 分割数コンボボックス
    subdivisionCombo.addItemList({"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"}, 1);
    subdivisionCombo.addListener(this);
    addAndMakeVisible(subdivisionCombo);
    
    // 日本語の代わりに英語表記を使用
    subdivisionLabel.setText("Division", juce::dontSendNotification);
    subdivisionLabel.attachToComponent(&subdivisionCombo, false);
    addAndMakeVisible(subdivisionLabel);
    
    // ループ回数コンボボックス（スライダーから変更）
    loopCountCombo.addItemList({"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "32", "64"}, 1);
    loopCountCombo.addListener(this);
    loopCountCombo.setEnabled(true); // 有効に変更
    addChildComponent(loopCountCombo); // 最初は非表示
    
    // 日本語の代わりに英語表記を使用
    loopCountLabel.setText("Loop Count", juce::dontSendNotification);
    loopCountLabel.attachToComponent(&loopCountCombo, false);
    addChildComponent(loopCountLabel); // 最初は非表示
    
    // 現在の設定を読み込む
    updateSettings();
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::paint(juce::Graphics& g)
{
    // 背景
    g.fillAll(juce::Colours::darkgrey.darker(0.2f));
    
    // ループマーカーの有無に応じて色を変更
    if (grid->hasLoopMarker(barIndex))
    {
        // ループマーカーがある場合は緑色の強調表示
        g.setColour(juce::Colour(
            GridVisualConfig::LOOP_MARKER_COLOR_R,
            GridVisualConfig::LOOP_MARKER_COLOR_G,
            GridVisualConfig::LOOP_MARKER_COLOR_B
        ).withAlpha(0.3f));
        g.fillRect(getLocalBounds());
        
        // ループ回数表示が有効な場合
        if (showLoopIteration && maxLoopIterations > 0)
        {
            // ループの現在の反復回数/最大反復回数を表示
            // 表示上の調整：現在の反復回数から1引いて表示する
            int displayIteration = currentLoopIteration;
            juce::String loopText = juce::String(displayIteration) + "/" + juce::String(maxLoopIterations);
            
            // 表示位置（パネルの右上）
            juce::Rectangle<int> loopCountBounds(getWidth() - 60, 10, 50, 25);
            
            // 背景を描画
            g.setColour(juce::Colour(
                GridVisualConfig::LOOP_MARKER_COLOR_R,
                GridVisualConfig::LOOP_MARKER_COLOR_G,
                GridVisualConfig::LOOP_MARKER_COLOR_B
            ).withAlpha(0.7f));
            g.fillRoundedRectangle(loopCountBounds.toFloat(), 4.0f);
            
            // テキストを描画
            g.setColour(juce::Colours::white);
            g.setFont(GridVisualConfig::LOOP_COUNT_FONT_SIZE);
            g.drawText(loopText, loopCountBounds, juce::Justification::centred, false);
        }
    }
    
    // 小節番号を表示
    g.setColour(juce::Colours::white);
    g.setFont(14.0f);
    g.drawText("Bar " + juce::String(barIndex + 1), 10, 10, 100, 20, juce::Justification::left, false);
    
    // 枠線
    g.setColour(juce::Colours::black);
    g.drawRect(getLocalBounds());
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::resized()
{
    auto area = getLocalBounds();
    
    // タイトル部分を除外
    area.removeFromTop(25);
    
    // 各コントロールを均等に配置
    int controlWidth = juce::jmin(80, area.getWidth() / 3);
    
    // ループマーカーがある場合はループカウントコンボボックスを表示
    if (grid->hasLoopMarker(barIndex))
    {
        numeratorCombo.setBounds(area.removeFromLeft(controlWidth).reduced(5, 15).withTrimmedTop(15));
        denominatorCombo.setBounds(area.removeFromLeft(controlWidth).reduced(5, 15).withTrimmedTop(15));
        subdivisionCombo.setBounds(area.removeFromLeft(controlWidth).reduced(5, 15).withTrimmedTop(15));
        loopCountCombo.setBounds(area.removeFromLeft(controlWidth).reduced(5, 15).withTrimmedTop(15));
    }
    else
    {
        // ループマーカーがなければ3つのコントロールを均等に
        controlWidth = juce::jmin(80, area.getWidth() / 3);
        numeratorCombo.setBounds(area.removeFromLeft(controlWidth).reduced(5, 15).withTrimmedTop(15));
        denominatorCombo.setBounds(area.removeFromLeft(controlWidth).reduced(5, 15).withTrimmedTop(15));
        subdivisionCombo.setBounds(area.removeFromLeft(controlWidth).reduced(5, 15).withTrimmedTop(15));
    }
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::updateSettings()
{
    isUpdating = true;
    
    // 現在の拍子設定を取得
    TimeSignature timeSig = grid->getTimeSignature(barIndex);
    
    // UIに反映
    numeratorCombo.setSelectedId(timeSig.numerator, juce::dontSendNotification);
    
    // 分母値をコンボボックスの適切な項目に設定
    int denominatorValue = 4; // デフォルト値
    
    switch (static_cast<int>(timeSig.denominator))
    {
        case static_cast<int>(TimeSignatureDenominator::HALF_NOTE):
            denominatorValue = 2;
            break;
        case static_cast<int>(TimeSignatureDenominator::QUARTER_NOTE):
            denominatorValue = 4;
            break;
        case static_cast<int>(TimeSignatureDenominator::EIGHTH_NOTE):
            denominatorValue = 8;
            break;
        case static_cast<int>(TimeSignatureDenominator::SIXTEENTH_NOTE):
            denominatorValue = 16;
            break;
        case static_cast<int>(TimeSignatureDenominator::THIRTY_SECOND_NOTE):
            denominatorValue = 32;
            break;
        case static_cast<int>(TimeSignatureDenominator::SIXTY_FOURTH_NOTE):
            denominatorValue = 64;
            break;
    }
    
    denominatorCombo.setSelectedId(denominatorValue, juce::dontSendNotification);
    
    // 分割数
    subdivisionCombo.setSelectedId(timeSig.subdivisions, juce::dontSendNotification);
    
    // ループマーカーの状態を更新
    updateLoopCountVisibility();
    
    isUpdating = false;
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::updateLoopCountVisibility()
{
    // ループマーカーの有無に応じてループカウントコンボボックスの表示/非表示を切り替え
    bool hasMarker = grid->hasLoopMarker(barIndex);
    loopCountCombo.setVisible(hasMarker);
    loopCountLabel.setVisible(hasMarker);
    
    if (hasMarker)
    {
        // ループカウントコンボボックスを有効化
        loopCountCombo.setEnabled(true);
        
        // ループカウントを取得して設定
        int loopCount = grid->getLoopMarkerCount(barIndex);
        
        // コンボボックスに直接値がない場合は、最も近い値を選択
        int selectedIndex = 0;
        
        // 標準値として直接ある場合
        if (loopCount <= 16 || loopCount == 32 || loopCount == 64)
        {
            // 0はインデックス0, 1はインデックス1...
            selectedIndex = (loopCount <= 16) ? loopCount : (loopCount == 32) ? 17 : 18;
        }
        else
        {
            // 近い値を探す（省略）
            if (loopCount > 16 && loopCount < 32)
                selectedIndex = 17; // 32を選択
            else if (loopCount > 32)
                selectedIndex = 18; // 64を選択
            else
                selectedIndex = loopCount; // 16以下ならそのまま
        }
        
        loopCountCombo.setSelectedItemIndex(selectedIndex, juce::dontSendNotification);
    }
    
    resized(); // レイアウトを更新
}

TimeSignature BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::getTimeSignature() const
{
    // 現在のUI値からTimeSignatureを構築
    int num = numeratorCombo.getSelectedId();
    int subdiv = subdivisionCombo.getSelectedId();
    
    TimeSignatureDenominator denom;
    switch (denominatorCombo.getSelectedId())
    {
        case 2:
            denom = TimeSignatureDenominator::HALF_NOTE;
            break;
        case 8:
            denom = TimeSignatureDenominator::EIGHTH_NOTE;
            break;
        case 16:
            denom = TimeSignatureDenominator::SIXTEENTH_NOTE;
            break;
        case 32:
            denom = TimeSignatureDenominator::THIRTY_SECOND_NOTE;
            break;
        case 64:
            denom = TimeSignatureDenominator::SIXTY_FOURTH_NOTE;
            break;
        case 4:
        default:
            denom = TimeSignatureDenominator::QUARTER_NOTE;
            break;
    }
    
    return TimeSignature(denom, num, subdiv);
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::comboBoxChanged(juce::ComboBox* comboBox)
{
    if (isUpdating)
        return;
    
    if (comboBox == &denominatorCombo || comboBox == &numeratorCombo || comboBox == &subdivisionCombo)
    {
        // 拍子の分母、分子、または分割数が変更された場合
        TimeSignature timeSig = getTimeSignature();
        grid->setTimeSignature(barIndex, timeSig);
        
        // ループマーカーの状態を更新する必要がある場合
        updateLoopCountVisibility();
        
        // キャンバスのサイズと位置を更新
        BarSettingsCanvas* parentCanvas = dynamic_cast<BarSettingsCanvas*>(getParentComponent());
        if (parentCanvas != nullptr)
        {
            // キャンバスサイズの更新
            parentCanvas->updateSize();
            parentCanvas->repaint();
        }
    }
    else if (comboBox == &loopCountCombo)
    {
        // ループカウント値を取得
        int loopCount = 0;
        int selectedIndex = loopCountCombo.getSelectedItemIndex();
        
        // インデックスから値を取得
        if (selectedIndex <= 16)
            loopCount = selectedIndex;
        else if (selectedIndex == 17)
            loopCount = 32;
        else if (selectedIndex == 18)
            loopCount = 64;
        
        // ループカウントを設定
        grid->setLoopMarkerCount(barIndex, loopCount);
    }
}

// SequencerGrid.cpp から呼び出せるように修正
// SequencerGrid::toggleLoopMarker 内で呼び出す
void BarSettingsComponent::updateLoopMarkerUI(int barIndex)
{
    // 指定された小節インデックスのパネルを取得
    for (auto* panel : canvas->panels)
    {
        if (panel->getBarIndex() == barIndex)
        {
            // ループマーカーの状態を更新
            panel->updateLoopCountVisibility();
            break;
        }
    }
}

// ループ反復回数を更新
void BarSettingsComponent::updateLoopIterationCount(int barIndex, int currentIteration, int maxIterations)
{
    if (canvas != nullptr)
    {
        canvas->updateLoopIterationCount(barIndex, currentIteration, maxIterations);
    }
}

void BarSettingsComponent::BarSettingsCanvas::updateLoopIterationCount(int barIndex, int currentIteration, int maxIterations)
{
    // 該当する小節のパネルを探してループ反復回数を更新
    for (auto* panel : panels)
    {
        if (panel->barIndex == barIndex)
        {
            panel->updateLoopIterationCount(currentIteration, maxIterations);
            panel->repaint();
            break;
        }
    }
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::updateLoopIterationCount(int currentIteration, int maxIterations)
{
    currentLoopIteration = currentIteration;
    maxLoopIterations = maxIterations;
    showLoopIteration = (maxIterations > 0);
    repaint();
} 