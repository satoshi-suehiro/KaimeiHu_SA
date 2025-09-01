#include "SheetMusicWindow.h"
#include "MainComponent.h"
#include "SequencerGrid.h"
#include "ChordRegistrationComponent.h"
#include "KeyConfig.h"
#include <algorithm>
#include <map>

//==============================================================================
// SheetMusicWindow の実装
//==============================================================================

SheetMusicWindow::SheetMusicWindow(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg)
    : DocumentWindow("KaimeiHu Sheet Music", juce::Colours::lightgrey, DocumentWindow::allButtons)
{
    content = std::make_unique<ContentComponent>(mainComp, sequencer, chordReg);
    setContentOwned(content.get(), false);
    
    setSize(1200, 1100);  // 高さを1100に変更
    setResizable(true, true);
    
    // 画面中央に配置
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}

SheetMusicWindow::~SheetMusicWindow()
{
}

void SheetMusicWindow::notifyPlaybackStateChanged(bool isPlaying)
{
    // ContentComponentを取得してOverviewに通知
    if (auto* contentComp = dynamic_cast<ContentComponent*>(getContentComponent()))
    {
        contentComp->notifyOverviewPlaybackStateChanged(isPlaying);
    }
}

void SheetMusicWindow::closeButtonPressed()
{
    setVisible(false);
}

//==============================================================================
// ContentComponent の実装
//==============================================================================

SheetMusicWindow::ContentComponent::ContentComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg)
    : mainComponent(mainComp), sequencerGrid(sequencer), chordRegistration(chordReg),
      tabbedComponent(juce::TabbedButtonBar::TabsAtTop)
{
    // 各タブのコンテンツコンポーネントを作成
    overviewSheet = std::make_unique<OverviewSheetComponent>(mainComp, sequencer, chordReg);
    chordMelodySheet = std::make_unique<ChordMelodySheetComponent>(mainComp, sequencer, chordReg);
    completeSheet = std::make_unique<CompleteSheetComponent>(mainComp, sequencer, chordReg);
    
    // タブを追加
    tabbedComponent.addTab("Overview", juce::Colours::lightblue, overviewSheet.get(), false);
    tabbedComponent.addTab("Chord + Melody", juce::Colours::lightgreen, chordMelodySheet.get(), false);
    tabbedComponent.addTab("Complete", juce::Colours::lightyellow, completeSheet.get(), false);
    
    // タブの高さを設定
    tabbedComponent.setTabBarDepth(40);
    
    addAndMakeVisible(tabbedComponent);
    
    // 軽量なタイマーを開始（最小限の処理のみ）
    startTimer(1000);  // 500msから1000msに変更してさらに負荷を軽減
}

SheetMusicWindow::ContentComponent::~ContentComponent()
{
    stopTimer();
}

void SheetMusicWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::white);
    
    // 共通楽曲情報の描画
    auto bounds = getLocalBounds();
    auto headerArea = bounds.removeFromTop(180); // ヘッダーエリア
    
    // タイトル
    g.setColour(juce::Colours::black);
    g.setFont(28.0f);
    auto titleArea = headerArea.removeFromTop(40);
    g.drawText("Title", titleArea, juce::Justification::centred);
    
    // アーティスト/作曲者
    g.setFont(18.0f);
    g.setColour(juce::Colours::darkgrey);
    auto artistArea = headerArea.removeFromTop(30);
    g.drawText("Artist", artistArea, juce::Justification::centred);
    
    // 説明文エリア（現在は空）
    auto descriptionArea = headerArea.removeFromTop(30);
    g.setFont(14.0f);
    g.drawText("", descriptionArea, juce::Justification::centred);
    
    // 楽曲情報（Tempo, Bars, Global Do）を一つのテキストとして表示
    g.setFont(16.0f);
    g.setColour(juce::Colours::black);
    auto infoArea = headerArea.removeFromTop(60);
    
    if (mainComponent != nullptr)
    {
        static const char* noteNames[] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
        int globalBasePitch = mainComponent->getGlobalBasePitch();
        
        juce::String infoText = "Tempo: " + juce::String((int)mainComponent->getTempo()) + 
                               ",   Bars: " + juce::String(sequencerGrid->getNumBars()) +
                               ",   Global Do: " + juce::String(noteNames[globalBasePitch]);
        
        g.drawText(infoText, infoArea, juce::Justification::centred);
    }
    
    // 区切り線
    g.setColour(juce::Colours::lightgrey);
    g.drawHorizontalLine(180, 0, getWidth());
}

void SheetMusicWindow::ContentComponent::resized()
{
    auto area = getLocalBounds();
    
    // 共通ヘッダー分を除く
    area.removeFromTop(180);
    
    // タブコンポーネントを配置
    tabbedComponent.setBounds(area);
}

void SheetMusicWindow::ContentComponent::timerCallback()
{
    // 各コンポーネントが自分で情報をfetchするようにしたため、
    // ContentComponentは最小限の制御のみ行う
    
    // 小節数の変更を検知して更新
    static int lastNumBars = 0;
    int currentNumBars = sequencerGrid ? sequencerGrid->getNumBars() : 0;
    
    if (currentNumBars != lastNumBars)
    {
        // 小節数が変更された場合、ChordMelodySheetComponentの設定を更新
        if (chordMelodySheet != nullptr)
        {
            chordMelodySheet->initializeBarScales(currentNumBars);
            chordMelodySheet->updateLayout();  // スクロール範囲も再計算
        }
        lastNumBars = currentNumBars;
    }
    
    // ChordMelodySheetComponentのスクロール同期と再生位置更新を実行
    if (chordMelodySheet != nullptr)
    {
        chordMelodySheet->updateScrollPosition();
        chordMelodySheet->updateCurrentPlayingMeasure();  // 再生位置更新を追加
    }
    
    // 現在表示されているタブのコンテンツも再描画
    int currentTabIndex = tabbedComponent.getCurrentTabIndex();
    if (auto* currentTabContent = tabbedComponent.getTabContentComponent(currentTabIndex))
    {
        currentTabContent->repaint();
    }
}

void SheetMusicWindow::ContentComponent::notifyOverviewPlaybackStateChanged(bool isPlaying)
{
    if (overviewSheet != nullptr)
    {
        overviewSheet->onPlaybackStateChanged(isPlaying);
    }
    
    // ChordMelodySheetComponentにも通知
    if (chordMelodySheet != nullptr)
    {
        chordMelodySheet->onPlaybackStateChanged(isPlaying);
    }
}

//==============================================================================
// OverviewSheetComponent の実装
//==============================================================================

SheetMusicWindow::ContentComponent::OverviewSheetComponent::OverviewSheetComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg)
    : mainComponent(mainComp), sequencerGrid(sequencer), chordRegistration(chordReg)
{
    // 1行あたりの小節数選択コンボボックス
    measuresPerRowCombo.addItem("1", 1);
    measuresPerRowCombo.addItem("2", 2);
    measuresPerRowCombo.addItem("3", 3);
    measuresPerRowCombo.addItem("4", 4);
    measuresPerRowCombo.addItem("6", 6);
    measuresPerRowCombo.addItem("8", 8);
    measuresPerRowCombo.setSelectedId(4, juce::dontSendNotification); // デフォルト4
    measuresPerRowCombo.onChange = [this]() {
        measuresPerRow = measuresPerRowCombo.getSelectedId();
        updateMeasureLayout();
        if (scrollableContent)
            scrollableContent->updateContentSize();
    };
    addAndMakeVisible(measuresPerRowCombo);
    
    measuresPerRowLabel.setText("BarsPerRow:", juce::dontSendNotification);
    measuresPerRowLabel.setColour(juce::Label::textColourId, juce::Colours::black);
    addAndMakeVisible(measuresPerRowLabel);
    
    // スクロール可能なコンテンツを作成
    scrollableContent = std::make_unique<ScrollableContent>(this);
    viewport.setViewedComponent(scrollableContent.get(), false);
    viewport.setScrollBarsShown(true, false); // 縦スクロールのみ表示
    addAndMakeVisible(viewport);
    
    // 初期レイアウト計算
    updateMeasureLayout();
    
    // KeyListenerを登録
    addKeyListener(this);
    setWantsKeyboardFocus(true);
    
    // 変更監視のタイマーを開始（適度な間隔でパフォーマンスを保つ）
    startTimer(200);  // 100msから200msに変更してCPU負荷を軽減
}

