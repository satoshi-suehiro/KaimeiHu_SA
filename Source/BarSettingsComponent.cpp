#include "BarSettingsComponent.h"
#include "SequencerGrid.h"
#include "GridVisualConfig.h"
#include "PitchUtils.h"
#include "MainComponent.h"

//==============================================================================
// BarSettingsComponent
//==============================================================================

BarSettingsComponent::BarSettingsComponent(SequencerGrid* g, MainComponent* mainComp)
    : grid(g), mainComponent(mainComp)
{
    canvas = std::make_unique<BarSettingsCanvas>(g, mainComp);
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
    // ピッチインジケーターの幅と同じ左側のスペースを確保
    int pitchIndicatorWidth = 60;  // MainComponentと同じ値を使用
    
    auto area = getLocalBounds();
    // 左側にピッチインジケーターと同じ幅の空間を追加
    area.removeFromLeft(pitchIndicatorWidth);
    
    // ビューポートを残りのスペースに配置
    viewport.setBounds(area);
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

// 全体のDoが変更されたときの処理
void BarSettingsComponent::globalBasePitchChanged()
{
    // キャンバス内の各パネルに通知
    if (canvas != nullptr)
    {
        canvas->globalBasePitchChanged();
    }
}

//==============================================================================
// BarSettingsCanvas
//==============================================================================

BarSettingsComponent::BarSettingsCanvas::BarSettingsCanvas(SequencerGrid* g, MainComponent* mainComp)
    : grid(g), mainComponent(mainComp)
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
        auto panel = new BarSettingsPanel(grid, mainComponent, panels.size());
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
    
    // キャンバスのサイズを更新（小さくして余白を調整）
    setSize(totalWidth, 240); // 高さを240に増やして4行対応
}

// 全体のDoが変更されたときの処理
void BarSettingsComponent::BarSettingsCanvas::globalBasePitchChanged()
{
    // 各パネルに変更を通知
    for (auto* panel : panels)
    {
        panel->updateActualBasePitch();
    }
}

// ループ反復回数を更新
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

//==============================================================================
// BarSettingsPanel
//==============================================================================

BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::BarSettingsPanel(SequencerGrid* g, MainComponent* mainComp, int index)
    : grid(g),
      mainComponent(mainComp),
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
    
    // Doの関係性コンボボックス
    doRelationCombo.addItem("orig", 1);
    doRelationCombo.addItem("+#1 (+b11)", 2);
    doRelationCombo.addItem("+#2 (+b10)", 3);
    doRelationCombo.addItem("+#3 (+b9)", 4);
    doRelationCombo.addItem("+#4 (+b8)", 5);
    doRelationCombo.addItem("+#5 (+b7)", 6);
    doRelationCombo.addItem("+b6 (+#6)", 7);
    doRelationCombo.addItem("+b5 (+#7)", 8);
    doRelationCombo.addItem("+b4 (+#8)", 9);
    doRelationCombo.addItem("+b3 (+#9)", 10);
    doRelationCombo.addItem("+b2 (+#10)", 11);
    doRelationCombo.addItem("+b1 (+#11)", 12);
    doRelationCombo.addListener(this);
    addAndMakeVisible(doRelationCombo);
    
    // Doの関係性ラベル
    doRelationLabel.setText("Do Relation", juce::dontSendNotification);
    doRelationLabel.attachToComponent(&doRelationCombo, false);
    addAndMakeVisible(doRelationLabel);
    
    // 実際のピッチ（計算結果）表示ラベル
    actualPitchLabel.setText("", juce::dontSendNotification);
    actualPitchLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(actualPitchLabel);
    
    // ループ回数コンボボックス
    loopCountCombo.addItemList({"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "32", "64"}, 1);
    loopCountCombo.addListener(this);
    loopCountCombo.setEnabled(true); // 有効に変更
    addChildComponent(loopCountCombo); // 最初は非表示
    
    // 日本語の代わりに英語表記を使用
    loopCountLabel.setText("Loop Count", juce::dontSendNotification);
    loopCountLabel.attachToComponent(&loopCountCombo, false);
    addChildComponent(loopCountLabel); // 最初は非表示
    
    // リハーサルマーク入力欄
    rehearsalMarkEditor.setMultiLine(false);
    rehearsalMarkEditor.setReturnKeyStartsNewLine(false);
    rehearsalMarkEditor.setTextToShowWhenEmpty("Rehearsal Mark", juce::Colours::grey);
    rehearsalMarkEditor.addListener(this);
    addAndMakeVisible(rehearsalMarkEditor);
    
    rehearsalMarkLabel.setText("Rehearsal", juce::dontSendNotification);
    rehearsalMarkLabel.attachToComponent(&rehearsalMarkEditor, false);
    addAndMakeVisible(rehearsalMarkLabel);
    
    // 「Apply to All」ボタンの設定
    applyToAllButton.setLookAndFeel(&smallButtonLookAndFeel); // カスタムLookAndFeelを適用
    applyToAllButton.setButtonText(juce::String(juce::CharPointer_UTF8(">>")));
    applyToAllButton.setColour(juce::TextButton::buttonColourId, juce::Colours::green.darker(0.2f));
    applyToAllButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    applyToAllButton.setTooltip("Apply the current bar's settings to all subsequent bars");
    applyToAllButton.onClick = [this]() { applySettingsToAllSubsequentBars(); };
    addAndMakeVisible(applyToAllButton);
    
    // 現在の設定を読み込む
    updateSettings();
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::paint(juce::Graphics& g)
{
    // 背景
    g.fillAll(juce::Colours::darkgrey.darker(0.2f));
    
    // 行の高さを計算（4行に分ける）
    int rowHeight = getHeight() / 4;
    
    // 1行目に小節番号を表示 - より上部に配置
    g.setColour(juce::Colours::white);
    g.setFont(14.0f);
    g.drawText("Bar " + juce::String(barIndex + 1), 10, 5, 100, rowHeight - 5, juce::Justification::topLeft, false);
    
    // 1行目にリハーサルマークを表示（Apply to Allボタンの左側）
    juce::String currentRehearsalMark = getCurrentRehearsalMark();
    if (currentRehearsalMark.isNotEmpty())
    {
        g.setColour(juce::Colours::yellow);
        g.setFont(15.0f);
        int titleLabelWidth = 100;
        int rehearsalMarkDisplayWidth = 100;
        int adjustment = -50;
        int spacing = 15;
        int rehearsalMarkX = titleLabelWidth + spacing + adjustment;
        g.drawText("[" + currentRehearsalMark + "]", rehearsalMarkX, 5, rehearsalMarkDisplayWidth, rowHeight - 5, juce::Justification::topLeft);
    }
    
    // 4行目にループ回数表示（ループマーカーがある場合のみ）
    if (grid->hasLoopMarker(barIndex) && maxLoopIterations > 0)
    {
        g.setColour(juce::Colours::lightgreen);
        g.setFont(14.0f);
        
        juce::String loopText;
        if (currentLoopIteration > 0) 
        {
            // 現在の反復回数を表示 (現在の回数 / 最大回数)
            loopText = juce::String(currentLoopIteration) + " / " + juce::String(maxLoopIterations);
        }
        else
        {
            // 最大回数のみ表示
            loopText = "0 / " + juce::String(maxLoopIterations);
        }
        
        g.drawText(loopText, getWidth() - 100, getHeight() - rowHeight + 12, 90, rowHeight - 12, juce::Justification::right, false);
    }
    
    // 小節間の区切り線を描画
    g.setColour(juce::Colours::darkgrey.darker(0.5f));
    g.drawLine(getWidth() - 1, 0, getWidth() - 1, getHeight(), 1.0f);
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::resized()
{
    // 4行レイアウトの実装
    auto area = getLocalBounds();
    
    // 各行のエリアを確保（行間を広めにとる）
    auto firstRow = area.removeFromTop(area.getHeight() / 4);    // 1行目: タイトル（小節番号）
    auto secondRow = area.removeFromTop(area.getHeight() / 3);   // 2行目: Beat, Note, Division
    auto thirdRow = area.removeFromTop(area.getHeight() / 2);    // 3行目: Do Relation, Actual Pitch
    auto fourthRow = area;                                       // 4行目: ループカウント設定

    // 行の余白を設定
    firstRow.reduce(2, 10);
    secondRow.reduce(2, 12);
    thirdRow.reduce(2, 12);
    fourthRow.reduce(2, 12);
    
    // 各コントロールの幅を計算
    int controlWidth = juce::jmin(70, secondRow.getWidth() / 3);
    
    // 2行目のコントロール配置（BeatとNoteとDivision）
    // 左詰めで配置
    int leftMargin = 10;
    int spacing = 15;
    int xPos = leftMargin;
    
    numeratorCombo.setBounds(secondRow.getX() + xPos, secondRow.getY(), controlWidth, secondRow.getHeight() - 12);
    xPos += controlWidth + spacing;
    
    denominatorCombo.setBounds(secondRow.getX() + xPos, secondRow.getY(), controlWidth, secondRow.getHeight() - 12);
    xPos += controlWidth + spacing;
    
    subdivisionCombo.setBounds(secondRow.getX() + xPos, secondRow.getY(), controlWidth, secondRow.getHeight() - 12);
    
    // 1行目に「Apply to All」ボタンを配置 - リハーサルマーク表示の右側に配置
    int applyButtonWidth = 40;
    int titleLabelWidth = 100;
    int adjustment = -50;
    int rehearsalMarkDisplayWidth = 100; // リハーサルマーク表示領域の幅
    int applyButtonX = titleLabelWidth + spacing + rehearsalMarkDisplayWidth + spacing + adjustment;
    
    applyToAllButton.setBounds(firstRow.getX() + applyButtonX, firstRow.getY() + 2, 
                              applyButtonWidth, firstRow.getHeight() - 16);
    
    // 3行目: Doの関係性コンボボックス
    int doRelationWidth = juce::jmin(120, thirdRow.getWidth() / 2);
    doRelationCombo.setBounds(thirdRow.getX() + leftMargin, thirdRow.getY(), doRelationWidth, thirdRow.getHeight() - 12);
    
    // 3行目: 実際のピッチ表示ラベル（Doの関係性の右側）
    int labelWidth = 170;
    actualPitchLabel.setFont(juce::Font(16.0f)); // フォントサイズを16ptに設定
    actualPitchLabel.setBounds(thirdRow.getX() + leftMargin + doRelationWidth + spacing, thirdRow.getY(), 
                              labelWidth, thirdRow.getHeight() - 12);
    
    // 4行目: リハーサルマーク入力欄（左側）
    int rehearsalMarkWidth = 80;
    rehearsalMarkEditor.setBounds(fourthRow.getX() + leftMargin, fourthRow.getY(), rehearsalMarkWidth, fourthRow.getHeight() - 12);
    
    // 4行目: ループカウント設定（リハーサルマークの右側）
    if (grid->hasLoopMarker(barIndex))
    {
        int loopCountX = leftMargin + rehearsalMarkWidth + spacing;
        loopCountCombo.setBounds(fourthRow.getX() + loopCountX, fourthRow.getY(), controlWidth, fourthRow.getHeight() - 12);
    }
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::updateSettings()
{
    isUpdating = true;
    
    // 現在の拍子設定を取得
    BarProperties barProperty = grid->getBarProperties(barIndex);
    
    // UIに反映
    numeratorCombo.setSelectedId(barProperty.numerator, juce::dontSendNotification);
    
    // 分母値をコンボボックスの適切な項目に設定
    int denominatorValue = 4; // デフォルト値
    
    switch (static_cast<int>(barProperty.denominator))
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
    subdivisionCombo.setSelectedId(barProperty.subdivisions, juce::dontSendNotification);
    
    // Doの関係性
    doRelationCombo.setSelectedId(barProperty.doRelationId, juce::dontSendNotification);
    
    // 実際のbasePitchを表示
    updateActualBasePitch();
    
    // ループマーカーの状態を更新
    updateLoopCountVisibility();
    
    // リハーサルマークを設定
    rehearsalMarkEditor.setText(barProperty.rehearsalMark, juce::dontSendNotification);
    
    isUpdating = false;
}

// 実際のbasePitchを更新して表示
void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::updateActualBasePitch()
{
    // 現在の小節のbasePitchを取得
    int basePitch = grid->getBasePitch(barIndex);
    static const char* noteNames[] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };

    juce::String displayText = "";

    // 前の小節のbasePitchとの差を計算（最初の小節以外）
    if (barIndex > 0)
    {
        int prevBasePitch = grid->getBasePitch(barIndex - 1);
        if (prevBasePitch != basePitch)
        {
            // 差分を計算（0-11の範囲に正規化）
            int diff = (basePitch - prevBasePitch + 12) % 12;
            
            // 関係性の表を定義
            static const char* relations[] = {
                "",     // 0（差がない場合は表示しない）
                "+b5 (+#7)",
                "+#2 (+b10)",
                "+b3 (+#9)",
                "+#4 (+b8)",
                "+b1 (+#11)",
                "+b6 (+#6)",
                "+#1 (+b11)",
                "+b4 (+#8)",
                "+#3 (+b9)",
                "+b2 (+#10)",
                "+#5 (+b7)"
            };
            
            // 差分が0でない場合のみ関係性を表示
            if (diff > 0) {
                displayText += juce::String(relations[diff]) + "    ";
            }
        }
    }

    // 基本のピッチ名を表示
    displayText += "Do: " + juce::String(noteNames[basePitch]);
    
    actualPitchLabel.setText(displayText, juce::dontSendNotification);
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

BarProperties BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::getBarProperties() const
{
    // 現在のUI値からBarPropertiesを構築
    int num = numeratorCombo.getSelectedId();
    int subdiv = subdivisionCombo.getSelectedId();
    int doRelationId = doRelationCombo.getSelectedId();
    juce::String rehearsalMark = rehearsalMarkEditor.getText();
    
    // 現在の小節のbasePitchを取得（直接変更しない）
    int basePitch = grid->getBasePitch(barIndex);
    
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
    
    return BarProperties(denom, num, subdiv, basePitch, doRelationId, rehearsalMark);
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::comboBoxChanged(juce::ComboBox* comboBox)
{
    if (isUpdating)
        return;
    
    if (comboBox == &denominatorCombo || comboBox == &numeratorCombo || comboBox == &subdivisionCombo)
    {
        // 拍子の分母、分子、または分割数が変更された場合
        BarProperties barProperty = getBarProperties();
        grid->setBarProperties(barIndex, barProperty);
        
        // MainComponentに変更を通知
        if (mainComponent != nullptr)
        {
            mainComponent->onBarSettingsChanged(barIndex);
        }
        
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
    else if (comboBox == &doRelationCombo)
    {
        // Doの関係性が変更された場合
        int relationId = doRelationCombo.getSelectedId();
        grid->setDoRelationId(barIndex, relationId);
        
        // MainComponentに変更を通知
        if (mainComponent != nullptr)
        {
            mainComponent->onBarSettingsChanged(barIndex);
        }
        
        // 実際のbasePitchを更新表示
        updateActualBasePitch();
        
        // 次の小節のupdateActualBasePitchも呼び出す（調関係表示の更新のため）
        BarSettingsCanvas* parentCanvas = dynamic_cast<BarSettingsCanvas*>(getParentComponent());
        if (parentCanvas != nullptr && barIndex + 1 < parentCanvas->panels.size())
        {
            parentCanvas->panels[barIndex + 1]->updateActualBasePitch();
        }
        
        // グリッドの再描画
        grid->repaint();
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

// 現在の小節の設定を後続のすべての小節に適用する
void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::applySettingsToAllSubsequentBars()
{
    if (barIndex >= grid->getNumBars() - 1)
        return; // 最後の小節の場合は何もしない
        
    // 現在の設定を取得
    BarProperties currentSettings = getBarProperties();
    
    // 後続のすべての小節に適用
    for (int i = barIndex + 1; i < grid->getNumBars(); ++i)
    {
        grid->setBarProperties(i, currentSettings);
        
        // UIのドロップダウンボックスも更新
        BarSettingsCanvas* parentCanvas = dynamic_cast<BarSettingsCanvas*>(getParentComponent());
        if (parentCanvas != nullptr && i < parentCanvas->panels.size())
        {
            parentCanvas->panels[i]->updateSettings();
        }
    }
    
    // MainComponentに全小節変更を通知
    if (mainComponent != nullptr)
    {
        mainComponent->onAllBarsSettingsChanged(barIndex + 1);
    }
    
    // 変更通知（キャンバスの再描画など）
    juce::Component* parent = getParentComponent();
    if (parent != nullptr)
    {
        parent->repaint();
    }
    
    // グリッドの再描画 (Doの設定変更によって色が変わるため)
    grid->repaint();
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

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::updateLoopIterationCount(int currentIteration, int maxIterations)
{
    currentLoopIteration = currentIteration;
    maxLoopIterations = maxIterations;
    showLoopIteration = (maxIterations > 0);
    repaint();
}

// デストラクタでLookAndFeelを解除
BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::~BarSettingsPanel()
{
    applyToAllButton.setLookAndFeel(nullptr);
}

// TextEditor::Listener methods
void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::textEditorTextChanged(juce::TextEditor& editor)
{
    if (isUpdating)
        return;
    
    if (&editor == &rehearsalMarkEditor)
    {
        // リハーサルマークが変更された場合
        BarProperties barProperty = getBarProperties();
        grid->setBarProperties(barIndex, barProperty);
        
        // MainComponentに変更を通知
        if (mainComponent != nullptr)
        {
            mainComponent->onBarSettingsChanged(barIndex);
        }
        
        // 再描画（リハーサルマーク表示の更新）
        repaint();
        
        // 後続の小節のリハーサルマーク表示も更新
        BarSettingsCanvas* parentCanvas = dynamic_cast<BarSettingsCanvas*>(getParentComponent());
        if (parentCanvas != nullptr)
        {
            for (int i = barIndex + 1; i < parentCanvas->panels.size(); ++i)
            {
                parentCanvas->panels[i]->repaint();
            }
        }
    }
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::textEditorReturnKeyPressed(juce::TextEditor& editor)
{
    if (&editor == &rehearsalMarkEditor)
    {
        // Enterキーが押されたときにフォーカスを失う
        editor.giveAwayKeyboardFocus();
    }
}

void BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::textEditorFocusLost(juce::TextEditor& editor)
{
    // フォーカスが失われたときの処理（特に追加の処理は不要）
}

// 現在の小節に適用されるリハーサルマークを取得（継承を考慮）
juce::String BarSettingsComponent::BarSettingsCanvas::BarSettingsPanel::getCurrentRehearsalMark() const
{
    // 現在の小節から前方に向かって、最初に見つかったリハーサルマークを返す
    for (int i = barIndex; i >= 0; --i)
    {
        BarProperties barProperty = grid->getBarProperties(i);
        if (barProperty.rehearsalMark.isNotEmpty())
        {
            return barProperty.rehearsalMark;
        }
    }
    
    return ""; // リハーサルマークが見つからない場合は空文字列
} 