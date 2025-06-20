#include "ChordRegistrationComponent.h"
#include "MainComponent.h"
#include "SequencerGrid.h"
#include "GridVisualConfig.h"
#include "KeyConfig.h"

//==============================================================================
// ChordSettingsWindow::ContentComponent の実装
//==============================================================================

ChordSettingsWindow::ContentComponent::ContentComponent(Chord& chord, std::function<void()> onUpdate, std::function<void()> onDelete)
    : chordRef(chord), updateCallback(onUpdate), deleteCallback(onDelete), applyButton("Apply"), deleteButton("Delete")
{
    setupComboBoxes();
    
    // Apply button setup
    applyButton.setButtonText("Apply");
    applyButton.setColour(juce::TextButton::buttonColourId, juce::Colours::green);
    applyButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    applyButton.onClick = [this]() {
        // バツ印を押したときと同等の処理（選択状態をクリアしてウィンドウを閉じる）
        if (chordRef.isSelected) {
            chordRef.isSelected = false;
            if (updateCallback) {
                updateCallback();
            }
        }
        // 親ウィンドウを閉じる
        if (auto* parentWindow = findParentComponentOfClass<ChordSettingsWindow>()) {
            parentWindow->setVisible(false);
        }
    };
    addAndMakeVisible(applyButton);
    
    // Delete button setup
    deleteButton.setButtonText("Delete");
    deleteButton.setColour(juce::TextButton::buttonColourId, juce::Colours::red);
    deleteButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    deleteButton.onClick = [this]() {
        if (deleteCallback) deleteCallback();
    };
    addAndMakeVisible(deleteButton);
    
    // Tension buttons setup
    juce::StringArray tensionOptions = {
        "-9",
        "9",
        "+9",
        "11",
        "+11",
        "-5",
        "-13",
        "13"
    };
    for (const auto& tension : tensionOptions) {
        auto button = std::make_unique<juce::ToggleButton>(tension);
        button->setToggleState(chordRef.tensions.contains(tension), juce::dontSendNotification);
        button->onClick = [this]() { updateTensions(); };
        button->setColour(juce::ToggleButton::textColourId, juce::Colours::black);
        button->setColour(juce::ToggleButton::tickColourId, juce::Colours::black);
        button->setColour(juce::ToggleButton::tickDisabledColourId, juce::Colours::darkgrey);
        addAndMakeVisible(*button);
        tensionButtons.push_back(std::move(button));
    }
    
    setSize(400, 350);
}