SheetMusicWindow::ContentComponent::OverviewSheetComponent::~OverviewSheetComponent()
{
    stopTimer();
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::timerCallback()
{
    if (!sequencerGrid)
        return;
    
    // 状態追跡用のstatic変数
    static int lastNumBars = 0;
    static int lastTotalTicks = 0;
    static std::vector<int> lastLoopCounts;
    static std::vector<int> lastDoRelationIds;
    static std::vector<juce::String> lastRehearsalMarks;
    static std::vector<std::pair<int, int>> lastTimeSignatures; // <numerator, denominator>
    static size_t lastChordCount = 0;  // コード数の変更検知
    static juce::String lastChordDataHash = "";  // コード内容の変更検知
    static double lastTempo = 0.0;     // テンポの変更検知
    static int lastGlobalBasePitch = -1; // グローバルDoの変更検知
    
    // 前回の再生小節を保存
    int previousPlayingMeasure = currentPlayingMeasure;
    
    // 現在の再生位置を更新
    updateCurrentPlayingMeasure();
    
    // 現在の状態を取得
    int currentNumBars = sequencerGrid->getNumBars();
    int currentTotalTicks = sequencerGrid->getTotalTicks();
    std::vector<int> currentLoopCounts;
    std::vector<int> currentDoRelationIds;
    std::vector<juce::String> currentRehearsalMarks;
    std::vector<std::pair<int, int>> currentTimeSignatures;
    
    // コード、テンポ、グローバルDoの情報を取得
    size_t currentChordCount = chordRegistration ? chordRegistration->chords.size() : 0;
    juce::String currentChordDataHash = "";
    
    // コードデータのハッシュを生成（コード内容の変更を検知するため）
    if (chordRegistration)
    {
        juce::String chordDataString;
        for (const auto& chord : chordRegistration->chords)
        {
            chordDataString += juce::String(chord.startTick) + "|" + 
                              juce::String(chord.endTick) + "|" + 
                              juce::String(chord.row) + "|" + 
                              chord.getDisplayString() + ";";
        }
        currentChordDataHash = juce::String(chordDataString.hashCode());
    }
    
    double currentTempo = mainComponent ? mainComponent->getTempo() : 120.0;
    int currentGlobalBasePitch = mainComponent ? mainComponent->getGlobalBasePitch() : 0;
    
    // 各小節の情報をfetch（小節数が変わらなくても内部情報が変更される可能性があるため）
    for (int i = 0; i < currentNumBars; ++i)
    {
        currentLoopCounts.push_back(sequencerGrid->getLoopMarkerCount(i));
        currentDoRelationIds.push_back(sequencerGrid->getDoRelationId(i));
        
        auto barProps = sequencerGrid->getBarProperties(i);
        currentRehearsalMarks.push_back(barProps.rehearsalMark);
        currentTimeSignatures.push_back({barProps.numerator, static_cast<int>(barProps.denominator)});
    }
    
    // 変更検知
    bool hasChanges = (currentNumBars != lastNumBars) || 
                     (currentTotalTicks != lastTotalTicks) ||
                     (currentLoopCounts != lastLoopCounts) ||
                     (currentDoRelationIds != lastDoRelationIds) ||
                     (currentRehearsalMarks != lastRehearsalMarks) ||
                     (currentTimeSignatures != lastTimeSignatures) ||
                     (currentChordCount != lastChordCount) ||
                     (currentChordDataHash != lastChordDataHash) ||  // コード内容の変更検知
                     (std::abs(currentTempo - lastTempo) > 0.1) ||  // テンポの微小な変化は無視
                     (currentGlobalBasePitch != lastGlobalBasePitch) ||
                     (currentPlayingMeasure != previousPlayingMeasure);  // 再生位置の変更検知
    
    // 変更時に再描画
    if (hasChanges)
    {
        // レイアウトを再計算
        updateMeasureLayout();
        
        if (scrollableContent)
        {
            scrollableContent->repaint();
        }
        
        // 状態を保存
        lastNumBars = currentNumBars;
        lastTotalTicks = currentTotalTicks;
        lastLoopCounts = currentLoopCounts;
        lastDoRelationIds = currentDoRelationIds;
        lastRehearsalMarks = currentRehearsalMarks;
        lastTimeSignatures = currentTimeSignatures;
        lastChordCount = currentChordCount;
        lastChordDataHash = currentChordDataHash;  // コードデータハッシュを保存
        lastTempo = currentTempo;
        lastGlobalBasePitch = currentGlobalBasePitch;
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::resized()
{
    auto area = getLocalBounds();
    
    // 上部のUI設定エリア（高さ40px、背景色付き）
    auto uiArea = area.removeFromTop(40);
    
    // UI設定エリアの左側にコントロールを配置
    auto controlsArea = uiArea.withTrimmedLeft(10).withTrimmedRight(10).withTrimmedTop(5).withTrimmedBottom(5);
    
    // BarsPerRowラベルとコンボボックスを配置
    measuresPerRowLabel.setBounds(controlsArea.removeFromLeft(80));
    measuresPerRowCombo.setBounds(controlsArea.removeFromLeft(60).withTrimmedLeft(5));
    
    // 将来の設定項目用のスペースを確保
    // controlsArea.removeFromLeft(20); // スペーサー
    // 他の設定項目をここに追加可能
    
    // 残りのエリアをViewportに割り当て
    viewport.setBounds(area);
    
    // レイアウトを再計算
    updateMeasureLayout();
    if (scrollableContent)
        scrollableContent->updateContentSize();
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::updateMeasureLayout()
{
    if (!mainComponent || !sequencerGrid)
        return;
        
    calculateMeasureBoxes();
    if (scrollableContent)
        scrollableContent->updateContentSize();
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::calculateMeasureBoxes()
{
    rehearsalSections.clear();
    
    if (!sequencerGrid)
        return;
        
    int numBars = sequencerGrid->getNumBars();
    if (numBars == 0)
        return;
    
    // 利用可能な描画領域を計算（Viewportのサイズを使用）
    auto drawingArea = viewport.getLocalBounds().withTrimmedTop(10); // マージン(10px)
    int availableWidth = drawingArea.getWidth() - (measureBoxMargin * 2) - REHEARSAL_MARK_WIDTH;
    
    // スクロールバーの幅を考慮
    if (viewport.isVerticalScrollBarShown())
    {
        availableWidth -= viewport.getScrollBarThickness();
    }
    
    // 行ベース管理
    int currentRow = 0;
    int currentColInRow = 0;  // 現在の行での小節位置を追跡
    
    // 全小節の改行位置を事前に計算
    std::vector<bool> shouldBreakAfterMeasure(numBars, false);
    
    // 1. リハーサルマークによる改行位置を特定
    for (int i = 1; i < numBars; ++i)  // 1から開始（0小節目の前に改行はない）
    {
        auto barProps = sequencerGrid->getBarProperties(i);
        auto prevBarProps = sequencerGrid->getBarProperties(i - 1);
        
        // リハーサルマークが空ではなく、かつ前の小節と異なる場合は改行
        if (!barProps.rehearsalMark.isEmpty() && barProps.rehearsalMark != prevBarProps.rehearsalMark)
        {
            shouldBreakAfterMeasure[i - 1] = true;  // 前の小節の後で改行
        }
    }
    
    // 2. ユーザー設定改行位置を適用
    for (int userBreak : userDefinedLineBreaks)
    {
        if (userBreak >= 0 && userBreak < numBars - 1)
        {
            shouldBreakAfterMeasure[userBreak] = true;
        }
    }
    
    // 3. 行最大小節数による改行位置を設定（他の改行がない場合のみ）
    int measuresInCurrentRow = 0;
    for (int i = 0; i < numBars; ++i)
    {
        measuresInCurrentRow++;
        
        // 既に改行が設定されている場合
        if (shouldBreakAfterMeasure[i])
        {
            measuresInCurrentRow = 0;  // 改行後なので次の行の開始
        }
        // 行最大小節数に達した場合（かつ最後の小節でない場合）
        else if (measuresInCurrentRow >= measuresPerRow && i < numBars - 1)
        {
            shouldBreakAfterMeasure[i] = true;
            measuresInCurrentRow = 0;
        }
    }
    
    // 各行の小節数を事前計算（ワイド表示用）
    std::vector<int> measuresPerRowArray;
    int currentRowMeasures = 0;
    for (int i = 0; i < numBars; ++i)
    {
        currentRowMeasures++;
        
        if (shouldBreakAfterMeasure[i] || i == numBars - 1)  // 改行または最後の小節
        {
            measuresPerRowArray.push_back(currentRowMeasures);
            currentRowMeasures = 0;
        }
    }
    
    // リハーサルマークでグループ化
    RehearsalSection currentSection;
    bool isFirstSection = true;
    currentRow = 0;
    currentColInRow = 0;
    
    for (int i = 0; i < numBars; ++i)
    {
        auto barProps = sequencerGrid->getBarProperties(i);
        juce::String rehearsalMark = barProps.rehearsalMark;
        
        // 前の小節のrehearsalMarkと比較して新しいセクションが必要かチェック
        bool needNewSection = false;
        if (isFirstSection)
        {
            needNewSection = true;
            isFirstSection = false;
        }
        else
        {
            auto prevBarProps = sequencerGrid->getBarProperties(i - 1);
            // リハーサルマークが空ではなく、かつ前の小節と異なる場合のみ新しいセクション
            needNewSection = (!rehearsalMark.isEmpty() && rehearsalMark != prevBarProps.rehearsalMark);
        }
        
        if (needNewSection)
        {
            // 前のセクションを保存
            if (!currentSection.measures.empty())
            {
                rehearsalSections.push_back(currentSection);
            }
            
            // 新しいセクション開始（改行は事前計算済み）
            currentSection = RehearsalSection();
            currentSection.markName = rehearsalMark.isEmpty() ? "" : rehearsalMark;
            currentSection.startMeasure = i;
        }
        
        // 小節ボックスを作成
        MeasureBox measureBox;
        measureBox.measureIndex = i;
        measureBox.rehearsalMark = rehearsalMark;
        measureBox.isFirstInRehearsalSection = (i == currentSection.startMeasure);
        
        // 行末かどうかを設定
        measureBox.isLastInRow = shouldBreakAfterMeasure[i] || (i == numBars - 1);  // 最後の小節も行末
        
        // 前の小節との変化をチェック
        if (i == 0)
        {
            measureBox.hasTimeSignatureChange = true;
            measureBox.hasDoRelationChange = true;
        }
        else
        {
            auto prevBarProps = sequencerGrid->getBarProperties(i - 1);
            measureBox.hasTimeSignatureChange = (barProps.numerator != prevBarProps.numerator || 
                                               barProps.denominator != prevBarProps.denominator);
            measureBox.hasDoRelationChange = (barProps.doRelationId != prevBarProps.doRelationId);
        }
        
        // 拍子情報
        if (measureBox.hasTimeSignatureChange)
        {
            // 拍子情報は drawTimeSignature 関数内で直接 BarProperties から取得するため、
            // ここでは文字列を作成する必要がない
        }
        
        // DoRelation情報
        if (measureBox.hasDoRelationChange)
        {
            static const char* relationNames[] = {
                "orig",
                "+#1 (+b11)",
                "+#2 (+b10)",
                "+#3 (+b9)",
                "+#4 (+b8)",
                "+#5 (+b7)",
                "+b6 (+#6)",
                "+b5 (+#7)",
                "+b4 (+#8)",
                "+b3 (+#9)",
                "+b2 (+#10)",
                "+b1 (+#11)",
            };
            if (barProps.doRelationId >= 1 && barProps.doRelationId <= 12)
            {
                measureBox.doRelation = relationNames[barProps.doRelationId - 1];
            }
        }
        
        // ループマーカー情報を設定
        measureBox.hasLoopMarker = sequencerGrid->hasLoopMarker(i);
        if (measureBox.hasLoopMarker)
        {
            measureBox.loopCount = sequencerGrid->getLoopMarkerCount(i);
        }
        
        // 改行のタイミングで行数を増やす
        if (i > 0 && shouldBreakAfterMeasure[i - 1])
        {
            currentRow++;
            currentColInRow = 0;  // 新しい行の最初の小節
        }
        
        // 小節幅を計算（ワイド表示対応）
        int measureBoxWidth;
        if (isRowWideDisplay(currentRow) && currentRow < measuresPerRowArray.size())
        {
            // ワイド表示の場合：その行の小節数で画面幅を分割
            int measuresInThisRow = measuresPerRowArray[currentRow];
            measureBoxWidth = (availableWidth) / measuresInThisRow;
        }
        else
        {
            // 通常表示の場合：設定された行最大小節数で分割
            measureBoxWidth = (availableWidth) / measuresPerRow;
        }
        
        // 小節ボックスの位置を計算（リハーサルマークエリアの右側に配置）
        int currentY = drawingArea.getY() + currentRow * ROW_HEIGHT;
        int measureX = measureBoxMargin + REHEARSAL_MARK_WIDTH + currentColInRow * measureBoxWidth;
        int measureY = currentY + DO_RELATION_HEIGHT; // DoRelation表示エリアの下に配置
        
        // 小節のboundsを設定（隙間なく配置）
        measureBox.bounds = juce::Rectangle<int>(measureX, measureY, measureBoxWidth, measureBoxHeight);
        
        // コード分析
        analyzeChordsForMeasure(measureBox);
        
        currentSection.measures.push_back(measureBox);
        currentSection.endMeasure = i;
        
        // 次の小節の位置を準備
        currentColInRow++;
    }
    
    // 最後のセクションを保存
    if (!currentSection.measures.empty())
    {
        rehearsalSections.push_back(currentSection);
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::analyzeChordsForMeasure(MeasureBox& measure)
{
    if (!chordRegistration)
        return;
    
    measure.chordNames.clear();
    measure.chordBounds.clear();
    
    auto barProps = sequencerGrid->getBarProperties(measure.measureIndex);
    int measureStartTick = sequencerGrid->getTickPositionForBar(measure.measureIndex);
    int measureEndTick = measureStartTick + barProps.getTotalTicks();
    
    // ChordRegistrationComponentから全コードを取得し、この小節に含まれるものを抽出
    for (const auto& chord : chordRegistration->chords)
    {
        // メインコード行（row 0）のみを対象とする
        if (chord.row != 0) continue;
        
        // コードがこの小節と重複しているかチェック
        if (chord.startTick < measureEndTick && chord.endTick > measureStartTick)
        {
            // 小節内でのコードの開始・終了位置を計算（小節境界でクリップ）
            int chordStartInMeasure = juce::jmax(chord.startTick, measureStartTick);
            int chordEndInMeasure = juce::jmin(chord.endTick, measureEndTick);
            
            // 時刻署名オフセットを考慮した小節内での位置計算
            int timeSignatureOffset = TIME_SIGNATURE_WIDTH;
            int availableWidth = measure.bounds.getWidth() - timeSignatureOffset;
            
            // 小節内でのコード位置を0-1の比率で計算
            float startRatio = (float)(chordStartInMeasure - measureStartTick) / (float)barProps.getTotalTicks();
            float endRatio = (float)(chordEndInMeasure - measureStartTick) / (float)barProps.getTotalTicks();
            
            // 実際のピクセル座標に変換
            int chordStartX = measure.bounds.getX() + timeSignatureOffset + (int)(startRatio * availableWidth);
            int chordEndX = measure.bounds.getX() + timeSignatureOffset + (int)(endRatio * availableWidth);
            int chordWidth = chordEndX - chordStartX;
            
            // Y位置は小節ボックスの縦幅の真ん中
            int chordY = measure.bounds.getY() + measure.bounds.getHeight() / 2 - (measure.bounds.getHeight() / 4); // フォント高さの半分を考慮
            int chordHeight = measure.bounds.getHeight() / 2; // フォント高さ
            
            // 正しいフォーマットされたコード名を使用
            measure.chordNames.push_back(chordRegistration->formatChordText(chord));
            measure.chordBounds.push_back(juce::Rectangle<int>(chordStartX, chordY, chordWidth, chordHeight));
        }
    }
}

juce::String SheetMusicWindow::ContentComponent::OverviewSheetComponent::getDominantChordForBeat(int measureIndex, int beatIndex)
{
    if (!chordRegistration)
        return "";
    
    auto barProps = sequencerGrid->getBarProperties(measureIndex);
    int ticksPerBeat = barProps.getTicksPerBeat();
    int measureStartTick = sequencerGrid->getTickPositionForBar(measureIndex);
    int beatStartTick = measureStartTick + beatIndex * ticksPerBeat;
    int beatEndTick = beatStartTick + ticksPerBeat;
    
    // メインコード行（row 0）のみを対象とする
    auto* chord = chordRegistration->getChordAt(beatStartTick + ticksPerBeat / 2, 0); // 拍の中央で検索
    
    if (chord)
    {
        return chord->getDisplayString();
    }
    
    return "";
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::paint(juce::Graphics& g)
{
    // 背景を塗りつぶし
    g.fillAll(juce::Colours::white);
    
    // UI設定エリアの背景を描画
    auto uiArea = getLocalBounds().removeFromTop(40);
    g.setColour(juce::Colours::white);
    g.fillRect(uiArea);
    
    // UI設定エリアの境界線は描画しない（ユーザー要求通り）
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::drawRehearsalSection(juce::Graphics& g, const RehearsalSection& section)
{
    if (section.measures.empty())
        return;
    
    // リハーサルマークを各行の左側に描画（リハーサルセクションの最初の小節がある行のみ）
    if (!section.markName.isEmpty())
    {
        g.setColour(juce::Colours::black);
        g.setFont(juce::Font(16.0f, juce::Font::bold));
        
        juce::String displayMark = section.markName;
        // 既に[]で囲まれていない場合のみ追加
        if (!displayMark.startsWith("[") || !displayMark.endsWith("]"))
        {
            displayMark = "[" + displayMark + "]";
        }
        
        // リハーサルセクションの最初の小節がある行にのみリハーサルマークを描画
        for (const auto& measure : section.measures)
        {
            if (measure.isFirstInRehearsalSection)
            {
                // リハーサルマークを行の左側に描画
                int markX = measureBoxMargin;
                int markY = measure.bounds.getY() + (measureBoxHeight - 20) / 2; // 小節ボックスの中央に合わせる
                
                g.drawText(displayMark, markX, markY, REHEARSAL_MARK_WIDTH - 5, 20, 
                          juce::Justification::centred);
                
                // リハーサルマークの下側に小節数を描画
                g.setFont(juce::Font(13.0f));
                g.setColour(juce::Colours::darkgrey);
                int measureCount = section.endMeasure - section.startMeasure + 1;
                juce::String measureCountText = "(" + juce::String(measureCount) + " bars)";
                g.drawText(measureCountText, markX, markY + 22, REHEARSAL_MARK_WIDTH - 5, 15, 
                          juce::Justification::centred);
                
                break; // 最初の小節のみ処理して終了
            }
        }
    }
    
    // DoRelation情報を描画（各行の上部に）
    drawDoRelationForSection(g, section);
    
    // 各小節ボックスを描画
    for (const auto& measure : section.measures)
    {
        drawMeasureBox(g, measure);
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::drawDoRelationForSection(juce::Graphics& g, const RehearsalSection& section)
{
    if (section.measures.empty())
        return;
    
    g.setColour(juce::Colours::darkblue);
    // DoRelationのフォントを大きく、太字に変更
    juce::Font doRelationFont(20.0f);
    doRelationFont.setBold(true);
    g.setFont(doRelationFont);
    
    // 各行のDoRelation変化をチェックして描画
    juce::String currentDoRelation = "";
    int currentRowY = -1;
    
    for (const auto& measure : section.measures)
    {
        if (measure.hasDoRelationChange && !measure.doRelation.isEmpty())
        {
            int measureRowY = measure.bounds.getY() - DO_RELATION_HEIGHT;
            
            // 新しい行または異なるDoRelationの場合のみ描画
            if (measureRowY != currentRowY || measure.doRelation != currentDoRelation)
            {
                g.drawText(measure.doRelation, 
                          measure.bounds.getX(), measureRowY, 
                          120, DO_RELATION_HEIGHT, 
                          juce::Justification::left);
                
                currentDoRelation = measure.doRelation;
                currentRowY = measureRowY;
            }
        }
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::drawMeasureBox(juce::Graphics& g, const MeasureBox& measure)
{
    // 現在再生中の小節をハイライト
    if (measure.measureIndex == currentPlayingMeasure)
    {
        g.setColour(juce::Colours::lightblue.withAlpha(0.3f));
        g.fillRect(measure.bounds);
    }
    
    // aキーが押されている時のハイライト表示
    if (isLineBreakKeyPressed)
    {
        g.setColour(juce::Colours::yellow.withAlpha(0.2f));
        g.fillRect(measure.bounds);
        
        // 小節境界をより強調
        g.setColour(juce::Colours::orange.withAlpha(0.5f));
        g.drawRect(measure.bounds, 2);
    }
    
    // 小節ボックスの枠線
    g.setColour(juce::Colours::black);
    
    // 左端の縦線（小節の開始線）
    if (measure.hasLoopMarker)
    {
        // ループマーカーがある場合は二重線
        g.drawLine(measure.bounds.getX(), measure.bounds.getY(), 
                  measure.bounds.getX(), measure.bounds.getBottom(), 1.0f);
        g.drawLine(measure.bounds.getX() + 3, measure.bounds.getY(), 
                  measure.bounds.getX() + 3, measure.bounds.getBottom(), 1.0f);
    }
    else
    {
        // 通常の単線
        g.drawLine(measure.bounds.getX(), measure.bounds.getY(), 
                  measure.bounds.getX(), measure.bounds.getBottom(), 1.0f);
    }
    
    // 右端の縦線（小節の終了線）
    // 行の最後の小節、または全体の最後の小節の場合は必ず描画
    bool isLastMeasure = (measure.measureIndex == sequencerGrid->getNumBars() - 1);
    
    if (measure.isLastInRow || isLastMeasure)
    {
        g.drawLine(measure.bounds.getRight(), measure.bounds.getY(), 
                  measure.bounds.getRight(), measure.bounds.getBottom(), 1.0f);
    }
    
    // 上下の横線（拡張されたboundsで描画するため隙間なく連続）
    g.drawLine(measure.bounds.getX(), measure.bounds.getY(), 
              measure.bounds.getRight(), measure.bounds.getY(), 1.0f);
    g.drawLine(measure.bounds.getX(), measure.bounds.getBottom(), 
              measure.bounds.getRight(), measure.bounds.getBottom(), 1.0f);
    
    // 各種情報を描画（DoRelationは除く - セクションレベルで描画済み）
    drawMeasureNumber(g, measure);
    drawTimeSignature(g, measure);
    drawLoopMarker(g, measure);
    drawChords(g, measure);
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::drawMeasureNumber(juce::Graphics& g, const MeasureBox& measure)
{
    g.setColour(juce::Colours::black);
    g.setFont(juce::Font(12.0f));
    
    juce::String measureNumber = juce::String(measure.measureIndex + 1);
    g.drawText(measureNumber, measure.bounds.getX(), measure.bounds.getY() - 20, 
              measure.bounds.getWidth(), 15, juce::Justification::centred);
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::drawTimeSignature(juce::Graphics& g, const MeasureBox& measure)
{
    if (!measure.hasTimeSignatureChange)
        return;

    auto convertDenominatorToNoteValue = [](TimeSignatureDenominator denominator) -> int {
        switch (denominator) {
            case TimeSignatureDenominator::WHOLE_NOTE:      return 1;
            case TimeSignatureDenominator::HALF_NOTE:       return 2;
            case TimeSignatureDenominator::QUARTER_NOTE:    return 4;
            case TimeSignatureDenominator::EIGHTH_NOTE:     return 8;
            case TimeSignatureDenominator::SIXTEENTH_NOTE:  return 16;
            case TimeSignatureDenominator::THIRTY_SECOND_NOTE: return 32;
            default: return 4;
        }
    };

    // 時刻記号データを取得
    BarProperties barProperties = sequencerGrid->getBarProperties(measure.measureIndex);
    int numeratorValue = barProperties.numerator;
    int denominatorValue = convertDenominatorToNoteValue(barProperties.denominator);
    
    // フォント設定
    g.setFont(juce::Font((float)(measureBoxHeight / 2), juce::Font::bold));
    g.setColour(juce::Colours::black);
    
    // 基本的な配置設定
    int measureX = measure.bounds.getX();
    int measureY = measure.bounds.getY();
    int measureBoxWidth = measure.bounds.getWidth();
    int measureBoxHeight = measure.bounds.getHeight();
    
    // 数字の縦幅を小節ボックスの半分に設定
    int numberHeight = measureBoxHeight / 2;
    
    // 分子のy中点：measureY + 1/4 * measureBoxHeight
    int numeratorCenterY = measureY + measureBoxHeight / 4;
    int numeratorY = numeratorCenterY - numberHeight / 2;
    
    // 分母のy中点：measureY + 3/4 * measureBoxHeight  
    int denominatorCenterY = measureY + (3 * measureBoxHeight) / 4;
    int denominatorY = denominatorCenterY - numberHeight / 2;
    
    int timeSignatureWidth = TIME_SIGNATURE_WIDTH;
    int numberCenterX = measureX + timeSignatureWidth / 2;  // 小節の左端に配置
    int numberX = numberCenterX - timeSignatureWidth / 2;
    
    // 数値描画のヘルパー関数
    auto drawTimeSignatureNumber = [&](int value, int y) {
        bool isTwoDigits = value >= 10;
        
        // 2桁の場合はより広い描画エリアとより大きなスケールを使用
        int drawingWidth = isTwoDigits ? (timeSignatureWidth * 2) : timeSignatureWidth;
        float scaleRatio = isTwoDigits ? 0.6f : 0.5f;  // 2桁の場合は60%、1桁の場合は50%
        
        // 描画位置を2桁の場合は左にずらす
        int drawingX = isTwoDigits ? (numberX - timeSignatureWidth / 2) : numberX;
        
        juce::AffineTransform transform = juce::AffineTransform::scale(scaleRatio, 1.0f, (float)numberCenterX, (float)measureY);
        
        g.addTransform(transform);
        g.drawText(juce::String(value), 
                   drawingX, y, drawingWidth, numberHeight,
                   juce::Justification::centred, false);
        g.addTransform(transform.inverted());
    };
    
    // 分子と分母を描画
    drawTimeSignatureNumber(numeratorValue, numeratorY);
    drawTimeSignatureNumber(denominatorValue, denominatorY);
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::drawLoopMarker(juce::Graphics& g, const MeasureBox& measure)
{
    if (!measure.hasLoopMarker)
        return;
        
    g.setColour(juce::Colours::darkblue);  // DoRelation表示と同じ色に変更
    // Unicode文字をサポートするフォントを明示的に指定
    juce::Font loopFont(14.0f);  // 10.0fから14.0fに拡大
    loopFont.setTypefaceName(juce::Font::getDefaultSansSerifFontName());
    g.setFont(loopFont);
    
    juce::String loopText = juce::String(juce::CharPointer_UTF8("\u00D7")) + juce::String(measure.loopCount);
    g.drawText(loopText, measure.bounds.getX(), measure.bounds.getBottom() + 2, 
              40, 15, juce::Justification::left);
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::drawChords(juce::Graphics& g, const MeasureBox& measure)
{
    if (measure.chordNames.empty() || measure.chordBounds.empty())
        return;

    // フォントの色を黒に設定
    g.setColour(juce::Colours::black);
    
    // フォントサイズを小節ボックスの高さの半分に設定し、太字にする
    juce::Font chordFont(measureBoxHeight / 2);
    chordFont.setBold(true);
    g.setFont(chordFont);
    
    for (size_t i = 0; i < measure.chordNames.size() && i < measure.chordBounds.size(); ++i)
    {
        auto chordBounds = measure.chordBounds[i];
        
        // 既にフォーマット済みのコード名を使用
        juce::String formattedChordName = measure.chordNames[i];
        
        // 50%水平スケールを適用してテキストを描画（位置は元のまま）
        juce::Graphics::ScopedSaveState saveState(g);
        
        // テキストの描画領域内でのみ50%スケールを適用
        g.reduceClipRegion(chordBounds);
        g.addTransform(juce::AffineTransform::scale(0.5f, 1.0f).translated(chordBounds.getX(), 0));
        
        // スケール適用後の描画領域を調整（文字が収まるように幅を2倍に）
        auto scaledBounds = chordBounds.withWidth(chordBounds.getWidth() * 2).withX(0);
        
        g.drawText(formattedChordName, scaledBounds, juce::Justification::centredLeft, true);
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::mouseDown(const juce::MouseEvent& event)
{
    // フォーカスを取得してキーボード入力を受け取れるようにする
    grabKeyboardFocus();
    
    // UI設定エリアのクリックは無視
    if (event.getPosition().getY() < 40)
        return;
    
    // Viewport内のクリックはScrollableContentが処理するため、ここでは何もしない
}

SheetMusicWindow::ContentComponent::OverviewSheetComponent::MeasureBox* 
SheetMusicWindow::ContentComponent::OverviewSheetComponent::findMeasureBoxAt(juce::Point<int> position)
{
    for (auto& section : rehearsalSections)
    {
        for (auto& measure : section.measures)
        {
            if (measure.bounds.contains(position))
            {
                return &measure;
            }
        }
    }
    return nullptr;
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::jumpToMeasure(int measureIndex)
{
    if (!sequencerGrid)
        return;
        
    int targetTick = sequencerGrid->getTickPositionForBar(measureIndex);
    int targetX = sequencerGrid->tickToX(targetTick);
    
    auto* viewport = sequencerGrid->getViewport();
    if (viewport)
    {
        viewport->setViewPosition(targetX - viewport->getWidth() / 4, viewport->getViewPositionY());
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::updateCurrentPlayingMeasure()
{
    if (!sequencerGrid)
    {
        currentPlayingMeasure = -1;
        return;
    }
    
    // 再生中の場合は現在の小節を取得、停止中の場合は-1を設定
    if (sequencerGrid->getIsPlaying())
    {
        currentPlayingMeasure = sequencerGrid->getCurrentBarIndex();
    }
    else
    {
        currentPlayingMeasure = -1; // 再生していない場合
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::onPlaybackStateChanged(bool isPlaying)
{
    if (!isPlaying)
    {
        // 再生停止時は現在の再生位置をリセットして再描画
        currentPlayingMeasure = -1;
        if (scrollableContent)
        {
            scrollableContent->repaint();
        }
    }
    // 再生開始時は何もしない（timerCallbackで自動的に検知される）
}



// ユーザー設定改行の管理メソッド（将来の拡張用）
void SheetMusicWindow::ContentComponent::OverviewSheetComponent::setUserLineBreakAfterMeasure(int measureIndex, bool shouldBreak)
{
    if (shouldBreak)
    {
        userDefinedLineBreaks.insert(measureIndex);
    }
    else
    {
        userDefinedLineBreaks.erase(measureIndex);
    }
    
    // レイアウトを再計算
    updateMeasureLayout();
}

bool SheetMusicWindow::ContentComponent::OverviewSheetComponent::hasUserLineBreakAfterMeasure(int measureIndex) const
{
    return userDefinedLineBreaks.find(measureIndex) != userDefinedLineBreaks.end();
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::clearAllUserLineBreaks()
{
    userDefinedLineBreaks.clear();
    
    // レイアウトを再計算
    updateMeasureLayout();
}

// ワイド表示の管理メソッド
void SheetMusicWindow::ContentComponent::OverviewSheetComponent::setRowWideDisplay(int rowIndex, bool isWide)
{
    if (isWide)
    {
        wideDisplayRows.insert(rowIndex);
    }
    else
    {
        wideDisplayRows.erase(rowIndex);
    }
    
    // レイアウトを再計算
    updateMeasureLayout();
}

bool SheetMusicWindow::ContentComponent::OverviewSheetComponent::isRowWideDisplay(int rowIndex) const
{
    return wideDisplayRows.find(rowIndex) != wideDisplayRows.end();
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::clearAllWideDisplayRows()
{
    wideDisplayRows.clear();
    
    // レイアウトを再計算
    updateMeasureLayout();
}

// KeyListener の実装
bool SheetMusicWindow::ContentComponent::OverviewSheetComponent::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent)
{
    // aキーが押された場合の処理は keyStateChanged で行う
    return false;
}

bool SheetMusicWindow::ContentComponent::OverviewSheetComponent::keyStateChanged(bool isKeyDown, juce::Component* originatingComponent)
{
    // aキーとtキーの状態を監視
    bool wasLineBreakPressed = isLineBreakKeyPressed;
    bool wasWideDisplayPressed = isWideDisplayKeyPressed;
    
    isLineBreakKeyPressed = juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_LINE_BREAK);
    isWideDisplayKeyPressed = juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_WIDE_DISPLAY);
    
    // 状態が変化した場合は再描画
    if (wasLineBreakPressed != isLineBreakKeyPressed || wasWideDisplayPressed != isWideDisplayKeyPressed)
    {
        repaint();
        if (scrollableContent)
            scrollableContent->repaint();
    }
    
    return false;
}

//==============================================================================
// OverviewSheetComponent::ScrollableContent の実装
//==============================================================================

SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::ScrollableContent(OverviewSheetComponent* parent)
    : parentComponent(parent)
{
    // KeyListenerを登録
    addKeyListener(this);
    setWantsKeyboardFocus(true);
}

SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::~ScrollableContent()
{
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::paint(juce::Graphics& g)
{
    if (!parentComponent)
        return;
    
    // 背景を塗りつぶし
    g.fillAll(juce::Colours::white);
    
    // tキーが押されている場合、行のハイライト表示
    if (parentComponent->isWideDisplayKeyPressed)
    {
        g.setColour(juce::Colour::fromRGBA(200, 220, 255, 100)); // 薄い青色
        
        // 各行の範囲を計算してハイライト
        int currentY = 0;
        int currentRow = 0;
        int measureInRow = 0;
        
        for (const auto& section : parentComponent->rehearsalSections)
        {
            for (const auto& measure : section.measures)
            {
                if (measureInRow == 0)
                {
                    // 行の開始
                    int rowHeight = ROW_HEIGHT;
                    
                    // ワイド表示行の場合は薄い赤色でハイライト
                    if (parentComponent->isRowWideDisplay(currentRow))
                    {
                        g.setColour(juce::Colour::fromRGBA(255, 200, 200, 100)); // 薄い赤色
                    }
                    else
                    {
                        g.setColour(juce::Colour::fromRGBA(200, 220, 255, 100)); // 薄い青色
                    }
                    
                    g.fillRect(0, currentY, getWidth(), rowHeight);
                }
                
                measureInRow++;
                if (measure.isLastInRow)
                {
                    currentY += ROW_HEIGHT;
                    currentRow++;
                    measureInRow = 0;
                }
            }
        }
    }
    
    // 現在の再生位置を更新
    parentComponent->updateCurrentPlayingMeasure();
    
    // リハーサルセクションを描画
    for (const auto& section : parentComponent->rehearsalSections)
    {
        parentComponent->drawRehearsalSection(g, section);
    }
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::resized()
{
    updateContentSize();
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::mouseDown(const juce::MouseEvent& event)
{
    if (!parentComponent)
        return;
    
    // フォーカスを取得してキーボード入力を受け取れるようにする
    grabKeyboardFocus();
    
    // マウスクリックイベントを親コンポーネントに転送
    auto* measureBox = parentComponent->findMeasureBoxAt(event.getPosition());
    if (measureBox)
    {
        // tキーが押されている場合はワイド表示設定
        if (parentComponent->isWideDisplayKeyPressed)
        {
            // クリックされた小節の行番号を特定
            int rowIndex = parentComponent->findRowIndexForMeasure(measureBox->measureIndex);
            if (rowIndex >= 0)
            {
                // 現在の設定状態を切り替え
                bool currentlyWide = parentComponent->isRowWideDisplay(rowIndex);
                parentComponent->setRowWideDisplay(rowIndex, !currentlyWide);
            }
        }
        // aキーが押されている場合は改行設定
        else if (parentComponent->isLineBreakKeyPressed)
        {
            // 現在の設定状態を切り替え
            bool currentlyHasBreak = parentComponent->hasUserLineBreakAfterMeasure(measureBox->measureIndex);
            parentComponent->setUserLineBreakAfterMeasure(measureBox->measureIndex, !currentlyHasBreak);
        }
        else
        {
            // 通常のクリック処理（小節へのジャンプ）
            parentComponent->jumpToMeasure(measureBox->measureIndex);
        }
    }
}

// ScrollableContent の KeyListener 実装
bool SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent)
{
    // 親コンポーネントに転送
    if (parentComponent)
        return parentComponent->keyPressed(key, originatingComponent);
    return false;
}

bool SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::keyStateChanged(bool isKeyDown, juce::Component* originatingComponent)
{
    // 親コンポーネントに転送
    if (parentComponent)
        return parentComponent->keyStateChanged(isKeyDown, originatingComponent);
    return false;
}

void SheetMusicWindow::ContentComponent::OverviewSheetComponent::ScrollableContent::updateContentSize()
{
    if (!parentComponent || parentComponent->rehearsalSections.empty())
    {
        setSize(getParentWidth(), 100);
        return;
    }
    
    // 最後のセクションの最後の小節から必要な高さを計算
    int maxY = 0;
    for (const auto& section : parentComponent->rehearsalSections)
    {
        for (const auto& measure : section.measures)
        {
            int measureBottom = measure.bounds.getBottom() + 30; // 余白を追加
            maxY = juce::jmax(maxY, measureBottom);
        }
    }
    
    // 最小高さを確保
    maxY = juce::jmax(maxY, 200);
    
    setSize(getParentWidth(), maxY);
}

//==============================================================================
// ChordMelodySheetComponent の実装
//==============================================================================

SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ChordMelodySheetComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg)
    : mainComponent(mainComp), sequencerGrid(sequencer), chordRegistration(chordReg),
      scrollableContent(std::make_unique<ScrollableContent>(this))
{
    // ズームスライダーの設定
    zoomSlider.setRange(0.1, 0.75, 0.05);
    zoomSlider.setValue(1.0);
    zoomSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    zoomSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);  // 数値入力ボックスを削除
    zoomSlider.onValueChange = [this] { updateZoom(); };
    addAndMakeVisible(zoomSlider);
    
    // ズームラベルの設定
    zoomLabel.setText("Horizontal Scale:", juce::dontSendNotification);  // より明確なキャプションに変更
    zoomLabel.setColour(juce::Label::textColourId, juce::Colours::black);  // テキスト色を明示的に設定
    zoomLabel.setFont(juce::Font(14.0f));  // フォントサイズを明示的に設定
    zoomLabel.setJustificationType(juce::Justification::centredRight);  // 右寄せで表示
    addAndMakeVisible(zoomLabel);
    
    // リセットボタンの設定
    resetScalesButton.setButtonText("Reset");
    resetScalesButton.setColour(juce::TextButton::buttonColourId, juce::Colours::lightgrey);
    resetScalesButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    resetScalesButton.onClick = [this] { resetAllBarScales(); };
    addAndMakeVisible(resetScalesButton);
    
    // ビューポートの設定
    viewport.setViewedComponent(scrollableContent.get(), false);
    addAndMakeVisible(viewport);
    
    // 個別小節スケールの初期化
    initializeBarScales(sequencerGrid->getNumBars());
    
    // 初期サイズ設定
    updateZoom();
    
    // タイマーは不要（ContentComponentの強制再描画に依存）
    // startTimer(100);  // 削除：ContentComponentが1000msごとに再描画
}

SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::~ChordMelodySheetComponent()
{
    // stopTimer();  // 削除：タイマーを使用していないため不要
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::white);
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::resized()
{
    auto bounds = getLocalBounds();
    
    // 上部のコントロールエリア
    auto controlArea = bounds.removeFromTop(40);
    controlArea.removeFromLeft(10);
    
    zoomLabel.setBounds(controlArea.removeFromLeft(120));  // ラベル幅を拡大
    zoomSlider.setBounds(controlArea.removeFromLeft(200));
    controlArea.removeFromLeft(10);  // スライダーとボタンの間のマージン
    
    // リセットボタンの領域を取得して、上下に余白を設けて小さくする
    auto buttonArea = controlArea.removeFromLeft(80);
    buttonArea.removeFromTop(8);   // 上の余白
    buttonArea.removeFromBottom(8); // 下の余白
    resetScalesButton.setBounds(buttonArea);  // リセットボタン（縦横ともに小さく）
    
    controlArea.removeFromLeft(20);
    
    // 残りの領域をビューポートに割り当て
    viewport.setBounds(bounds);
    
    // 構造変更の可能性を考慮してupdateZoom()を実行
    // （小節数やティック数の変更に対応）
    updateZoom();
}

// timerCallback()削除：ContentComponentの強制再描画に依存
// 構造変更時のupdateZoom()は以下で代替：
// - zoomSlider.onValueChange
// - resized()での構造変化検知
// 
// SequencerGridとのスクロール同期はContentComponent::timerCallback()で実行

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::updateZoom()
{
    pixelsPerTick = static_cast<float>(zoomSlider.getValue());
    
    if (sequencerGrid != nullptr)
    {
        // 個別スケールを考慮した総幅を計算
        int contentWidth = LEFT_MARGIN + 100;  // 基本のマージン
        int numBars = sequencerGrid->getNumBars();
        
        for (int barIndex = 0; barIndex < numBars; ++barIndex)
        {
            // その小節の実効スケール（全体スケール × 個別スケール）で幅を計算
            float effectiveScale = getEffectiveScale(barIndex);
            int ticksInBar = sequencerGrid->getBarProperties(barIndex).getTotalTicks();
            int barWidth = static_cast<int>(ticksInBar * effectiveScale);
            contentWidth += barWidth;
        }
        
        scrollableContent->setSize(contentWidth, STAFF_HEIGHT + INFO_AREA_HEIGHT + 60);  // ループカウント表示領域を追加
    }
    
    updateScrollPosition();
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::updateScrollPosition()
{
    if (!sequencerGrid)
        return;
        
    // SequencerGridの表示位置と同期
    auto sequencerViewport = sequencerGrid->findParentComponentOfClass<juce::Viewport>();
    if (sequencerViewport)
    {
        int sequencerScrollX = sequencerViewport->getViewPositionX();
        float sequencerPixelsPerTick = sequencerGrid->getPixelsPerTick();
        
        // 相対的なスクロール位置を計算
        float relativePosition = sequencerScrollX / sequencerPixelsPerTick;
        // 個別スケールを考慮したスクロール位置を計算
        // 相対位置から対応するtickを計算し、tickToX()で正確な位置を取得
        int targetTick = static_cast<int>(relativePosition);
        int newScrollX = tickToX(targetTick) - LEFT_MARGIN;
        
        viewport.setViewPosition(newScrollX, viewport.getViewPositionY());
    }
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::drawMelodyStaff(juce::Graphics& g, int startTick, int endTick, int yOffset)
{
    if (!sequencerGrid)
        return;
        
    // 背景色
    g.setColour(juce::Colours::white);
    g.fillRect(0, yOffset, getWidth(), STAFF_HEIGHT);
    
    // 横方向のピッチライン：指定ラインのみ描画
    int xLeft = LEFT_MARGIN;
    
    // 個別スケールを考慮した右端を計算
    int xRight = LEFT_MARGIN;
    int numBars = sequencerGrid->getNumBars();
    for (int barIndex = 0; barIndex < numBars; ++barIndex)
    {
        float effectiveScale = getEffectiveScale(barIndex);
        int ticksInBar = sequencerGrid->getBarProperties(barIndex).getTotalTicks();
        xRight += static_cast<int>(ticksInBar * effectiveScale);
    }
    
    // 太線：C3(48), C6(84) - 濃いグレーの太線
    g.setColour(juce::Colours::darkgrey.withAlpha(0.8f));
    int cLines[] = {48, 72};
    for (int p : cLines)
    {
        if (p >= MELODY_MIN_PITCH && p <= MELODY_MAX_PITCH)
        {
            int y = pitchToY(p, yOffset);
            g.drawLine((float)xLeft, (float)y, (float)xRight, (float)y, 1.5f);
        }
    }
    
    // C2(36), C4(60), C5(72)は黒の太線で強調
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    int blackCLines[] = {36, 60, 84};
    for (int p : blackCLines)
    {
        if (p >= MELODY_MIN_PITCH && p <= MELODY_MAX_PITCH)
        {
            int y = pitchToY(p, yOffset);
            g.drawLine((float)xLeft, (float)y, (float)xRight, (float)y, 2.0f);
        }
    }
    
    // 点線・薄線：F#2(42), F#3(54), F#4(66), F#5(78)（低解像度モニター対応）
    g.setColour(juce::Colours::grey.withAlpha(0.9f));  // より濃い色
    float dashPattern[] = {8.0f, 3.0f};  // より長い線、短い空白
    int fsLines[] = {42, 54, 66, 78};
    for (int p : fsLines)
    {
        if (p >= MELODY_MIN_PITCH && p <= MELODY_MAX_PITCH)
        {
            int y = pitchToY(p, yOffset);
            g.drawDashedLine(juce::Line<float>((float)xLeft, (float)y, (float)xRight, (float)y), dashPattern, 2, 1.0f);
        }
    }
    
    // 縦線の描画範囲をC2-C6線にぴったり合わせる
    int staffTopY = pitchToY(MELODY_MAX_PITCH, yOffset);     // C6位置
    int staffBottomY = pitchToY(MELODY_MIN_PITCH, yOffset);  // C2位置
    
    // 小節線と拍線（個別スケール対応）
    int currentX = LEFT_MARGIN;
    
    for (int barIndex = 0; barIndex < numBars; ++barIndex)
    {
        auto barProps = sequencerGrid->getBarProperties(barIndex);
        int ticksInBar = sequencerGrid->getBarProperties(barIndex).getTotalTicks();
        float effectiveScale = getEffectiveScale(barIndex);
        
        // 小節開始線（濃いグレーの太線、ループマーカーでも単線）
        g.setColour(juce::Colours::black.withAlpha(0.8f));
        g.drawLine(currentX, staffTopY, currentX, staffBottomY, 2.0f);
        
        // 拍線（F#線と同じ点線）
        int ticksPerBeat = barProps.getTicksPerBeat();
        for (int beat = 1; beat < barProps.numerator; ++beat)
        {
            int beatOffsetTicks = beat * ticksPerBeat;
            int beatX = currentX + static_cast<int>(beatOffsetTicks * effectiveScale);
            g.setColour(juce::Colours::grey.withAlpha(0.9f));
            float beatDashPattern[] = {8.0f, 3.0f};
            g.drawDashedLine(juce::Line<float>((float)beatX, (float)staffTopY, (float)beatX, (float)staffBottomY), beatDashPattern, 2, 1.0f);
        }
        
        // 次の小節の開始位置を計算
        currentX += static_cast<int>(ticksInBar * effectiveScale);
    }
    
    // 最後の小節線
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.drawLine(currentX, staffTopY, currentX, staffBottomY, 2.0f);
    
    // ドラッグ中の小節線をハイライト表示
    if (draggingBarIndex >= 0 && draggingBarIndex < numBars)
    {
        // ドラッグ対象小節の終端線位置を計算
        int highlightX = LEFT_MARGIN;
        for (int i = 0; i <= draggingBarIndex; ++i)
        {
            float effectiveScale = getEffectiveScale(i);
            int ticksInBar = sequencerGrid->getBarProperties(i).getTotalTicks();
            highlightX += static_cast<int>(ticksInBar * effectiveScale);
        }
        
        // ハイライト描画（太い青線）
        g.setColour(juce::Colours::blue.withAlpha(0.8f));
        g.drawLine(highlightX, staffTopY, highlightX, staffBottomY, 4.0f);
    }
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::drawMelodyNotes(juce::Graphics& g, int startTick, int endTick, int yOffset)
{
    if (!sequencerGrid)
        return;
        
    // メロディノートのみを取得
    auto melodyNotes = sequencerGrid->getMelodyNotes();
    
    // 描画順序：まず偶数ノート、次に奇数ノート
    for (int drawPhase = 0; drawPhase < 2; ++drawPhase)
    {
        bool drawEvenNotes = (drawPhase == 0);  // Phase 0: 偶数ノート, Phase 1: 奇数ノート
        
        for (const auto& note : melodyNotes)
        {
            // 表示範囲外のノートはスキップ
            if (note.endTick < startTick || note.startTick > endTick)
                continue;
                
            // 描画フェーズに応じてノートをフィルタリング
            bool isEvenNote = (note.pitch % 2 == 0);
            if (drawEvenNotes != isEvenNote)
                continue;
            
        // オクターブトランスポーズ
        int octaveOffset = 0;
        int displayPitch = getTransposedPitch(note.pitch, octaveOffset);
        
        // 重なり検出と位置調整の判定
        bool shouldOffset = false;
        if (note.pitch % 2 == 1)  // MIDIノートナンバーが奇数の場合
        {
            // 同じ始端で上下+-1の位置にノートがあるかチェック
            for (const auto& otherNote : melodyNotes)
            {
                if (otherNote.startTick == note.startTick && 
                    otherNote.pitch != note.pitch &&
                    (otherNote.pitch == note.pitch - 1 || otherNote.pitch == note.pitch + 1))
                {
                    shouldOffset = true;
                    break;
                }
            }
        }
        
        // 階名を取得（SequencerGridと同様の処理）
        juce::String kaimeiText;
        
        // 全小節のbarPropertiesを取得してgetBarFromTickに渡す
        std::vector<BarProperties> allBarProperties;
        int numBars = sequencerGrid->getNumBars();
        for (int i = 0; i < numBars; ++i)
        {
            allBarProperties.push_back(sequencerGrid->getBarProperties(i));
        }
        
        int barIndex = sequencerGrid->getBarFromTick(note.startTick, allBarProperties);
        if (barIndex >= 0)
        {
            int basePitch = sequencerGrid->getBasePitch(barIndex);
            kaimeiText = note.getKaimei(basePitch);
        }
        else
        {
            // フォールバック：音名を使用
            kaimeiText = PitchUtils::midiNoteToString(displayPitch);
        }
        
        // 階名フォントを設定
        // juce::Font kaimeiFont(18.0f, juce::Font::italic | juce::Font::bold);
        juce::Font kaimeiFont(18.0f, juce::Font::italic);
        
        // 階名テキストにUnicode上付き文字でオクターブ表示を追加
        juce::String displayText = kaimeiText;
        
        // 重なりがある場合は左矢印を追加
        if (shouldOffset)
        {
            displayText = juce::String(juce::CharPointer_UTF8("′")) + displayText;
        }
        
        if (octaveOffset != 0)
        {
            // Unicode上付き文字を使用
            juce::String superscriptLeftParen = juce::String(juce::CharPointer_UTF8("\u207D"));   // ⁽
            juce::String superscriptRightParen = juce::String(juce::CharPointer_UTF8("\u207E"));  // ⁾
            juce::String superscriptSign = (octaveOffset > 0) ? 
                juce::String(juce::CharPointer_UTF8("\u207A")) :  // ⁺
                juce::String(juce::CharPointer_UTF8("\u207B"));   // ⁻
            
            // 上付き数字のUnicode文字列
            juce::String superscriptNumbers[] = {
                juce::String(juce::CharPointer_UTF8("\u2070")),  // ⁰
                juce::String(juce::CharPointer_UTF8("\u00B9")),  // ¹
                juce::String(juce::CharPointer_UTF8("\u00B2")),  // ²
                juce::String(juce::CharPointer_UTF8("\u00B3")),  // ³
                juce::String(juce::CharPointer_UTF8("\u2074")),  // ⁴
                juce::String(juce::CharPointer_UTF8("\u2075")),  // ⁵
                juce::String(juce::CharPointer_UTF8("\u2076")),  // ⁶
                juce::String(juce::CharPointer_UTF8("\u2077")),  // ⁷
                juce::String(juce::CharPointer_UTF8("\u2078")),  // ⁸
                juce::String(juce::CharPointer_UTF8("\u2079"))   // ⁹
            };
            
            int absOffset = std::abs(octaveOffset);
            if (absOffset >= 0 && absOffset <= 9)
            {
                displayText += superscriptLeftParen + superscriptSign + superscriptNumbers[absOffset] + superscriptRightParen;
            }
            else
            {
                // 9を超える場合は通常の記号を使用（括弧付き）
                displayText += "(";
                displayText += (octaveOffset > 0) ? "+" : "-";
                displayText += juce::String(absOffset);
                displayText += ")";
            }
        }
        
        // 最終的な表示テキストの幅と高さを計算
        int textWidth = kaimeiFont.getStringWidth(displayText);
        int textHeight = kaimeiFont.getHeight();
        
        // ノートの描画位置を計算（重なり回避のためのオフセット適用）
        int baseNoteStartX = tickToX(note.startTick);
        int noteStartX = shouldOffset ? baseNoteStartX + 20 : baseNoteStartX;  // 重なりがある場合20px右にずらす
        int noteEndX = tickToX(note.endTick);
        int noteWidth = noteEndX - noteStartX;
        int noteY = pitchToY(displayPitch, yOffset);
        
        // ノート長方形：横方向はノートの長さ、縦方向は階名サイズ、中心を音高に合わせる
        juce::Rectangle<int> noteRect(noteStartX, noteY - textHeight/2, noteWidth, textHeight);
        
        // ノート本体（角丸長方形、薄い青）
        g.setColour(juce::Colours::lightblue);
        g.fillRoundedRectangle(noteRect.toFloat(), 3.0f);
        
        // 濃い黒の枠線
        g.setColour(juce::Colours::black);
        g.drawRoundedRectangle(noteRect.toFloat(), 3.0f, 1.5f);
        
        // 階名テキストを描画（ノートの開始位置から3px右に、重なり回避のオフセットも適用）
        juce::Rectangle<int> textRect(noteStartX + 3, noteY - textHeight/2, textWidth, textHeight);
        g.setColour(juce::Colours::black);
        g.setFont(kaimeiFont);
        g.drawText(displayText, textRect, juce::Justification::centredLeft);
        }  // note loop
    }  // drawPhase loop
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::drawChordInfo(juce::Graphics& g, int startTick, int endTick, int yOffset)
{
    if (!sequencerGrid || !chordRegistration)
        return;
        
    // SequencerGrid形式：全コードの始点位置のみに描画
    
    // クラスのレイアウト定数を使用（行間隔を追加）
    const int ROW1_Y = yOffset + ROW_Y_OFFSET;                           // 上部1行目: yOffset + 5
    const int ROW2_Y = ROW1_Y + ROW1_HEIGHT + ROW_SPACING;               // 上部2行目: yOffset + 48（メインコード）
    const int ROW3_Y = ROW2_Y + ROW2_HEIGHT + ROW_SPACING;               // 上部3行目: yOffset + 86（オルタナティブコード）
    
    
    // 全コードを取得し、始点位置に描画
    for (const auto& chord : chordRegistration->chords)
    {
        // コードの始点位置を計算
        int chordX = tickToX(chord.startTick);
        int chordWidth = tickToX(chord.endTick) - chordX;
        
        // コードのテキストを取得
        juce::String chordText = chordRegistration->formatChordText(chord);
        
        // メインコード行（row = 0）：上部2行目
        if (chord.row == 0)
        {
            g.setColour(juce::Colours::black);
            g.setFont(juce::Font(22.0f, juce::Font::bold));  // サイズを大きく
            
            juce::Rectangle<int> mainChordRect(chordX, ROW2_Y, chordWidth, ROW2_HEIGHT);
            g.drawText(chordText, mainChordRect, juce::Justification::centredLeft, true);
        }
        // オルタナティブコード行（row = 1）：上部3行目
        else if (chord.row == 1)
        {
            g.setColour(juce::Colours::darkgrey);
            g.setFont(juce::Font(20.0f));  // サイズを大きく
            
            juce::Rectangle<int> altChordRect(chordX, ROW3_Y, chordWidth, ROW3_HEIGHT);
            g.drawText(chordText, altChordRect, juce::Justification::centredLeft, true);
        }
    }
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::drawInfoLabels(juce::Graphics& g, int startTick, int endTick, int yOffset)
{
    if (!sequencerGrid)
        return;
    
    // DoRelationId変換関数（Overview Sheetと完全に同じ）
    auto convertDoRelationIdToString = [](int doRelationId) -> juce::String {
        static const juce::String relationNames[] = {
            "orig",
            "+#1 (+b11)",
            "+#2 (+b10)",
            "+#3 (+b9)",
            "+#4 (+b8)",
            "+#5 (+b7)",
            "+b6 (+#6)",
            "+b5 (+#7)",
            "+b4 (+#8)",
            "+b3 (+#9)",
            "+b2 (+#10)",
            "+b1 (+#11)",
        };
        if (doRelationId >= 1 && doRelationId <= 12)
        {
            return relationNames[doRelationId - 1];
        }
        return juce::String(doRelationId);
    };
    
    // レイアウト定数を使用して行の位置を計算（行間隔を追加）
    const int ROW1_Y = yOffset + ROW_Y_OFFSET;                           // 上部1行目: yOffset + 5
    const int ROW2_Y = ROW1_Y + ROW1_HEIGHT + ROW_SPACING;               // 上部2行目: yOffset + 5 + 40 + 3 = yOffset + 48（メインコード）
    const int ROW3_Y = ROW2_Y + ROW2_HEIGHT + ROW_SPACING;               // 上部3行目: yOffset + 48 + 35 + 3 = yOffset + 86（オルタナティブコード）
    const int ROW4_Y = ROW3_Y + ROW3_HEIGHT + ROW_SPACING;               // 上部4行目: yOffset + 86 + 30 + 3 = yOffset + 119（小節番号）

    
    const int LOOP_COUNT_ROW_Y = yOffset + INFO_AREA_HEIGHT + STAFF_HEIGHT + 10; // 下部1行目（少し上に）
    
    // リハーサルマーク、拍子、DoRelation変更を描画
    int currentTick = 0;
    int numBars = sequencerGrid->getNumBars();
    
    for (int barIndex = 0; barIndex < numBars; ++barIndex)
    {
        auto barProps = sequencerGrid->getBarProperties(barIndex);
        int barTicks = barProps.getTotalTicks();
        int barX = tickToX(currentTick);
        
        // 左詰めパッキング用カーソル
        int xCursor = barX;
        const int itemSpacing = 6;
        
        // 1) リハーサルマーク
        if (!barProps.rehearsalMark.isEmpty())
        {
            bool isNewMark = (barIndex == 0) || 
                           (barProps.rehearsalMark != sequencerGrid->getBarProperties(barIndex - 1).rehearsalMark);
            if (isNewMark)
            {
                g.setColour(juce::Colours::black);
                juce::Font rehFont(20.0f, juce::Font::bold);
                g.setFont(rehFont);
                int rehWidth = rehFont.getStringWidth(barProps.rehearsalMark) + 8;
                int rehHeight = ROW1_HEIGHT - 4;
                // 正方形の枠線を描画
                juce::Rectangle<int> rehRect(xCursor, ROW1_Y + 2, rehWidth, rehHeight);
                g.drawRect(rehRect, 2.0f);
                g.drawText(barProps.rehearsalMark, rehRect, juce::Justification::centred);
                xCursor += rehWidth + itemSpacing;
            }
        }
        
        // 2) TimeSignature（変更時のみ）
        if (barIndex == 0 || barProps.numerator != sequencerGrid->getBarProperties(barIndex - 1).numerator ||
            barProps.denominator != sequencerGrid->getBarProperties(barIndex - 1).denominator)
        {
            auto convertDenominatorToNoteValue = [](TimeSignatureDenominator denominator) -> int {
                switch (denominator) {
                    case TimeSignatureDenominator::WHOLE_NOTE:      return 1;
                    case TimeSignatureDenominator::HALF_NOTE:       return 2;
                    case TimeSignatureDenominator::QUARTER_NOTE:    return 4;
                    case TimeSignatureDenominator::EIGHTH_NOTE:     return 8;
                    case TimeSignatureDenominator::SIXTEENTH_NOTE:  return 16;
                    case TimeSignatureDenominator::THIRTY_SECOND_NOTE: return 32;
                    default: return 4;
                }
            };
            int numeratorValue = barProps.numerator;
            int denominatorValue = convertDenominatorToNoteValue(barProps.denominator);
            g.setFont(juce::Font(18.0f, juce::Font::bold));
            g.setColour(juce::Colours::black);
            int barWidth = tickToX(currentTick + barTicks) - barX;
            int timeSignatureWidth = std::min(40, barWidth);
            int numberHeight = (ROW1_HEIGHT - 2) / 2;
            int timeSignatureX = xCursor;
            int numberCenterX = timeSignatureX + timeSignatureWidth / 2;
            int numeratorY = ROW1_Y;
            int denominatorY = ROW1_Y + numberHeight + 2;
            g.drawText(juce::String(numeratorValue), numberCenterX - timeSignatureWidth / 2, numeratorY, timeSignatureWidth, numberHeight, juce::Justification::centred);
            g.drawText(juce::String(denominatorValue), numberCenterX - timeSignatureWidth / 2, denominatorY, timeSignatureWidth, numberHeight, juce::Justification::centred);
            xCursor += timeSignatureWidth + itemSpacing;
        }
        
        // 3) DoRelation（変更時のみ）
        if (barIndex == 0 || barProps.doRelationId != sequencerGrid->getBarProperties(barIndex - 1).doRelationId)
        {
            juce::String doRelation = convertDoRelationIdToString(barProps.doRelationId);
            juce::Font doRelationFont(16.0f);
            doRelationFont.setBold(true);
            g.setFont(doRelationFont);
            g.setColour(juce::Colours::darkblue);
            int w = doRelationFont.getStringWidth(doRelation) + 4;
            int doRelationY = ROW1_Y + (ROW1_HEIGHT - 20) / 2;
            g.drawText(doRelation, xCursor, doRelationY, w, 20, juce::Justification::centredLeft);
            xCursor += w + itemSpacing;
        }
        
        // 小節番号：上部4行目、小節線の真上に配置
        g.setColour(juce::Colours::black);
        g.setFont(juce::Font(12.0f));
        juce::String measureNumber = juce::String(barIndex + 1);
        g.drawText(measureNumber, barX - 10, ROW4_Y, 20, ROW4_HEIGHT, juce::Justification::centred);
        
        // ループマーカー：L字形状で範囲を表示（ループカウントが0より大きい場合のみ）
        if (sequencerGrid->hasLoopMarker(barIndex))
        {
            int loopCount = sequencerGrid->getLoopMarkerCount(barIndex);
            if (loopCount > 0)  // ループカウントが0より大きい場合のみ描画
            {
                g.setColour(juce::Colours::darkblue);
                
                // ループマーカーの詳細設定
                int startMarkWidth = 15;    // 開始L字の横線を長く
                int endMarkWidth = 40;      // 終了反転L字の横線をさらに長く
            
            // ループ回数テキストのサイズを測定
            juce::Font loopFont(12.0f);
            g.setFont(loopFont);
            juce::String loopText = juce::String(juce::CharPointer_UTF8("\u00D7")) + juce::String(loopCount);
            int textHeight = loopFont.getHeight();
            
            // L字の横線とテキストの中心を合わせる
            int markY = LOOP_COUNT_ROW_Y + 5;
            int textCenterY = markY + textHeight / 2;
            int horizontalLineY = textCenterY;
            
            // ループ開始マーク（L字）- 縦線を少し上に延長
            int startVerticalX = barX + 3;
            g.drawLine(startVerticalX, markY - 3, startVerticalX, horizontalLineY, 2.0f);  // 縦線を上に3px延長
            // L字の横線（長く）
            g.drawLine(startVerticalX, horizontalLineY, startVerticalX + startMarkWidth, horizontalLineY, 2.0f);
            
            // ループ回数表示（横線に合わせて右にずらし）
            g.drawText(loopText, startVerticalX + startMarkWidth + 3, markY, 30, textHeight, juce::Justification::left);
            
            // 次のループマーカーまたは曲の終わりを探して反転L字を描画
            int nextLoopBar = -1;
            for (int nextBar = barIndex + 1; nextBar < numBars; ++nextBar)
            {
                if (sequencerGrid->hasLoopMarker(nextBar))
                {
                    nextLoopBar = nextBar;
                    break;
                }
            }
            
            // ループ終了位置を決定（次のループマーカーまたは曲の終わり）
            int endBarIndex = (nextLoopBar != -1) ? nextLoopBar : numBars;
            
            // 終了マーク（反転L字）の位置を計算
            int endTick = 0;
            for (int i = 0; i < endBarIndex; ++i)
            {
                endTick += sequencerGrid->getBarProperties(i).getTotalTicks();
            }
            int endX = tickToX(endTick);
            
            // 反転L字の縦線（少し左にずらし、少し上に延長）
            int endVerticalX = endX - 3;
            g.drawLine(endVerticalX, markY - 3, endVerticalX, horizontalLineY, 2.0f);  // 縦線を上に3px延長
            // 反転L字の横線（さらに長く、左に伸びる）
            g.drawLine(endVerticalX - endMarkWidth, horizontalLineY, endVerticalX, horizontalLineY, 2.0f);
            }  // loopCount > 0 の終了
        }
        
        currentTick += barTicks;
    }
}

int SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::pitchToY(int pitch, int staffYOffset) const
{
    // ピッチをY座標に変換（高いピッチが上に来る）
    int pitchIndex = MELODY_MAX_PITCH - pitch;
    return staffYOffset + pitchIndex * PITCH_LINE_HEIGHT + PITCH_LINE_HEIGHT / 2;
}

int SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::getTransposedPitch(int originalPitch, int& octaveOffset) const
{
    octaveOffset = 0;
    int transposedPitch = originalPitch;
    
    // 表示範囲内に収まるようにオクターブ調整
    while (transposedPitch < MELODY_MIN_PITCH)
    {
        transposedPitch += 12;
        octaveOffset--;
    }
    
    while (transposedPitch > MELODY_MAX_PITCH)
    {
        transposedPitch -= 12;
        octaveOffset++;
    }
    
    return transposedPitch;
}

juce::String SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::getOctaveOffsetString(int octaveOffset) const
{
    if (octaveOffset == 0)
        return "";
    else if (octaveOffset > 0)
        return "Oc" + juce::String(octaveOffset) + "+";
    else
        return "Oc" + juce::String(-octaveOffset) + "-";
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::updateCurrentPlayingMeasure()
{
    if (!sequencerGrid)
    {
        currentPlayingMeasure = -1;
        return;
    }
    
    // 再生中の場合は現在の小節を取得、停止中の場合は-1を設定
    if (sequencerGrid->getIsPlaying())
    {
        currentPlayingMeasure = sequencerGrid->getCurrentBarIndex();
    }
    else
    {
        currentPlayingMeasure = -1; // 再生していない場合
    }
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::onPlaybackStateChanged(bool isPlaying)
{
    if (!isPlaying)
    {
        // 再生停止時は現在の再生位置をリセットして再描画
        currentPlayingMeasure = -1;
        if (scrollableContent)
        {
            scrollableContent->repaint();
        }
    }
    // 再生開始時は何もしない（timerCallbackで自動的に検知される）
}

// 個別小節スケール管理メソッド
void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::initializeBarScales(int numBars)
{
    if (numBars <= 0)
    {
        barScales.clear();
        return;
    }
    
    // 既存のスケール値を保持しつつサイズ調整
    int oldSize = static_cast<int>(barScales.size());
    
    if (numBars > oldSize)
    {
        // 小節が追加された場合：新しい小節のスケールを1.0で初期化
        barScales.resize(numBars, 1.0f);
    }
    else if (numBars < oldSize)
    {
        // 小節が削除された場合：余分な要素を削除
        barScales.resize(numBars);
    }
    // numBars == oldSize の場合は何もしない（既存の値を保持）
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::setBarScale(int barIndex, float scale)
{
    if (barIndex >= 0 && barIndex < static_cast<int>(barScales.size()))
    {
        // スケール値を0.1～3.0の範囲に制限
        scale = juce::jlimit(0.1f, 3.0f, scale);
        barScales[barIndex] = scale;
        
        // サイズを再計算して再描画
        updateZoom();
    }
}

float SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::getBarScale(int barIndex) const
{
    if (barIndex >= 0 && barIndex < static_cast<int>(barScales.size()))
        return barScales[barIndex];
    return 1.0f;  // デフォルト値（範囲外や初期化前）
}

float SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::getEffectiveScale(int barIndex) const
{
    return pixelsPerTick * getBarScale(barIndex);
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::resetAllBarScales()
{
    // 全ての個別小節スケールを1.0にリセット
    for (auto& scale : barScales)
    {
        scale = 1.0f;
    }
    
    // レイアウトを再計算して再描画
    updateZoom();
    
    // ScrollableContentも再描画
    if (scrollableContent)
    {
        scrollableContent->repaint();
    }
}

int SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::tickToX(int tick) const
{
    if (!sequencerGrid)
        return LEFT_MARGIN;
    
    int x = LEFT_MARGIN;
    int currentTick = 0;
    int numBars = sequencerGrid->getNumBars();
    
    // 負のtickは左マージンを返す
    if (tick <= 0)
        return LEFT_MARGIN;
    
    for (int barIndex = 0; barIndex < numBars; ++barIndex)
    {
        int ticksInBar = sequencerGrid->getBarProperties(barIndex).getTotalTicks();
        int barEndTick = currentTick + ticksInBar;
        
        if (tick <= barEndTick)
        {
            // このバー内のtick
            int tickInBar = tick - currentTick;
            float effectiveScale = getEffectiveScale(barIndex);
            x += static_cast<int>(tickInBar * effectiveScale);
            break;
        }
        else
        {
            // このバー全体を通過
            float effectiveScale = getEffectiveScale(barIndex);
            x += static_cast<int>(ticksInBar * effectiveScale);
            currentTick = barEndTick;
        }
    }
    
    return x;
}

//==============================================================================
// CompleteSheetComponent の実装
//==============================================================================

SheetMusicWindow::ContentComponent::CompleteSheetComponent::CompleteSheetComponent(MainComponent* mainComp, SequencerGrid* sequencer, ChordRegistrationComponent* chordReg)
    : mainComponent(mainComp), sequencerGrid(sequencer), chordRegistration(chordReg)
{
    // 個別のタイマーは不要（親のContentComponentが管理）
}

SheetMusicWindow::ContentComponent::CompleteSheetComponent::~CompleteSheetComponent()
{
    // 個別のタイマーは使用していないため、stopTimer()は不要
}

void SheetMusicWindow::ContentComponent::CompleteSheetComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::white);
    
    // 共通楽曲情報の描画
    auto bounds = getLocalBounds();
    auto headerArea = bounds.removeFromTop(180); // ヘッダーエリアを拡大
    
    // タイトル
    g.setColour(juce::Colours::black);
    g.setFont(28.0f);
    auto titleArea = headerArea.removeFromTop(40);
    g.drawText("Title", titleArea, juce::Justification::centred);
    
    // アーティスト/作曲者
    g.setFont(18.0f);
    g.setColour(juce::Colours::darkgrey);
    auto artistArea = headerArea.removeFromTop(30);
    g.drawText("Artist", artistArea, juce::Justification::centred);
    
    // 説明文エリア（現在は空）
    auto descriptionArea = headerArea.removeFromTop(30);
    g.setFont(14.0f);
    g.drawText("", descriptionArea, juce::Justification::centred);
    
    // 楽曲情報（Tempo, Bars, Global Do）を一つのテキストとして表示
    g.setFont(16.0f);
    g.setColour(juce::Colours::black);
    auto infoArea = headerArea.removeFromTop(60);
    
    if (mainComponent != nullptr)
    {
        static const char* noteNames[] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
        int globalBasePitch = mainComponent->getGlobalBasePitch();
        
        juce::String infoText = "Tempo: " + juce::String((int)mainComponent->getTempo()) + 
                               ",   Bars: " + juce::String(sequencerGrid->getNumBars()) +
                               ",   Global Do: " + juce::String(noteNames[globalBasePitch]);
        
        g.drawText(infoText, infoArea, juce::Justification::centred);
    }
    
    // 区切り線
    g.setColour(juce::Colours::lightgrey);
    g.drawHorizontalLine(180, 0, getWidth());
    
    // タブ固有のタイトル
    g.setColour(juce::Colours::black);
    g.setFont(24.0f);
    g.drawText("Complete Sheet", bounds.removeFromTop(60), juce::Justification::centred);
    
    g.setFont(18.0f);
    g.setColour(juce::Colours::darkgrey);
    g.drawText("Under Development", bounds, juce::Justification::centred);
    
    // 開発中の説明テキスト
    g.setFont(14.0f);
    auto textArea = bounds.reduced(50);
    textArea.removeFromTop(100);
    
    juce::String description = 
        "This sheet displays the complete musical score.\n\n"
        "Contents include:\n"
        "• All instrumental parts\n"
        "• Complete chord voicings\n"
        "• Detailed rhythm notation\n"
        "• All ornamentations and articulations\n"
        "• Multi-channel arrangements";
    
    g.drawText(description, textArea, juce::Justification::topLeft);
}

void SheetMusicWindow::ContentComponent::CompleteSheetComponent::resized()
{
}

void SheetMusicWindow::ContentComponent::CompleteSheetComponent::timerCallback()
{
    // このメソッドは使用されないが、ヘッダーで宣言されているため残す
    // 実際の更新は親のContentComponentが行う
}

int SheetMusicWindow::ContentComponent::OverviewSheetComponent::findRowIndexForMeasure(int measureIndex)
{
    if (!sequencerGrid)
        return -1;
        
    int numBars = sequencerGrid->getNumBars();
    if (measureIndex < 0 || measureIndex >= numBars)
        return -1;
    
    // 改行位置を再計算して行番号を特定
    std::vector<bool> shouldBreakAfterMeasure(numBars, false);
    
    // 1. リハーサルマークによる改行位置を特定
    for (int i = 1; i < numBars; ++i)
    {
        auto barProps = sequencerGrid->getBarProperties(i);
        auto prevBarProps = sequencerGrid->getBarProperties(i - 1);
        
        if (!barProps.rehearsalMark.isEmpty() && barProps.rehearsalMark != prevBarProps.rehearsalMark)
        {
            shouldBreakAfterMeasure[i - 1] = true;
        }
    }
    
    // 2. ユーザー設定改行位置を適用
    for (int userBreak : userDefinedLineBreaks)
    {
        if (userBreak >= 0 && userBreak < numBars - 1)
        {
            shouldBreakAfterMeasure[userBreak] = true;
        }
    }
    
    // 3. 行最大小節数による改行位置を設定
    int measuresInCurrentRow = 0;
    for (int i = 0; i < numBars; ++i)
    {
        measuresInCurrentRow++;
        
        if (shouldBreakAfterMeasure[i])
        {
            measuresInCurrentRow = 0;
        }
        else if (measuresInCurrentRow >= measuresPerRow && i < numBars - 1)
        {
            shouldBreakAfterMeasure[i] = true;
            measuresInCurrentRow = 0;
        }
    }
    
    // 指定された小節の行番号を計算
    int currentRow = 0;
    for (int i = 0; i < measureIndex; ++i)
    {
        if (shouldBreakAfterMeasure[i])
        {
            currentRow++;
        }
    }
    
    return currentRow;
}

//==============================================================================
// ChordMelodySheetComponent::ScrollableContent の実装
//==============================================================================

SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ScrollableContent::ScrollableContent(ChordMelodySheetComponent* parent)
    : parentComponent(parent)
{
}

SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ScrollableContent::~ScrollableContent()
{
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ScrollableContent::paint(juce::Graphics& g)
{
    if (!parentComponent || !parentComponent->sequencerGrid)
        return;
        
    // 描画範囲を計算
    auto bounds = getLocalBounds();
    int startTick = 0;
    int endTick = parentComponent->sequencerGrid->getTotalTicks();
    
    // 情報エリアの描画
    parentComponent->drawInfoLabels(g, startTick, endTick, 0);
    parentComponent->drawChordInfo(g, startTick, endTick, 0);
    
    // メロディ譜の描画
    int staffYOffset = parentComponent->INFO_AREA_HEIGHT;
    parentComponent->drawMelodyStaff(g, startTick, endTick, staffYOffset);
    parentComponent->drawMelodyNotes(g, startTick, endTick, staffYOffset);
    
    // 現在再生中の小節をハイライト（最後に描画して上書きされないようにする）
    int currentPlayingMeasure = parentComponent->getCurrentPlayingMeasure();
    if (currentPlayingMeasure >= 0)
    {
        int measureIndex = currentPlayingMeasure;
        int barStartTick = parentComponent->sequencerGrid->getTickPositionForBar(measureIndex);
        int barEndTick = (measureIndex + 1 < parentComponent->sequencerGrid->getNumBars()) 
                        ? parentComponent->sequencerGrid->getTickPositionForBar(measureIndex + 1)
                        : endTick;
        
        // 個別スケールを考慮した正確な位置計算
        int barStartX = parentComponent->tickToX(barStartTick);
        int barEndX = parentComponent->tickToX(barEndTick);
        
        // ハイライト範囲（譜面部分のみ：情報エリアの下から開始）
        int staffStartY = parentComponent->INFO_AREA_HEIGHT;
        int staffHeight = parentComponent->STAFF_HEIGHT;
        juce::Rectangle<int> highlightRect(barStartX, staffStartY, barEndX - barStartX, staffHeight);
        
        // Overviewと同じ色でハイライト
        g.setColour(juce::Colours::lightblue.withAlpha(0.3f));
        g.fillRect(highlightRect);
    }
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ScrollableContent::mouseDown(const juce::MouseEvent& event)
{
    if (!parentComponent || !parentComponent->sequencerGrid)
        return;
    
    // 小節線の近くをクリックしたかチェック
    int mouseX = event.getPosition().x;
    int mouseY = event.getPosition().y;
    
    // 譜面エリア内でのクリックかチェック（情報エリアの下）
    int staffStartY = parentComponent->INFO_AREA_HEIGHT;
    if (mouseY < staffStartY)
        return;
    
    // どの小節線（小節の終端線）がクリックされたかを判定
    int numBars = parentComponent->sequencerGrid->getNumBars();
    int targetBarIndex = -1;
    const int clickTolerance = 20;  // 20ピクセル以内でクリック検知
    
    int currentX = parentComponent->LEFT_MARGIN;
    for (int barIndex = 0; barIndex < numBars; ++barIndex)
    {
        // その小節の実効スケールで幅を計算
        float effectiveScale = parentComponent->getEffectiveScale(barIndex);
        int ticksInBar = parentComponent->sequencerGrid->getBarProperties(barIndex).getTotalTicks();
        int barWidth = static_cast<int>(ticksInBar * effectiveScale);
        
        // この小節の終端線の位置
        int barEndLineX = currentX + barWidth;
        
        // マウスがこの小節の終端線付近にあるかチェック
        if (std::abs(mouseX - barEndLineX) <= clickTolerance)
        {
            targetBarIndex = barIndex;
            break;  // 最初に見つかった小節線を使用
        }
        
        currentX = barEndLineX;
    }
    
    // 対象の小節線が見つかった場合、ドラッグ開始
    if (targetBarIndex >= 0)
    {
        parentComponent->draggingBarIndex = targetBarIndex;
        parentComponent->lastMouseX = mouseX;
    }
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ScrollableContent::mouseDrag(const juce::MouseEvent& event)
{
    if (!parentComponent || parentComponent->draggingBarIndex < 0)
        return;
    
    int mouseX = event.getPosition().x;
    int barIndex = parentComponent->draggingBarIndex;
    
    // 目標位置（マウス位置）から必要なスケールを逆算
    // まず、このドラッグ対象小節の開始位置を計算
    int barStartX = parentComponent->LEFT_MARGIN;
    for (int i = 0; i < barIndex; ++i)
    {
        float effectiveScale = parentComponent->getEffectiveScale(i);
        int ticksInBar = parentComponent->sequencerGrid->getBarProperties(i).getTotalTicks();
        barStartX += static_cast<int>(ticksInBar * effectiveScale);
    }
    
    // 目標の小節幅（マウス位置 - 小節開始位置）
    int targetBarWidth = mouseX - barStartX;
    
    // 最小幅を確保（小節が潰れすぎないように）
    targetBarWidth = std::max(targetBarWidth, 20);
    
    // この小節の基本tick数
    int ticksInBar = parentComponent->sequencerGrid->getBarProperties(barIndex).getTotalTicks();
    
    // 必要な実効スケールを計算
    float targetEffectiveScale = static_cast<float>(targetBarWidth) / ticksInBar;
    
    // 個別スケール = 実効スケール ÷ 全体スケール
    float newBarScale = targetEffectiveScale / parentComponent->pixelsPerTick;
    
    // 新しいスケール値を設定（範囲制限は setBarScale 内で行われる）
    parentComponent->setBarScale(barIndex, newBarScale);
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ScrollableContent::mouseUp(const juce::MouseEvent& event)
{
    if (!parentComponent)
        return;
    
    // ドラッグ終了（ハイライトも消える）
    parentComponent->draggingBarIndex = -1;
    
    // 最終状態で再描画
    repaint();
}

void SheetMusicWindow::ContentComponent::ChordMelodySheetComponent::ScrollableContent::resized()
{
    // 特に何もしない
} 