void ChordSettingsWindow::ContentComponent::setupComboBoxes()
{
    // Prefix ComboBox
    prefixCombo.addItem("(none)", 1);  // 空文字列の代わりに "(none)" を表示
    juce::StringArray prefixOptions = {
        juce::String(juce::CharPointer_UTF8("+♯1")),
        juce::String(juce::CharPointer_UTF8("+♯2")),
        juce::String(juce::CharPointer_UTF8("+♯3")),
        juce::String(juce::CharPointer_UTF8("+♯4")),
        juce::String(juce::CharPointer_UTF8("+♯5")),
        juce::String(juce::CharPointer_UTF8("+♯6")),
        juce::String(juce::CharPointer_UTF8("+♯7")),
        juce::String(juce::CharPointer_UTF8("+♭7")),
        juce::String(juce::CharPointer_UTF8("+♭6")),
        juce::String(juce::CharPointer_UTF8("+♭5")),
        juce::String(juce::CharPointer_UTF8("+♭4")),
        juce::String(juce::CharPointer_UTF8("+♭3")),
        juce::String(juce::CharPointer_UTF8("+♭2")),
        juce::String(juce::CharPointer_UTF8("+♭1")),
    };
    for (int i = 0; i < prefixOptions.size(); ++i) {
        prefixCombo.addItem(prefixOptions[i], i + 2);
    }
    
    // 現在の値に基づいて選択状態を設定
    if (chordRef.prefix.isEmpty()) {
        prefixCombo.setSelectedItemIndex(0);  // "(none)" を選択
    } else {
        int index = prefixOptions.indexOf(chordRef.prefix);
        prefixCombo.setSelectedItemIndex(index >= 0 ? index + 1 : 0);
    }
    
    prefixCombo.onChange = [this]() {
        juce::String selectedText = prefixCombo.getText();
        chordRef.prefix = (selectedText == "(none)") ? "" : selectedText;
        if (updateCallback) updateCallback();
    };
    addAndMakeVisible(prefixCombo);
    
    // Root ComboBox
    juce::StringArray rootOptions = {
        juce::String(juce::CharPointer_UTF8("?")),
        juce::String(juce::CharPointer_UTF8("𝑫𝒐")),
        juce::String(juce::CharPointer_UTF8("𝑫𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑹𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑹𝒆")),
        juce::String(juce::CharPointer_UTF8("𝑹𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑴𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑴𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑭𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑭𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑺𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑺𝒐")),
        juce::String(juce::CharPointer_UTF8("𝑺𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑳𝒐")),
        juce::String(juce::CharPointer_UTF8("𝑳𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑳𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑻𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑻𝒊"))
    };
    for (int i = 0; i < rootOptions.size(); ++i) {
        rootCombo.addItem(rootOptions[i], i + 1);
    }
    rootCombo.setSelectedItemIndex(rootOptions.indexOf(chordRef.root));
    rootCombo.onChange = [this]() {
        chordRef.root = rootCombo.getText();
        if (updateCallback) updateCallback();
    };
    addAndMakeVisible(rootCombo);
    
    // Chord3&7 ComboBox
    chord3and7Combo.addItem("(none)", 1);  // 空文字列の代わりに "(none)" を表示
    juce::StringArray chord3and7Options = {
        juce::String(juce::CharPointer_UTF8("?")),
        juce::String(juce::CharPointer_UTF8("Δ")),
        juce::String(juce::CharPointer_UTF8("-")),
        juce::String(juce::CharPointer_UTF8("Δ7")),
        juce::String(juce::CharPointer_UTF8("7")),
        juce::String(juce::CharPointer_UTF8("-7")),
        juce::String(juce::CharPointer_UTF8("-Δ7")),
        juce::String(juce::CharPointer_UTF8("ø")),
        juce::String(juce::CharPointer_UTF8("°")),
        juce::String(juce::CharPointer_UTF8("°7")),
        juce::String(juce::CharPointer_UTF8("𝑠𝑢𝑠4")),
        juce::String(juce::CharPointer_UTF8("𝑠𝑢𝑠2"))
    };
    for (int i = 0; i < chord3and7Options.size(); ++i) {
        chord3and7Combo.addItem(chord3and7Options[i], i + 2);
    }
    
    // 現在の値に基づいて選択状態を設定
    if (chordRef.chord3and7.isEmpty()) {
        chord3and7Combo.setSelectedItemIndex(0);  // "(none)" を選択
    } else {
        int index = chord3and7Options.indexOf(chordRef.chord3and7);
        chord3and7Combo.setSelectedItemIndex(index >= 0 ? index + 1 : 0);
    }
    
    chord3and7Combo.onChange = [this]() {
        juce::String selectedText = chord3and7Combo.getText();
        chordRef.chord3and7 = (selectedText == "(none)") ? "" : selectedText;
        if (updateCallback) updateCallback();
    };
    addAndMakeVisible(chord3and7Combo);
    
    // Base ComboBox
    baseCombo.addItem("(none)", 1);  // 空文字列の代わりに "(none)" を表示
    juce::StringArray baseOptions = {
        juce::String(juce::CharPointer_UTF8("𝑫𝒐")),
        juce::String(juce::CharPointer_UTF8("𝑫𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑹𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑹𝒆")),
        juce::String(juce::CharPointer_UTF8("𝑹𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑴𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑴𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑭𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑭𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑺𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑺𝒐")),
        juce::String(juce::CharPointer_UTF8("𝑺𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑳𝒐")),
        juce::String(juce::CharPointer_UTF8("𝑳𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑳𝒊")),
        juce::String(juce::CharPointer_UTF8("𝑻𝒂")),
        juce::String(juce::CharPointer_UTF8("𝑻𝒊"))
    };
    for (int i = 0; i < baseOptions.size(); ++i) {
        baseCombo.addItem(baseOptions[i], i + 2);
    }
    
    // 現在の値に基づいて選択状態を設定
    if (chordRef.base.isEmpty()) {
        baseCombo.setSelectedItemIndex(0);  // "(none)" を選択
    } else {
        int index = baseOptions.indexOf(chordRef.base);
        baseCombo.setSelectedItemIndex(index >= 0 ? index + 1 : 0);
    }
    
    baseCombo.onChange = [this]() {
        juce::String selectedText = baseCombo.getText();
        chordRef.base = (selectedText == "(none)") ? "" : selectedText;
        if (updateCallback) updateCallback();
    };
    addAndMakeVisible(baseCombo);
    
    // BaseChord3&7 ComboBox
    baseChord3and7Combo.addItem("(none)", 1);  // 空文字列の代わりに "(none)" を表示
    juce::StringArray baseChord3and7Options = {
        juce::String(juce::CharPointer_UTF8("?")),
        juce::String(juce::CharPointer_UTF8("Δ")),
        juce::String(juce::CharPointer_UTF8("-")),
        juce::String(juce::CharPointer_UTF8("Δ7")),
        juce::String(juce::CharPointer_UTF8("7")),
        juce::String(juce::CharPointer_UTF8("-7")),
        juce::String(juce::CharPointer_UTF8("-Δ7")),
        juce::String(juce::CharPointer_UTF8("ø")),
        juce::String(juce::CharPointer_UTF8("°")),
        juce::String(juce::CharPointer_UTF8("°7")),
        juce::String(juce::CharPointer_UTF8("𝑠𝑢𝑠4")),
        juce::String(juce::CharPointer_UTF8("𝑠𝑢𝑠2")),
    };
    for (int i = 0; i < baseChord3and7Options.size(); ++i) {
        baseChord3and7Combo.addItem(baseChord3and7Options[i], i + 2);
    }
    
    // 現在の値に基づいて選択状態を設定
    if (chordRef.baseChord3and7.isEmpty()) {
        baseChord3and7Combo.setSelectedItemIndex(0);  // "(none)" を選択
    } else {
        int index = baseChord3and7Options.indexOf(chordRef.baseChord3and7);
        baseChord3and7Combo.setSelectedItemIndex(index >= 0 ? index + 1 : 0);
    }
    
    baseChord3and7Combo.onChange = [this]() {
        juce::String selectedText = baseChord3and7Combo.getText();
        chordRef.baseChord3and7 = (selectedText == "(none)") ? "" : selectedText;
        if (updateCallback) updateCallback();
    };
    addAndMakeVisible(baseChord3and7Combo);
}

void ChordSettingsWindow::ContentComponent::updateTensions()
{
    chordRef.tensions.clear();
    for (const auto& button : tensionButtons) {
        if (button->getToggleState()) {
            chordRef.tensions.add(button->getButtonText());
        }
    }
    if (updateCallback) updateCallback();
}

void ChordSettingsWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::lightgrey);
    
    g.setColour(juce::Colours::black);
    g.setFont(14.0f);
    
    g.drawText("Prefix:", 10, 20, 80, 25, juce::Justification::centredLeft);
    g.drawText("Root:", 10, 60, 80, 25, juce::Justification::centredLeft);
    g.drawText("3&7:", 10, 100, 80, 25, juce::Justification::centredLeft);
    g.drawText("Tensions:", 10, 140, 80, 25, juce::Justification::centredLeft);
    g.drawText("Base:", 10, 220, 80, 25, juce::Justification::centredLeft);
    g.drawText("Base 3&7:", 10, 260, 80, 25, juce::Justification::centredLeft);
}

void ChordSettingsWindow::ContentComponent::resized()
{
    prefixCombo.setBounds(100, 20, 280, 25);
    rootCombo.setBounds(100, 60, 280, 25);
    chord3and7Combo.setBounds(100, 100, 280, 25);
    
    // Tension buttons layout (縦幅を調整)
    int tensionY = 140;
    int tensionX = 100;
    int buttonWidth = 60;
    int buttonHeight = 25;
    int buttonsPerRow = 4;
    int tensionHeight = 50;  // 縦幅を小さく調整
    
    for (int i = 0; i < tensionButtons.size(); ++i) {
        int row = i / buttonsPerRow;
        int col = i % buttonsPerRow;
        tensionButtons[i]->setBounds(tensionX + col * (buttonWidth + 5), 
                                   tensionY + row * (buttonHeight + 5), 
                                   buttonWidth, buttonHeight);
    }
    
    baseCombo.setBounds(100, 220, 280, 25);
    baseChord3and7Combo.setBounds(100, 260, 280, 25);
    
    // ボタンを横並びに配置（Applyが左、Deleteが右）
    applyButton.setBounds(100, 310, 90, 30);
    deleteButton.setBounds(200, 310, 90, 30);
}

//==============================================================================
// ChordSettingsWindow の実装
//==============================================================================

ChordSettingsWindow::ChordSettingsWindow(Chord& chord, std::function<void()> onUpdate, std::function<void()> onDelete)
    : DocumentWindow("Chord Settings", juce::Colours::lightgrey, DocumentWindow::closeButton)
{
    content = std::make_unique<ContentComponent>(chord, onUpdate, onDelete);
    setContentOwned(content.get(), false);  // falseにしてContentComponentの所有権を保持
    
    // ウィンドウサイズを設定（縦幅を調整）
    setSize(400, 390);  // 高さを350から380に変更
    setResizable(false, false);
    
    // 画面中央に配置
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}

ChordSettingsWindow::~ChordSettingsWindow()
{
    if (content && content->chordRef.isSelected) {
        content->chordRef.isSelected = false;
    }
}

void ChordSettingsWindow::closeButtonPressed()
{
    // ウィンドウを閉じる前に選択状態をクリア
    if (content && content->chordRef.isSelected) {
        content->chordRef.isSelected = false;
        if (content->updateCallback) {
            content->updateCallback();
        }
    }
    setVisible(false);
}

void ChordSettingsWindow::comboBoxChanged(juce::ComboBox* comboBoxThatHasChanged)
{
    // ContentComponentで処理される
}

void ChordSettingsWindow::buttonClicked(juce::Button* button)
{
    // ContentComponentで処理される
}

//==============================================================================
// ChordRegistrationComponent の実装
//==============================================================================

ChordRegistrationComponent::ChordRegistrationComponent(int numBars)
    : numBars(numBars), pixelsPerTick(0.5f), gridWidth(0), gridHeight(NUM_ROWS * ROW_HEIGHT),
      isDragging(false), dragStartX(0), dragStartY(0), dragStartTick(0), dragEndTick(0), dragRow(0),
      isChordResizeMode(false), isResizing(false), resizingChord(nullptr), isResizingStart(false),
      originalStartTick(0), originalEndTick(0),
      selectedChord(nullptr), currentSettingsWindow(nullptr), scrollOffsetX(0), scrollOffsetY(0),
      mainComponent(nullptr), sequencerGrid(nullptr)
{
    // 見出し欄の幅をピッチインジケーターと同じ60ピクセルに設定
    ROW_LABEL_WIDTH = 60;
    
    // 初期の小節プロパティを設定
    barProperties.resize(numBars);
    for (int i = 0; i < numBars; ++i) {
        barProperties[i] = BarProperties();
    }
    
    updateGridSize();
    calculateGridLinePositions();
    
    startTimer(50); // 20 FPS for smooth updates
}

ChordRegistrationComponent::~ChordRegistrationComponent()
{
    stopTimer();
    currentSettingsWindow.reset();
}

void ChordRegistrationComponent::paint(juce::Graphics& g)
{
    // 背景色を統一
    g.fillAll(juce::Colour(
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_R + 5),
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_G + 5),
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_B + 5)
    ));
    
    // 見出し欄の背景を少し明るくして区別
    g.setColour(juce::Colour(
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_R + 15),
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_G + 15),
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_B + 15)
    ));
    g.fillRect(0, 0, ROW_LABEL_WIDTH, getHeight());
    
    // 見出し欄の境界線
    g.setColour(juce::Colours::white.withAlpha(0.3f));
    g.drawVerticalLine(ROW_LABEL_WIDTH, 0.0f, static_cast<float>(getHeight()));
    
    // 見出しテキストを描画
    g.setColour(juce::Colours::white);
    g.setFont(14.0f);
    
    // "Main" ラベル（1行目）
    g.drawText("Main", 5, 0, ROW_LABEL_WIDTH - 10, ROW_HEIGHT, juce::Justification::centredLeft);
    
    // "Alt" ラベル（2行目）
    g.drawText("Alt", 5, ROW_HEIGHT, ROW_LABEL_WIDTH - 10, ROW_HEIGHT, juce::Justification::centredLeft);
    
    // 行の境界線
    g.setColour(juce::Colours::white.withAlpha(0.2f));
    g.drawHorizontalLine(ROW_HEIGHT, static_cast<float>(ROW_LABEL_WIDTH), static_cast<float>(getWidth()));
    
    // グリッド線を描画（見出し欄の右側から開始）
    for (const auto& gridLine : gridLinePositions)
    {
        int x = tickToXWithoutScroll(gridLine.tick) + ROW_LABEL_WIDTH - scrollOffsetX;
        if (x >= ROW_LABEL_WIDTH && x < getWidth())
        {
            if (gridLine.type == ChordGridLinePosition::Bar)
            {
                g.setColour(juce::Colours::white.withAlpha(static_cast<float>(GridVisualConfig::BAR_LINE_ALPHA)));
                juce::Path path;
                path.addLineSegment(juce::Line<float>(x, 0.0f, x, static_cast<float>(getHeight())), 
                                  GridVisualConfig::BAR_LINE_THICKNESS);
                g.strokePath(path, juce::PathStrokeType(GridVisualConfig::BAR_LINE_THICKNESS));
            }
            else if (gridLine.type == ChordGridLinePosition::Beat)
            {
                g.setColour(juce::Colours::white.withAlpha(static_cast<float>(GridVisualConfig::BEAT_LINE_ALPHA)));
                juce::Path path;
                path.addLineSegment(juce::Line<float>(x, 0.0f, x, static_cast<float>(getHeight())), 
                                  GridVisualConfig::BEAT_LINE_THICKNESS);
                g.strokePath(path, juce::PathStrokeType(GridVisualConfig::BEAT_LINE_THICKNESS));
            }
            else // Division
            {
                g.setColour(juce::Colours::darkgrey.withAlpha(static_cast<float>(GridVisualConfig::GRID_LINE_ALPHA)));
                juce::Path path;
                path.addLineSegment(juce::Line<float>(x, 0.0f, x, static_cast<float>(getHeight())), 
                                  GridVisualConfig::GRID_LINE_THICKNESS);
                g.strokePath(path, juce::PathStrokeType(GridVisualConfig::GRID_LINE_THICKNESS));
            }
        }
    }
    
    // コードを描画
    drawChords(g);
    
    // ドラッグプレビューを描画
    if (isDragging)
    {
        drawDragPreview(g);
    }
}

void ChordRegistrationComponent::resized()
{
    updateGridSize();
    calculateGridLinePositions();
}

void ChordRegistrationComponent::mouseDown(const juce::MouseEvent& event)
{
    // 見出し欄内のクリックは無視
    if (event.x < ROW_LABEL_WIDTH)
        return;
    
    int tick = xToTick(event.x);
    int row = yToRow(event.y);
    
    // fキーが押されている場合はコード伸張モード
    if (isChordResizeModeActive())
    {
        // 既存のコードの端をクリックした場合
        for (auto& chord : chords)
        {
            if (chord.row == row)
            {
                bool isStartEdge = false;
                if (isPointOnChordEdge(event.x, event.y, chord, isStartEdge))
                {
                    startChordResize(&chord, isStartEdge);
                    return;
                }
            }
        }
        
        // コードの端以外をクリックした場合は通常の選択動作を行う
        Chord* clickedChord = findChordAt(tick, row);
        if (clickedChord != nullptr)
        {
            selectChord(clickedChord);
            return;
        }
        
        return; // コード伸張モードでは新しいコードは作成しない
    }
    
    // 既存のコードをクリックした場合
    Chord* clickedChord = findChordAt(tick, row);
    if (clickedChord != nullptr)
    {
        selectChord(clickedChord);
        return;
    }
    
    // 新しいコードの作成を開始
    isDragging = true;
    dragStartX = event.x;
    dragStartY = event.y;
    dragStartTick = findLeftGridPosition(tick);  // 最も近い左のグリッド線に吸着
    dragEndTick = dragStartTick;
    dragRow = row;
    
    repaint();
}

void ChordRegistrationComponent::mouseDrag(const juce::MouseEvent& event)
{
    // コード伸張中の場合
    if (isResizing)
    {
        int tick = xToTick(event.x);
        updateChordResize(tick);
        return;
    }
    
    if (!isDragging)
        return;
    
    int tick = xToTick(event.x);
    
    // ドラッグ中は現在位置に最も近いグリッド線に吸着
    if (tick >= dragStartTick)
    {
        // 右方向にドラッグしている場合は右のグリッド線に吸着
        dragEndTick = findRightGridPosition(tick);
    }
    else
    {
        // 左方向にドラッグしている場合は左のグリッド線に吸着
        dragEndTick = findLeftGridPosition(tick);
    }
    
    repaint();
}

void ChordRegistrationComponent::mouseUp(const juce::MouseEvent& event)
{
    // コード伸張中の場合
    if (isResizing)
    {
        finishChordResize();
        return;
    }
    
    if (!isDragging) return;
    
    isDragging = false;
    
    if (event.x < ROW_LABEL_WIDTH) return;
    
    int endTick = xToTick(event.x);
    
    // 最小幅チェック
    int minWidth = 10;  // 最小幅（ピクセル）
    if (std::abs(tickToXWithoutScroll(dragEndTick) - tickToXWithoutScroll(dragStartTick)) < minWidth) {
        repaint();
        return;
    }
    
    // グリッド線に吸着してコードを作成
    createOrUpdateChord(dragStartTick, dragEndTick, dragRow);
}

void ChordRegistrationComponent::mouseMove(const juce::MouseEvent& event)
{
    updateMouseCursor(event);
}

void ChordRegistrationComponent::timerCallback()
{
    // 必要に応じて更新処理
}

void ChordRegistrationComponent::setNumBars(int newNumBars)
{
    if (newNumBars != numBars) {
        int oldNumBars = numBars;
        numBars = newNumBars;
        
        // 小節プロパティ配列のサイズを調整
        barProperties.resize(numBars);
        
        // 小節数が増加した場合のみ、デフォルト値で初期化
        // （実際の値はMainComponentから後で設定される）
        if (newNumBars > oldNumBars) {
            for (int i = oldNumBars; i < newNumBars; ++i) {
                barProperties[i] = BarProperties(); // デフォルト値で初期化
            }
        }
        
        // グリッド線位置を再計算（小節数変更時に必要）
        calculateGridLinePositions();
        updateGridSize();
        
        // 小節数が減少した場合、範囲外のコードを調整
        adjustChordsToTotalTicks();
        
        repaint();
    }
}

void ChordRegistrationComponent::setBarProperties(int barIndex, const BarProperties& barProperty)
{
    if (barIndex >= 0 && barIndex < barProperties.size()) {
        barProperties[barIndex] = barProperty;
        calculateGridLinePositions();
        updateGridSize();
        adjustChordsToTotalTicks();
        repaint();
    }
}

BarProperties ChordRegistrationComponent::getBarProperties(int barIndex) const
{
    if (barIndex >= 0 && barIndex < barProperties.size()) {
        return barProperties[barIndex];
    }
    return BarProperties();
}

int ChordRegistrationComponent::tickToX(int tick) const
{
    // スクロールオフセットを考慮してX座標を計算
    return static_cast<int>(tick * pixelsPerTick) - scrollOffsetX;
}

int ChordRegistrationComponent::tickToXWithoutScroll(int tick) const
{
    // スクロールオフセットを考慮しない純粋なX座標計算
    return static_cast<int>(tick * pixelsPerTick);
}

int ChordRegistrationComponent::xToTick(int x) const
{
    // 見出し欄の幅を除いてからスクロールオフセットを考慮してtickを計算
    return static_cast<int>((x - ROW_LABEL_WIDTH + scrollOffsetX) / pixelsPerTick + 0.5f);
}

int ChordRegistrationComponent::yToRow(int y) const
{
    return juce::jlimit(0, NUM_ROWS - 1, y / ROW_HEIGHT);
}

int ChordRegistrationComponent::rowToY(int row) const
{
    return row * ROW_HEIGHT;
}

void ChordRegistrationComponent::setPixelsPerTick(float newValue)
{
    pixelsPerTick = newValue;
    calculateGridLinePositions();
    repaint();
}

void ChordRegistrationComponent::syncViewportPosition(int newX, int newY)
{
    // スクロールオフセットを更新
    scrollOffsetX = newX;
    repaint();
}

int ChordRegistrationComponent::getTotalTicks() const
{
    int totalTicks = 0;
    for (const auto& barProperty : barProperties) {
        totalTicks += barProperty.getTotalTicks();
    }
    return totalTicks;
}

void ChordRegistrationComponent::updateGridSize()
{
    // スクロールオフセットを考慮しない純粋な幅計算
    int totalTicks = getTotalTicks();
    gridWidth = static_cast<int>(totalTicks * pixelsPerTick) + ROW_LABEL_WIDTH;
    setSize(gridWidth, gridHeight);
}

void ChordRegistrationComponent::calculateGridLinePositions()
{
    gridLinePositions.clear();
    
    int currentTick = 0;
    for (int barIndex = 0; barIndex < numBars; ++barIndex) {
        const auto& barProperty = barProperties[barIndex];
        int barTicks = barProperty.getTotalTicks();
        int ticksPerBeat = barProperty.getTicksPerBeat();
        float ticksPerSubdivision = barProperty.getTicksPerSubdivision();
        
        // 小節線
        gridLinePositions.emplace_back(currentTick, ChordGridLinePosition::Bar);
        
        // 拍線と分割線
        for (int beat = 0; beat < barProperty.numerator; ++beat) {
            int beatTick = currentTick + beat * ticksPerBeat;
            
            if (beat > 0) {
                gridLinePositions.emplace_back(beatTick, ChordGridLinePosition::Beat);
            }
            
            // 分割線
            for (int div = 1; div < barProperty.subdivisions; ++div) {
                int divTick = beatTick + static_cast<int>(div * ticksPerSubdivision);
                if (divTick < currentTick + barTicks) {
                    gridLinePositions.emplace_back(divTick, ChordGridLinePosition::Division);
                }
            }
        }
        
        currentTick += barTicks;
    }
    
    // 最後の小節線
    gridLinePositions.emplace_back(currentTick, ChordGridLinePosition::Bar);
}

void ChordRegistrationComponent::adjustChordsToTotalTicks()
{
    int totalTicks = getTotalTicks();
    
    for (size_t i = 0; i < chords.size(); /* インクリメントは中で行う */)
    {
        auto& chord = chords[i];
        
        // コードが完全に範囲外の場合は削除
        if (chord.startTick >= totalTicks)
        {
            // 選択されているコードが削除される場合は選択を解除
            if (selectedChord == &chord)
            {
                selectedChord = nullptr;
                if (currentSettingsWindow != nullptr)
                {
                    currentSettingsWindow->setVisible(false);
                    currentSettingsWindow.reset();
                }
            }
            
            chords.erase(chords.begin() + i);
            continue;
        }
        
        // コードの終端が範囲外の場合は右端を削る
        if (chord.endTick > totalTicks)
        {
            chord.endTick = totalTicks;
            
            // コードの長さが0以下になった場合は削除
            if (chord.endTick <= chord.startTick)
            {
                // 選択されているコードが削除される場合は選択を解除
                if (selectedChord == &chord)
                {
                    selectedChord = nullptr;
                    if (currentSettingsWindow != nullptr)
                    {
                        currentSettingsWindow->setVisible(false);
                        currentSettingsWindow.reset();
                    }
                }
                
                chords.erase(chords.begin() + i);
                continue;
            }
        }
        
        ++i;
    }
}

// グリッド線位置を探すメソッドの実装
int ChordRegistrationComponent::findLeftGridPosition(int tick) const
{
    if (gridLinePositions.empty())
        return 0;
    
    // tick位置が最初のグリッド線より前の場合
    if (tick <= gridLinePositions.front().tick)
        return gridLinePositions.front().tick;
    
    // 二分探索で位置を検索
    auto it = std::lower_bound(gridLinePositions.begin(), gridLinePositions.end(), tick,
                              [](const ChordGridLinePosition& pos, int tickValue) {
                                  return pos.tick < tickValue;
                              });
    
    // 左側のグリッド線を取得
    if (it != gridLinePositions.begin()) {
        return (it - 1)->tick;
    }
    
    return gridLinePositions.front().tick;
}

int ChordRegistrationComponent::findRightGridPosition(int tick) const
{
    if (gridLinePositions.empty())
        return getTotalTicks();
    
    // tick位置が最後のグリッド線より後の場合
    if (tick >= gridLinePositions.back().tick)
        return getTotalTicks();
    
    // 二分探索で位置を検索
    auto it = std::lower_bound(gridLinePositions.begin(), gridLinePositions.end(), tick,
                              [](const ChordGridLinePosition& pos, int tickValue) {
                                  return pos.tick < tickValue;
                              });
    
    // ちょうどtickと一致するグリッド線がある場合
    if (it != gridLinePositions.end())
        return it->tick;
    
    return gridLinePositions.back().tick;
}

// 重複するコードを削除するメソッド
void ChordRegistrationComponent::removeOverlappingChords(int startTick, int endTick, int row)
{
    for (size_t i = 0; i < chords.size(); /* インクリメントは中で行う */)
    {
        auto& chord = chords[i];
        if (chord.row == row)
        {
            // 完全に包含されるコードを削除
            if (startTick <= chord.startTick && endTick >= chord.endTick)
            {
                chords.erase(chords.begin() + i);
                continue;
            }
            // 新しいコードが既存コードに完全に含まれる場合（真ん中をくり抜き）
            else if (startTick > chord.startTick && endTick < chord.endTick)
            {
                // 元のコードを2つに分割
                Chord leftChord = chord;
                leftChord.endTick = startTick;
                
                Chord rightChord = chord;
                rightChord.startTick = endTick;
                
                // 元のコードを削除
                chords.erase(chords.begin() + i);
                
                // 分割されたコードを追加
                chords.emplace_back(leftChord);
                chords.emplace_back(rightChord);
                continue;
            }
            // 左側の重複
            else if (startTick <= chord.startTick && endTick >= chord.startTick && endTick < chord.endTick)
            {
                chord.startTick = endTick;
                ++i;
                continue;
            }
            // 右側の重複
            else if (startTick > chord.startTick && startTick <= chord.endTick && endTick >= chord.endTick)
            {
                chord.endTick = startTick;
                ++i;
                continue;
            }
        }
        ++i;
    }
}

void ChordRegistrationComponent::createOrUpdateChord(int startTick, int endTick, int row)
{
    // 既にグリッド線に吸着済みの値をそのまま使用
    int first = std::min(startTick, endTick);
    int last = std::max(startTick, endTick);
    
    // 範囲チェック
    if (first < 0) first = 0;
    int totalTicks = getTotalTicks();
    if (last >= totalTicks) last = totalTicks;
    
    // 重複するコードを削除または分割
    removeOverlappingChords(first, last, row);
    
    // 新しいコードを追加
    Chord newChord(first, last, row);
    chords.emplace_back(newChord);
    
    repaint();
}

void ChordRegistrationComponent::selectChord(Chord* chord)
{
    // 既存のウィンドウを閉じる
    if (currentSettingsWindow != nullptr) {
        currentSettingsWindow->setVisible(false);
        currentSettingsWindow.reset();
    }
    
    selectedChord = chord;
    
    if (chord != nullptr) {
        // 他のコードの選択を解除
        for (auto& c : chords) {
            c.isSelected = false;
        }
        chord->isSelected = true;
        
        // コード設定ウィンドウを開く
        currentSettingsWindow = std::make_unique<ChordSettingsWindow>(
            *chord,
            [this]() {
                repaint();
            },
            [this, chord]() {
                // コードを削除
                chords.erase(std::remove_if(chords.begin(), chords.end(),
                                           [chord](const Chord& c) {
                                               return &c == chord;
                                           }), chords.end());
                if (currentSettingsWindow != nullptr) {
                    currentSettingsWindow->setVisible(false);
                    currentSettingsWindow.reset();
                }
                selectedChord = nullptr;
                repaint();
            }
        );
    }
    
    repaint();
}

void ChordRegistrationComponent::deselectChord()
{
    if (selectedChord != nullptr) {
        selectedChord->isSelected = false;
        selectedChord = nullptr;
        currentSettingsWindow.reset();
        repaint();
    }
}

void ChordRegistrationComponent::drawChords(juce::Graphics& g)
{
    for (const auto& chord : chords) {
        drawChord(g, chord);
    }
}

void ChordRegistrationComponent::drawChord(juce::Graphics& g, const Chord& chord) const
{
    int startX = tickToXWithoutScroll(chord.startTick) + ROW_LABEL_WIDTH - scrollOffsetX;
    int endX = tickToXWithoutScroll(chord.endTick) + ROW_LABEL_WIDTH - scrollOffsetX;
    int y = rowToY(chord.row);
    int width = endX - startX;
    int height = 50;
    
    // 左側の見出し部分に重ならないように制限
    if (startX < ROW_LABEL_WIDTH) {
        int clippedWidth = width - (ROW_LABEL_WIDTH - startX);
        if (clippedWidth <= 0) {
            return; // 完全に見出し部分に隠れている場合は描画しない
        }
        startX = ROW_LABEL_WIDTH;
        width = clippedWidth;
    }
    
    const int margin = 1; // 隣接するコードの境界を明確にするためのマージン
    
    // 行ごとの基本色を設定（Main=水色、Alt=黄緑）
    juce::Colour baseColor = (chord.row == 0) ? 
        juce::Colours::lightblue : 
        juce::Colours::lightgreen;
    
    // 選択状態で明度を調整
    juce::Colour backgroundColor = chord.isSelected ? 
        baseColor.withAlpha(0.9f).brighter(0.2f) : 
        baseColor.withAlpha(0.8f);
    
    g.setColour(backgroundColor);
    g.fillRect(startX + margin, y + margin, width - 2 * margin, height - 2 * margin);
    
    // 枠線は選択状態のときのみ描画
    if (chord.isSelected) {
        g.setColour(juce::Colours::darkblue);
        g.drawRect(startX + margin, y + margin, width - 2 * margin, height - 2 * margin, 2);
    }
    
    // コードテキストを描画
    juce::String chordText = formatChordText(chord);
    g.setColour(juce::Colours::black);
    
    // Unicode文字（Δ）が正しく表示されるようにフォントを設定
    juce::Font font(20.0f);
    
    // より確実なUnicodeサポートのためのフォント設定
    #if JUCE_WINDOWS
        // WindowsでUnicodeサポートの良いフォントを試す
        auto availableFonts = juce::Font::findAllTypefaceNames();
        if (availableFonts.contains("Arial Unicode MS"))
        {
            font.setTypefaceName("Arial Unicode MS");
        }
        else if (availableFonts.contains("Segoe UI"))
        {
            font.setTypefaceName("Segoe UI");
        }
        else
        {
            font.setTypefaceName(juce::Font::getDefaultSansSerifFontName());
        }
    #elif JUCE_MAC
        font.setTypefaceName("Arial Unicode MS");
    #else
        font.setTypefaceName("DejaVu Sans");
    #endif
    
    g.setFont(font);
    
    g.drawText(chordText, startX + 5 + margin, y + 5 + margin, width - 10 - 2 * margin, height - 10 - 2 * margin, juce::Justification::centredLeft, true);
}

void ChordRegistrationComponent::drawDragPreview(juce::Graphics& g) const
{
    if (!isDragging)
        return;
    
    // グリッド線に吸着した位置でプレビューを描画
    int startTick = std::min(dragStartTick, dragEndTick);
    int endTick = std::max(dragStartTick, dragEndTick);
    
    int startX = tickToXWithoutScroll(startTick) + ROW_LABEL_WIDTH - scrollOffsetX;
    int endX = tickToXWithoutScroll(endTick) + ROW_LABEL_WIDTH - scrollOffsetX;
    int y = rowToY(dragRow);
    int width = endX - startX;
    int height = 50;
    
    // 左側の見出し部分に重ならないように制限
    if (startX < ROW_LABEL_WIDTH) {
        int clippedWidth = width - (ROW_LABEL_WIDTH - startX);
        if (clippedWidth <= 0) {
            return; // 完全に見出し部分に隠れている場合は描画しない
        }
        startX = ROW_LABEL_WIDTH;
        width = clippedWidth;
    }
    
    const int margin = 1; // 隣接するコードの境界を明確にするためのマージン
    
    // プレビューの色を行に応じて設定（コードの色とほぼ同じ）
    juce::Colour previewColor = (dragRow == 0) ? 
        juce::Colours::lightblue.withAlpha(0.6f) : 
        juce::Colours::lightgreen.withAlpha(0.6f);
    
    // プレビューの背景を描画
    g.setColour(previewColor);
    g.fillRect(startX + margin, y + margin, width - 2 * margin, height - 2 * margin);
    
    // プレビューの枠線を描画
    g.setColour(juce::Colours::orange);
    g.drawRect(startX + margin, y + margin, width - 2 * margin, height - 2 * margin, 2);
}

juce::String ChordRegistrationComponent::formatChordText(const Chord& chord) const
{
    // テンション表記を上付き文字に変換するヘルパー関数
    auto convertTensionToSuperscript = [](const juce::String& tension) -> juce::String {
        if (tension == "-9") return juce::String(juce::CharPointer_UTF8("⁻⁹"));
        if (tension == "9") return juce::String(juce::CharPointer_UTF8("⁹"));
        if (tension == "+9") return juce::String(juce::CharPointer_UTF8("⁺⁹"));
        if (tension == "11") return juce::String(juce::CharPointer_UTF8("¹¹"));
        if (tension == "+11") return juce::String(juce::CharPointer_UTF8("⁺¹¹"));
        if (tension == "-5") return juce::String(juce::CharPointer_UTF8("⁻⁵"));
        if (tension == "-13") return juce::String(juce::CharPointer_UTF8("⁻¹³"));
        if (tension == "13") return juce::String(juce::CharPointer_UTF8("¹³"));
        return tension; // 変換対象外の場合はそのまま返す
    };
    
    juce::String result;
    
    // Prefix
    if (chord.prefix.isNotEmpty()) {
        result += "(" + chord.prefix + "): ";
    }
    
    // Root + 3&7
    result += chord.root;
    if (chord.chord3and7.isNotEmpty()) {
        result += " " + chord.chord3and7;
    }
    
    // Tensions（上付き文字に変換）
    if (!chord.tensions.isEmpty()) {
        result += "⁽";
        for (int i = 0; i < chord.tensions.size(); ++i) {
            if (i > 0) result += juce::String(juce::CharPointer_UTF8(" ")); // 上付きカンマ + スペース
            result += convertTensionToSuperscript(chord.tensions[i]);
        }
        result += "⁾";
    }
    
    // Base + BaseChord3&7
    if (chord.base.isNotEmpty() || chord.baseChord3and7.isNotEmpty()) {
        result += " / " + chord.base;
        if (chord.baseChord3and7.isNotEmpty()) {
            result += " " + chord.baseChord3and7;
        }
    }
    
    return result;
}

void ChordRegistrationComponent::openChordSettingsWindow(Chord& chord)
{
    if (currentSettingsWindow != nullptr) {
        currentSettingsWindow->setVisible(false);
        currentSettingsWindow.reset();
    }
    
    auto onUpdate = [this]() {
        repaint();
    };
    
    auto onDelete = [this, &chord]() {
        // コードを削除
        chords.erase(std::remove_if(chords.begin(), chords.end(),
                                   [&chord](const Chord& c) {
                                       return &c == &chord;
                                   }), chords.end());
        
        if (currentSettingsWindow != nullptr) {
            currentSettingsWindow->setVisible(false);
            currentSettingsWindow.reset();
        }
        selectedChord = nullptr;
        repaint();
    };
    
    currentSettingsWindow = std::make_unique<ChordSettingsWindow>(chord, onUpdate, onDelete);
}

Chord* ChordRegistrationComponent::findChordAt(int tick, int row)
{
    for (auto& chord : chords)
    {
        if (chord.row == row && tick >= chord.startTick && tick < chord.endTick)
        {
            return &chord;
        }
    }
    return nullptr;
}

// Public wrapper for findChordAt
Chord* ChordRegistrationComponent::getChordAt(int tick, int row)
{
    return findChordAt(tick, row);
}

// コード伸張機能のメソッド実装
bool ChordRegistrationComponent::isChordResizeModeActive() const
{
    // fキーが押されているかチェック
    return juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_CHORD_RESIZE);
}

bool ChordRegistrationComponent::isPointOnChordEdge(int x, int y, Chord& chord, bool& isStartEdge)
{
    int row = yToRow(y);
    if (row != chord.row) return false;
    
    int startX = tickToXWithoutScroll(chord.startTick) + ROW_LABEL_WIDTH - scrollOffsetX;
    int endX = tickToXWithoutScroll(chord.endTick) + ROW_LABEL_WIDTH - scrollOffsetX;
    
    // 実際のグリッド1マス分の幅を計算（グリッド線間隔に基づく）
    int gridCellWidth = 10; // デフォルト最小幅
    if (!gridLinePositions.empty() && gridLinePositions.size() > 1)
    {
        // 隣接するグリッド線の間隔を取得
        for (size_t i = 1; i < gridLinePositions.size(); ++i)
        {
            int interval = gridLinePositions[i].tick - gridLinePositions[i-1].tick;
            if (interval > 0)
            {
                // tick間隔をピクセル幅に変換
                gridCellWidth = static_cast<int>(pixelsPerTick * interval);
                if (gridCellWidth < 10) gridCellWidth = 10; // 最小幅を保証
                break;
            }
        }
    }
    
    // コードの幅を計算
    int chordWidth = endX - startX;
    
    // 1マスのコード（または非常に小さいコード）の場合は、マウス位置で判定
    if (chordWidth <= gridCellWidth * 1.5) // 1.5マス以下の場合
    {
        // コード全体の範囲内にマウスがあるかチェック
        if (x >= startX && x <= endX)
        {
            // マウスがコードの左半分にある場合は開始端、右半分にある場合は終了端
            int centerX = (startX + endX) / 2;
            isStartEdge = (x <= centerX);
            return true;
        }
        return false;
    }
    
    // 通常のコード（1.5マスより大きい）の場合は、端の領域で判定
    // 開始位置の端（左端）
    if (x >= startX && x <= startX + gridCellWidth)
    {
        isStartEdge = true;
        return true;
    }
    
    // 終了位置の端（右端）
    if (x >= endX - gridCellWidth && x <= endX)
    {
        isStartEdge = false;
        return true;
    }
    
    return false;
}

void ChordRegistrationComponent::updateMouseCursor(const juce::MouseEvent& event)
{
    if (event.x < ROW_LABEL_WIDTH)
    {
        setMouseCursor(juce::MouseCursor::NormalCursor);
        return;
    }
    
    if (isChordResizeModeActive())
    {
        int row = yToRow(event.y);
        
        // コードの端にマウスがある場合はリサイズカーソルを表示
        for (auto& chord : chords)
        {
            if (chord.row == row)
            {
                bool isStartEdge = false;
                if (isPointOnChordEdge(event.x, event.y, chord, isStartEdge))
                {
                    setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
                    return;
                }
            }
        }
    }
    
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void ChordRegistrationComponent::startChordResize(Chord* chord, bool isStartEdge)
{
    if (chord == nullptr) return;
    
    isResizing = true;
    resizingChord = chord;
    isResizingStart = isStartEdge;
    originalStartTick = chord->startTick;
    originalEndTick = chord->endTick;
    
    // リサイズ中のカーソルを設定
    setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
}

void ChordRegistrationComponent::updateChordResize(int newTick)
{
    if (!isResizing || resizingChord == nullptr) return;
    
    // グリッド線に吸着
    int snappedTick = isResizingStart ? findLeftGridPosition(newTick) : findRightGridPosition(newTick);
    
    // リサイズ中のコードのインデックスを取得
    int resizingChordIndex = -1;
    for (size_t i = 0; i < chords.size(); ++i)
    {
        if (&chords[i] == resizingChord)
        {
            resizingChordIndex = static_cast<int>(i);
            break;
        }
    }
    
    if (resizingChordIndex == -1) return; // リサイズ中のコードが見つからない
    
    // 元のコードの情報を保存
    int originalRow = resizingChord->row;
    
    // 最小グリッド1マス分のサイズを計算
    int minGridSize = 1;
    if (!gridLinePositions.empty() && gridLinePositions.size() > 1)
    {
        // 隣接するグリッド線の間隔を取得
        for (size_t i = 1; i < gridLinePositions.size(); ++i)
        {
            int interval = gridLinePositions[i].tick - gridLinePositions[i-1].tick;
            if (interval > 0)
            {
                minGridSize = interval;
                break;
            }
        }
    }
    
    if (isResizingStart)
    {
        // 開始位置をリサイズ（左端を動かす）
        int maxStartTick = originalEndTick - minGridSize; // 最小1グリッド分の長さを保証
        resizingChord->startTick = juce::jmin(snappedTick, maxStartTick);
    }
    else
    {
        // 終了位置をリサイズ（右端を動かす）
        int minEndTick = originalStartTick + minGridSize; // 最小1グリッド分の長さを保証
        resizingChord->endTick = juce::jmax(snappedTick, minEndTick);
    }
    
    // 重複するコードの端を削る（リサイズ中のコード以外）
    std::vector<int> indicesToRemove; // 完全に内包されるコードのインデックス
    
    for (int i = 0; i < static_cast<int>(chords.size()); ++i)
    {
        // リサイズ中のコード自体はスキップ
        if (i == resizingChordIndex) continue;
        
        auto& chord = chords[i];
        
        // 同じ行で重複しているコードを処理
        if (chord.row == originalRow)
        {
            // 完全に内包される場合は削除対象に追加
            if (chord.startTick >= resizingChord->startTick && chord.endTick <= resizingChord->endTick)
            {
                indicesToRemove.push_back(i);
            }
            // 部分的に重複する場合は端を削る
            else if (chord.startTick < resizingChord->endTick && chord.endTick > resizingChord->startTick)
            {
                // 左側が重複している場合（リサイズ中のコードの開始位置より前から始まって、途中で重複）
                if (chord.startTick < resizingChord->startTick && chord.endTick > resizingChord->startTick)
                {
                    // 重複部分の右端を削る
                    chord.endTick = resizingChord->startTick;
                    
                    // 最小サイズチェック
                    if (chord.endTick - chord.startTick < minGridSize)
                    {
                        indicesToRemove.push_back(i);
                    }
                }
                // 右側が重複している場合（リサイズ中のコードの終了位置より後まで続いて、途中で重複）
                else if (chord.startTick < resizingChord->endTick && chord.endTick > resizingChord->endTick)
                {
                    // 重複部分の左端を削る
                    chord.startTick = resizingChord->endTick;
                    
                    // 最小サイズチェック
                    if (chord.endTick - chord.startTick < minGridSize)
                    {
                        indicesToRemove.push_back(i);
                    }
                }
            }
        }
    }
    
    // インデックスの大きい順に削除（インデックスのずれを防ぐため）
    std::sort(indicesToRemove.rbegin(), indicesToRemove.rend());
    for (int index : indicesToRemove)
    {
        chords.erase(chords.begin() + index);
        
        // リサイズ中のコードのインデックスを調整
        if (index < resizingChordIndex)
        {
            resizingChordIndex--;
        }
    }
    
    // リサイズ中のコードのポインタを更新
    if (resizingChordIndex >= 0 && resizingChordIndex < static_cast<int>(chords.size()))
    {
        resizingChord = &chords[resizingChordIndex];
    }
    else
    {
        // リサイズ中のコードが削除された場合（通常は起こらないはず）
        isResizing = false;
        resizingChord = nullptr;
    }
    
    repaint();
}

void ChordRegistrationComponent::finishChordResize()
{
    if (!isResizing) return;
    
    isResizing = false;
    resizingChord = nullptr;
    
    // カーソルを通常に戻す
    setMouseCursor(juce::MouseCursor::NormalCursor);
    
    repaint();
}

// 指定tickでのコード取得メソッド
Chord ChordRegistrationComponent::getChordAtTick(int tick) const
{
    // メインコード（row = 0）を検索
    for (const auto& chord : chords)
    {
        if (chord.row == 0 && tick >= chord.startTick && tick < chord.endTick)
        {
            return chord;
        }
    }
    
    // 見つからない場合は無効なコードを返す
    return Chord(-1, -1, 0);
}

Chord ChordRegistrationComponent::getAlternativeChordAtTick(int tick) const
{
    // オルタナティブコード（row = 1）を検索
    for (const auto& chord : chords)
    {
        if (chord.row == 1 && tick >= chord.startTick && tick < chord.endTick)
        {
            return chord;
        }
    }
    
    // 見つからない場合は無効なコードを返す
    return Chord(-1, -1, 1);
} 