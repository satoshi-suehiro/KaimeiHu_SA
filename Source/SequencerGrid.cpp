#include "SequencerGrid.h"
#include "KeyConfig.h"
#include "GridVisualConfig.h"
#include "BarSettingsComponent.h"

SequencerGrid::SequencerGrid(int bars)
    : numBars(bars),
      gridContent(notes, currentPlayTick, isPlaying, timeSignatures,
                 gridLinePositions, useCustomPlayPosition, customPlayTick,
                 precalculatedBarEvents, currentBarIndex,
                 displayPlayTick, currentLoopIteration, loopMarkers, currentPreview, pixelsPerTick)
{
    // デフォルトの拍子を4/4拍子、4小節に設定
    timeSignatures.resize(bars, BarProperties());
    
    // 総tick数とグリッド線の位置を計算
    totalTicks = getTotalTicks();
    calculateGridLinePositions();

    addAndMakeVisible(viewport);
    viewport.setViewedComponent(&gridContent, false);
    updateGridSize();

    gridContent.addMouseListener(this, false);
    addKeyListener(this);
    setWantsKeyboardFocus(true);
}

SequencerGrid::~SequencerGrid()
{
    stopTimer();
}

void SequencerGrid::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);
}

void SequencerGrid::resized()
{
    viewport.setBounds(getLocalBounds());
}

void SequencerGrid::mouseDown(const juce::MouseEvent& event)
{
    // 再生中は編集を禁止
    if (isPlaying)
        return;

    grabKeyboardFocus();
    auto pos = event.getEventRelativeTo(&gridContent).getPosition();
    int rawTick = xToTick(pos.x);
    int rawNote = yToNote(pos.y);

    // 左側のグリッド位置を取得
    int leftGridTick = findLeftGridPosition(rawTick);
    
    // ノート作成時は常に左側のグリッドを使用
    dragStartTick = leftGridTick;
    
    dragStartNote = rawNote;
    editingNotePitch = rawNote; // 編集中のノートを記録

    // デバッグ出力
    juce::Logger::writeToLog("マウスダウン: ノート=" + juce::String(dragStartNote) + 
                           " Tick=" + juce::String(dragStartTick) + 
                           " RawTick=" + juce::String(rawTick));

    // 再生位置設定キーが押されている場合（ループマーカー設定）
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_PLAYHEAD))
    {
        if (dragStartTick >= 0 && dragStartTick < totalTicks)
        {
            // 小節開始位置でドラッグ
            int bar = getBarFromTick(dragStartTick, timeSignatures);
            toggleLoopMarker(bar);
            gridContent.repaint();
            return;
        }
    }

    isSelectionDrag = event.mods.isShiftDown();
    isDeleteOperation = false; // 削除操作フラグをリセット

    if (dragStartTick >= 0 && dragStartTick < totalTicks &&
        dragStartNote >= 0 && dragStartNote < TOTAL_NOTES)
    {
        isDragging = true;
        dragEndTick = dragStartTick;
        dragEndNote = dragStartNote;

        // クリックした位置にノートがあるか確認
        clickedNoteIndex = -1;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            const auto& note = notes[i];
            // ピッチが一致し、クリック位置がノートの範囲内にあるか確認
            if (note.pitch == dragStartNote && 
                (rawTick >= note.startTick && rawTick <= note.endTick))
            {
                clickedNoteIndex = static_cast<int>(i);
                juce::Logger::writeToLog("ノート検出: インデックス=" + juce::String(clickedNoteIndex) + 
                                       " ノート範囲=" + juce::String(note.startTick) + "-" + juce::String(note.endTick) + 
                                       " クリック位置=" + juce::String(rawTick));
                break;
            }
        }

        if (isSelectionDrag)
        {
            selectNotesInRange(dragStartTick, dragStartNote, dragStartTick, dragStartNote);
        }
        else if (clickedNoteIndex >= 0)
        {
            // ノートが検出された場合は削除モードをオン
            isDeleteOperation = true;
            juce::Logger::writeToLog("削除モード: オン");
        }
        else // ノートが検出されなかった場合はプレビュー開始
        {
            juce::Logger::writeToLog("プレビュー開始");
            // 右側のグリッド位置を取得
            int nextGridPos = findRightGridPosition(dragStartTick + 1);
            if (nextGridPos <= dragStartTick) nextGridPos = dragStartTick + 1;
            
            // プレビューを設定
            currentPreview.pitch = dragStartNote;
            currentPreview.startTick = dragStartTick;
            currentPreview.endTick = nextGridPos - 1;
            currentPreview.isActive = true;
        }

        gridContent.repaint();
    }
}

void SequencerGrid::mouseDrag(const juce::MouseEvent& event)
{
    // 再生中は編集を禁止
    if (isPlaying)
        return;

    if (isDragging)
    {
        auto pos = event.getEventRelativeTo(&gridContent).getPosition();
        int rawTick = xToTick(pos.x);
        int rawNote = yToNote(pos.y);

        // 適切なグリッド位置を取得
        int currentTick;
        if (rawTick < dragStartTick) {
            // 左にドラッグする場合は左のグリッドに合わせる
            currentTick = findLeftGridPosition(rawTick);
        } else {
            // 右にドラッグする場合は右のグリッドに合わせる
            currentTick = findRightGridPosition(rawTick);
        }
        int currentNote = rawNote;

        if (currentTick >= 0 && 
            currentNote >= 0 && currentNote < TOTAL_NOTES)
        {
            // ドラッグしたことを記録
            isDragMoved = (currentTick != dragStartTick || currentNote != dragStartNote);
            
            dragEndTick = currentTick;
            dragEndNote = currentNote;

            if (isSelectionDrag)
            {
                selectNotesInRange(dragStartTick, dragStartNote, dragEndTick, dragEndNote);
            }
            else if (dragEndNote == dragStartNote && !isDeleteOperation && currentPreview.isActive)
            {
                // プレビューを更新
                int first = std::min(dragStartTick, dragEndTick);
                int last = std::max(dragStartTick, dragEndTick);
                
                // totalTicksの範囲に制限
                if (last >= totalTicks)
                    last = totalTicks - 1;
                
                currentPreview.startTick = first;
                currentPreview.endTick = last;
            }
            gridContent.repaint();
        }
    }
}

void SequencerGrid::mouseUp(const juce::MouseEvent& event)
{
    // 再生中は編集を禁止
    if (isPlaying)
        return;

    juce::Logger::writeToLog("マウスアップ: Drag=" + juce::String(isDragging ? 1 : 0) + 
                           " DragMoved=" + juce::String(isDragMoved ? 1 : 0) + 
                           " ClickedNoteIndex=" + juce::String(clickedNoteIndex) + 
                           " DeleteOp=" + juce::String(isDeleteOperation ? 1 : 0));

    // ノート削除の処理
    if (isDragging && isDeleteOperation && clickedNoteIndex >= 0 && !isSelectionDrag)
    {
        // ドラッグしていないまたは小さなドラッグの場合のみ削除を実行
        if (!isDragMoved || (abs(dragEndTick - dragStartTick) < 10 && dragEndNote == dragStartNote))
        {
            juce::Logger::writeToLog("ノート削除: インデックス=" + juce::String(clickedNoteIndex));
            if (clickedNoteIndex >= 0 && clickedNoteIndex < notes.size()) {
                notes.erase(notes.begin() + clickedNoteIndex);
            }
        }
    }
    // ノート作成の処理
    else if (isDragging && currentPreview.isActive && !isSelectionDrag && !isDeleteOperation)
    {
        juce::Logger::writeToLog("プレビューからノート作成");
        // プレビューからノートを作成
        if (isDragMoved)
        {
            bool isContinuousMode = juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_CONTINUOUS_INPUT);
            
            if (isContinuousMode)
            {
                createContinuousNotes(currentPreview.pitch, currentPreview.startTick, currentPreview.endTick);
            }
            else
            {
                createOrUpdateNote(currentPreview.pitch, currentPreview.startTick, currentPreview.endTick);
            }
        }
        else
        {
            // ドラッグせずにクリックだけの場合は単一ノートを作成
            notes.emplace_back(currentPreview.pitch, currentPreview.startTick, currentPreview.endTick);
        }
    }
    
    // プレビューをクリア
    currentPreview.isActive = false;
    
    isDragging = false;
    isDragMoved = false;
    clickedNoteIndex = -1;
    isDeleteOperation = false;
    editingNotePitch = -1; // 編集終了
    
    gridContent.repaint();
}

// 新しいノート操作メソッド

void SequencerGrid::createOrUpdateNote(int pitch, int startTick, int endTick)
{
    // 開始と終了を正規化
    int first = std::min(startTick, endTick);
    int last = std::max(startTick, endTick);
    
    // 範囲チェック
    if (first < 0) first = 0;
    if (last >= totalTicks) last = totalTicks - 1;

    // ログ出力
    juce::Logger::writeToLog("ノート作成処理開始: ピッチ=" + juce::String(pitch) + 
                           " 開始tick=" + juce::String(first) + 
                           " 終了tick=" + juce::String(last));

    // 新規作成前のノート数
    int noteCountBefore = notes.size();

    // 重複するノートを削除または分割
    for (size_t i = 0; i < notes.size(); /* インクリメントは中で行う */)
    {
        auto& note = notes[i];
        if (note.pitch == pitch)
        {
            // 完全に包含されるノートを削除
            if (first <= note.startTick && last >= note.endTick)
            {
                juce::Logger::writeToLog("  完全包含ノート削除: インデックス=" + juce::String(i));
                notes.erase(notes.begin() + i);
                continue;
            }
            // 左側の重複
            else if (first <= note.startTick && last >= note.startTick && last < note.endTick)
            {
                juce::Logger::writeToLog("  左側重複調整: インデックス=" + juce::String(i) + 
                                       " 開始Tick変更: " + juce::String(note.startTick) + " -> " + juce::String(last + 1));
                note.startTick = last + 1;
                ++i;
                continue;
            }
            // 右側の重複
            else if (first > note.startTick && first <= note.endTick && last >= note.endTick)
            {
                juce::Logger::writeToLog("  右側重複調整: インデックス=" + juce::String(i) + 
                                       " 終了Tick変更: " + juce::String(note.endTick) + " -> " + juce::String(first - 1));
                note.endTick = first - 1;
                ++i;
                continue;
            }
            // 中央部分の重複（ノートを2つに分割）
            else if (first > note.startTick && last < note.endTick)
            {
                juce::Logger::writeToLog("  ノート分割: インデックス=" + juce::String(i));
                
                // 右側の新しいノートを作成
                notes.emplace_back(pitch, last + 1, note.endTick, note.isSelected);
                // 左側のノートを調整
                note.endTick = first - 1;
                ++i;
                continue;
            }
        }
        ++i;
    }

    // 新しいノートを追加
    notes.emplace_back(pitch, first, last);
    juce::Logger::writeToLog("  新規ノート追加: 合計=" + juce::String(notes.size()) + 
                           " (削除/調整=" + juce::String(noteCountBefore - notes.size() + 1) + ")");
}

void SequencerGrid::createContinuousNotes(int pitch, int startTick, int endTick)
{
    // 開始と終了を正規化
    int first = std::min(startTick, endTick);
    int last = std::max(startTick, endTick);
    
    // 範囲チェック
    if (first < 0) first = 0;
    if (last >= totalTicks) last = totalTicks - 1;

    // ログ出力
    juce::Logger::writeToLog("連続ノート作成: ピッチ=" + juce::String(pitch) + 
                           " 開始=" + juce::String(first) + 
                           " 終了=" + juce::String(last));

    // 範囲内の既存のノートを削除
    for (size_t i = 0; i < notes.size(); /* インクリメントは中で行う */)
    {
        auto& note = notes[i];
        if (note.pitch == pitch)
        {
            // 完全に範囲内にあるか一部重複するノートを削除
            if ((note.startTick >= first && note.startTick <= last) ||
                (note.endTick >= first && note.endTick <= last) ||
                (note.startTick <= first && note.endTick >= last))
            {
                notes.erase(notes.begin() + i);
                continue;
            }
        }
        ++i;
    }

    // 範囲内の各グリッド位置にノートを配置
    int currentTick = first;
    while (currentTick <= last)
    {
        // 現在のグリッド位置から次のグリッド位置を取得
        int nextGridPos = findNearestGridPosition(currentTick + 1, true);
        if (nextGridPos <= currentTick) nextGridPos = currentTick + 1;
        if (nextGridPos > last) nextGridPos = last + 1;
        
        // 連続するノートを作成
        notes.emplace_back(pitch, currentTick, nextGridPos - 1);
        
        // 次のグリッド位置へ進む
        currentTick = nextGridPos;
    }
}

void SequencerGrid::selectNotesInRange(int startTick, int startNote, int endTick, int endNote)
{
    // 範囲の正規化
    int minTick = std::min(startTick, endTick);
    int maxTick = std::max(startTick, endTick);
    int minNote = std::min(startNote, endNote);
    int maxNote = std::max(startNote, endNote);

    // まず全ノートの選択を解除
    for (auto& note : notes)
    {
        note.isSelected = false;
    }

    // 選択範囲と重なるノートを選択
    for (auto& note : notes)
    {
        if (note.pitch >= minNote && note.pitch <= maxNote)
        {
            // 選択範囲とノートが重なるかをチェック
            bool isOverlapping = (note.startTick <= maxTick && note.endTick >= minTick);
            if (isOverlapping)
            {
                note.isSelected = true;
            }
        }
    }
}

void SequencerGrid::clearSelectedNotes()
{
    // 選択されたノートを削除
    notes.erase(
        std::remove_if(notes.begin(), notes.end(), 
                     [](const Note& note) { return note.isSelected; }),
        notes.end());
    
    gridContent.repaint();
}

// グリッド線の位置を計算して保存
void SequencerGrid::calculateGridLinePositions()
{
    gridLinePositions.clear();
    
    // 小節ごとにグリッド線の位置を計算
    int currentTick = 0;
    
    for (int bar = 0; bar < timeSignatures.size(); ++bar)
    {
        const auto& timeSig = timeSignatures[bar];
        int barTicks = timeSig.getTotalTicks();
        int ticksPerBeat = timeSig.getTicksPerBeat();
        float ticksPerSubdivision = timeSig.getTicksPerSubdivision();
        
        // 小節の開始位置を追加（小節線）
        gridLinePositions.push_back(GridLinePosition(currentTick, GridLineType::Bar));
        
        // 拍線と分割線を1つのループで追加
        for (int beat = 0; beat < timeSig.numerator; ++beat)
        {
            int beatStartTick = currentTick + (beat * ticksPerBeat);
            
            // 最初の拍以外は拍線を追加
            if (beat > 0) {
                gridLinePositions.push_back(GridLinePosition(beatStartTick, GridLineType::Beat));
            }
            
            // 各拍内の分割線を追加
            for (int subdiv = 1; subdiv < timeSig.subdivisions; ++subdiv)
            {
                float exactPosition = beatStartTick + (subdiv * ticksPerSubdivision);
                int subdivTick = static_cast<int>(exactPosition + 0.5f);
                gridLinePositions.push_back(GridLinePosition(subdivTick, GridLineType::Division));
            }
        }
        
        currentTick += barTicks;
    }

    // 最後の小節の終了位置も追加（小節線）
    gridLinePositions.push_back(GridLinePosition(currentTick, GridLineType::Bar));
    
    // デバッグ出力
    juce::String log = "グリッド線位置: ";
    for (const auto& pos : gridLinePositions)
    {
        log += juce::String(pos.tick) + " (" + 
               (pos.type == GridLineType::Bar ? "Bar" : 
                pos.type == GridLineType::Beat ? "Beat" : "Division") + "), ";
    }
    juce::Logger::writeToLog(log);
}

// 与えられたtickに最も近いグリッド線の位置を返す
int SequencerGrid::findNearestGridPosition(int tick, bool preferNext) const
{
    if (gridLinePositions.empty())
        return tick;
    
    // tick位置が最初のグリッド線より前の場合
    if (tick < gridLinePositions.front().tick)
        return gridLinePositions.front().tick;
    
    // tick位置が最後のグリッド線より後の場合
    if (tick > gridLinePositions.back().tick)
        return gridLinePositions.back().tick;
    
    // 二分探索のために比較関数を定義
    auto compareFunc = [](const GridLinePosition& pos, int tickValue) {
        return pos.tick < tickValue;
    };
    
    // 二分探索で位置を検索
    auto it = std::lower_bound(gridLinePositions.begin(), gridLinePositions.end(), tick,
                              [](const GridLinePosition& pos, int tickValue) {
                                  return pos.tick < tickValue;
                              });
    
    // ちょうどtickと一致するグリッド線がある場合
    if (it != gridLinePositions.end() && it->tick == tick)
        return tick;
    
    // 前後のグリッド線を取得
    int nextPos = (it != gridLinePositions.end()) ? it->tick : gridLinePositions.back().tick;
    int prevPos = (it != gridLinePositions.begin()) ? (it - 1)->tick : gridLinePositions.front().tick;
    
    // デバッグ出力
    juce::String gridType;
    if (it != gridLinePositions.end()) {
        gridType = (it->type == GridLineType::Bar) ? "小節線" : 
                  (it->type == GridLineType::Beat) ? "拍線" : "分割線";
    }
    
    juce::Logger::writeToLog("グリッド位置検索: 元Tick=" + juce::String(tick) + 
                           " 前=" + juce::String(prevPos) + 
                           " 次=" + juce::String(nextPos) + 
                           (it != gridLinePositions.end() ? " タイプ=" + gridType : ""));
    
    // preferNextがtrueの場合は次のグリッド線を優先
    if (preferNext)
        return nextPos;
        
    // 前後どちらが近いかを判断
    return (tick - prevPos <= nextPos - tick) ? prevPos : nextPos;
}

void SequencerGrid::setTempo(double newTempo)
{
    tempo = newTempo;
    updateTimerInterval();
}

void SequencerGrid::precalculateEvents()
{
    precalculatedEvents.clear();
    precalculatedBarEvents.clear();
    
    // 1tickあたりの時間を計算
    double msPerBeat = 60000.0 / tempo;  // 1拍あたりの時間（ミリ秒）
    msPerTick = msPerBeat / 480.0;       // 1tickあたりの時間（480 ticksが1拍）
    // 1ループあたりの総tick数を計算
    allTicksPerLoop = getTotalTicks();

    // 小節変更イベントを計算
    int currentTick = 0;
    for (int bar = 0; bar < timeSignatures.size(); ++bar)
    {
        int barTicks = timeSignatures[bar].getTotalTicks();
        precalculatedBarEvents.push_back({
            currentTick,
            bar,
            currentTick,
            barTicks
        });
        currentTick += barTicks;
    }

    // ノートイベントを計算（新しいノート管理方式）
    for (const auto& note : notes)
    {
        // ノートオンイベントを追加
        precalculatedEvents.push_back({
            note.startTick,
            note.pitch,
            note.getDuration(),
            true
        });
        
        // ノートオフイベントを追加
        int endTick = note.endTick;
        if (endTick >= totalTicks)
            endTick = totalTicks - 1;
        precalculatedEvents.push_back({
            endTick + 1, // 終了位置の次のtick
            note.pitch,
            0,
            false
        });
    }

    // イベントをtick順にソート
    std::sort(precalculatedEvents.begin(), precalculatedEvents.end(),
              [](const PrecalculatedNoteEvent& a, const PrecalculatedNoteEvent& b) {
                  return a.tick < b.tick;
              });
}

void SequencerGrid::startPlayback()
{
    // 既存のアクティブなノートをクリア
    activeNotes.clear();
    
    // 開始位置の設定
    currentPlayTick = 0;  // 常に0から開始
    accumulatedTimeMs = 0.0;  // 常に0から開始
    isPlaying = true;
    currentLoopIteration = 1;  // ループ回数を初期化
    
    // イベントを事前計算
    precalculatedEvents.clear();
    precalculatedBarEvents.clear();
    precalculatedLoopEvents.clear();
    
    // 1tickあたりの時間を計算
    double msPerBeat = 60000.0 / tempo;  // 1拍あたりの時間（ミリ秒）
    msPerTick = msPerBeat / 480.0;       // 1tickあたりの時間（480 ticksが1拍）
    // 1ループあたりの総tick数を計算
    allTicksPerLoop = getTotalTicks();

    // 小節変更イベントを計算
    int currentTick = 0;
    for (int bar = 0; bar < timeSignatures.size(); ++bar)
    {
        int barTicks = timeSignatures[bar].getTotalTicks();
        precalculatedBarEvents.push_back({
            currentTick,
            bar,
            currentTick,
            barTicks
        });
        currentTick += barTicks;
    }

    // 全小節のノートを走査してイベントを計算
    for (const auto& note : notes)
    {
        // ノートオンイベントを追加
        precalculatedEvents.push_back({
            note.startTick,
            note.pitch,
            note.getDuration(),
            true
        });

        // ノートオフイベントを追加
        int endTick = note.endTick;
        if (endTick >= totalTicks)
            endTick = totalTicks - 1;
        precalculatedEvents.push_back({
            endTick + 1, // 終了位置の次のtick
            note.pitch,
            0,
            false
        });
    }

    // ループマーカーのループカウントをリセット
    for (auto& marker : loopMarkers)
    {
        marker.loopCount = marker.initialLoopCount;
        marker.currentIteration = 0;
        
        // BarSettingsComponentにリセットを通知
        if (barSettingsComponent != nullptr)
        {
            barSettingsComponent->updateLoopIterationCount(
                marker.barIndex, 
                0,
                marker.initialLoopCount
            );
        }
    }

    // ループマーカーからループイベントを事前計算
    precalculateLoopEvents();

    // イベントをtick順にソート
    std::sort(precalculatedEvents.begin(), precalculatedEvents.end(),
              [](const PrecalculatedNoteEvent& a, const PrecalculatedNoteEvent& b) {
                  return a.tick < b.tick;
              });
    
    // 小節変更イベントもtick順にソート
    std::sort(precalculatedBarEvents.begin(), precalculatedBarEvents.end(),
              [](const PrecalculatedBarEvent& a, const PrecalculatedBarEvent& b) {
                  return a.tick < b.tick;
              });
    
    // 現在のイベントインデックスを初期化
    currentEventIndex = 0;
    currentLoopEventIndex = 0;
    previousTick = currentPlayTick;
    
    // タイマーを開始
    startTimer(5);
    
    // 時間計測開始
    lastTimeMs = juce::Time::getMillisecondCounterHiRes();
    
    juce::Logger::writeToLog("再生開始: " + juce::String(currentPlayTick));
}

void SequencerGrid::stopPlayback()
{
    juce::Logger::writeToLog("再生停止");
    
    isPlaying = false;
    stopTimer();
    
    // 再生停止時に全てのアクティブなノートをオフにする
    for (const auto& note : activeNotes)
    {
        if (onNoteEvent)
        {
            NoteEvent noteOff = {
                note.first,  // ノート番号
                currentPlayTick,  // 現在の位置
                0,  // なし
                false  // ノートオフ
            };
            onNoteEvent(noteOff);
        }
    }
    activeNotes.clear();
    
    // ループマーカーの反復回数表示をリセット
    for (auto& marker : loopMarkers)
    {
        marker.currentIteration = 0;
        
        // BarSettingsComponentにリセットを通知
        if (barSettingsComponent != nullptr)
        {
            barSettingsComponent->updateLoopIterationCount(
                marker.barIndex, 
                0,
                marker.initialLoopCount
            );
        }
    }
    
    currentPlayTick = 0;
    gridContent.repaint();
}

void SequencerGrid::setNumBars(int newNumBars)
{
    if (newNumBars != numBars)
    {
        int oldNumBars = numBars;
        numBars = newNumBars;
        
        // 小節数が減少した場合、減った分の小節データを削除
        if (newNumBars < oldNumBars) {
            // 小節の設定情報を削除（完全に破棄）
            timeSignatures.resize(newNumBars);
            
            // ループマーカーも削除
            for (int i = loopMarkers.size() - 1; i >= 0; --i) {
                if (loopMarkers[i].barIndex >= newNumBars) {
                    loopMarkers.erase(loopMarkers.begin() + i);
                }
            }
        }
        else {
            // 小節が増えた場合は新しい小節にデフォルト設定を追加
            // このデフォルト設定は後でMainComponentから上書きされる
            timeSignatures.resize(newNumBars, BarProperties());
        }
        
        totalTicks = getTotalTicks();

        // ノートの範囲を調整
        adjustNotesToTotalTicks();

        updateGridSize();
    }
}

void SequencerGrid::updateGridSize()
{
    // グリッドの幅を計算（小節ごとの異なる拍子を考慮）
    int totalWidth = 0;
    
    // 各小節のピクセル幅を計算して合計
    for (int bar = 0; bar < timeSignatures.size(); ++bar) {
        int barTicks = timeSignatures[bar].getTotalTicks();
        int barWidth = static_cast<int>(barTicks * pixelsPerTick + 0.5f);
        totalWidth += barWidth;
    }
    
    // ログ出力
    juce::Logger::writeToLog("グリッドサイズ更新: 幅=" + juce::String(totalWidth) + " ピクセル, 総tick=" + juce::String(totalTicks));
    
    gridContent.setSize(totalWidth, TOTAL_NOTES * GRID_CELL_SIZE);
}

void SequencerGrid::timerCallback()
{
    if (!isPlaying)
        return;

    // 現在の時間を取得
    double currentTimeMs = juce::Time::getMillisecondCounterHiRes();
    // 前回のタイマーコールバックからの経過時間を計算
    double elapsedMs = currentTimeMs - lastTimeMs;
    lastTimeMs = currentTimeMs;

    // 累積経過時間を更新
    accumulatedTimeMs += elapsedMs;

    // 現在のtickを計算（累積経過時間から）
    int totalTicksElapsed = static_cast<int>(accumulatedTimeMs / msPerTick);
    
    // 現在のtickを計算
    displayPlayTick = currentPlayTick = totalTicksElapsed;
    
    // 局所的なループマーカーの処理（LoopMarkerとLoopCountに基づく処理）
    // この処理は全体自動リスタート設定に関わらず実行される
    processLoopEvents(currentPlayTick);
    
    // 曲の最後に到達した場合の処理
    if (currentPlayTick >= totalTicks)
    {
        if (isAutoRestartEnabled())
        {
            // 全体自動リスタートが有効の場合は最初に戻る
            currentPlayTick = 0;
            displayPlayTick = 0;
            accumulatedTimeMs = 0;
            currentEventIndex = 0;
            
            // アクティブなノートをクリア
            for (const auto& note : activeNotes)
            {
                if (onNoteEvent)
                {
                    NoteEvent noteOff = {
                        note.first,
                        totalTicks - 1,
                        0,
                        false
                    };
                    onNoteEvent(noteOff);
                }
            }
            activeNotes.clear();
            
            // ループマーカーのカウントをリセット
            for (auto& marker : loopMarkers)
            {
                marker.loopCount = marker.initialLoopCount;
                marker.currentIteration = 0;
                
                // BarSettingsComponentにリセットを通知
                if (barSettingsComponent != nullptr)
                {
                    barSettingsComponent->updateLoopIterationCount(
                        marker.barIndex, 
                        0,
                        marker.initialLoopCount
                    );
                }
            }
            
            // ループイベントを再計算
            precalculateLoopEvents();
            
            // ループ回数をインクリメント
            currentLoopIteration++;
        }
        else
        {
            // 全体自動リスタートが無効の場合は再生を停止
            stopPlayback();
            return;
        }
    }

    // 小節変更イベントを検索
    int foundBarIndex = -1;
    for (const auto& barEvent : precalculatedBarEvents)
    {
        if (barEvent.tick <= currentPlayTick && barEvent.tick + barEvent.barTicks > currentPlayTick)
        {
            foundBarIndex = barEvent.barIndex;
            break;
        }
    }
    
    // 小節が変わった場合は更新
    if (foundBarIndex != -1 && currentBarIndex != foundBarIndex)
    {
        currentBarIndex = foundBarIndex;
        gridContent.repaint();
    }

    // 現在のtickまでのイベントを処理
    while (currentEventIndex < precalculatedEvents.size() && 
           precalculatedEvents[currentEventIndex].tick <= currentPlayTick)
    {
        const auto& event = precalculatedEvents[currentEventIndex];
        
        if (onNoteEvent)
        {
            NoteEvent noteEvent = {
                event.note,
                event.tick,
                event.duration,
                event.isOn
            };
            onNoteEvent(noteEvent);

            if (event.isOn)
            {
                activeNotes[event.note] = {event.tick, event.tick + event.duration};
            }
            else
            {
                activeNotes.erase(event.note);
            }
        }

        currentEventIndex++;
    }

    previousTick = currentPlayTick;
    gridContent.repaint();
}

void SequencerGrid::processLoopEvents(int currentTick)
{
    // ループイベントがない場合
    if (precalculatedLoopEvents.empty())
        return;

    // 現在のtickに対応するループイベントを探す
    for (size_t i = 0; i < precalculatedLoopEvents.size(); ++i)
    {
        const auto& loopEvent = precalculatedLoopEvents[i];
        
        if (previousTick < loopEvent.tick && currentTick >= loopEvent.tick)
        {
            // このループイベントにはまだループ回数が残っているか？
            if (loopEvent.remainingLoops > 0)
            {
                // 残りループ回数を減らす
                precalculatedLoopEvents[i].remainingLoops--;
                
                // 対応するループマーカーの反復回数を更新
                for (auto& marker : loopMarkers)
                {
                    if (marker.tickPosition == loopEvent.targetTick)
                    {
                        // 反復回数をインクリメント
                        marker.currentIteration++;
                        
                        // BarSettingsComponentに反復回数を通知
                        if (barSettingsComponent != nullptr)
                        {
                            barSettingsComponent->updateLoopIterationCount(
                                marker.barIndex, 
                                marker.currentIteration, 
                                marker.initialLoopCount
                            );
                        }
                        
                        break;
                    }
                }
                
                // 指定位置に戻る
                currentPlayTick = loopEvent.targetTick;
                displayPlayTick = loopEvent.targetTick;
                accumulatedTimeMs = currentPlayTick * msPerTick;
                
                // ノートイベントのインデックスを更新
                currentEventIndex = 0;
                while (currentEventIndex < precalculatedEvents.size() && 
                      precalculatedEvents[currentEventIndex].tick < currentPlayTick)
                {
                    currentEventIndex++;
                }
                
                // アクティブなノートをクリア
                for (const auto& note : activeNotes)
                {
                    if (onNoteEvent)
                    {
                        NoteEvent noteOff = {
                            note.first,
                            loopEvent.tick,
                            0,
                            false
                        };
                        onNoteEvent(noteOff);
                    }
                }
                activeNotes.clear();
                
                // ループ回数をインクリメント
                currentLoopIteration++;
                
                break;
            }
        }
    }
}

int SequencerGrid::xToTick(int x) const
{
    int px = 0;
    int tick = 0;
    
    // 各小節を順に処理
    for (int bar = 0; bar < timeSignatures.size(); ++bar) {
        int barTicks = timeSignatures[bar].getTotalTicks();
        // 丸めの一貫性のために、tickToXと同じ計算方法を使用
        int barWidth = static_cast<int>(barTicks * pixelsPerTick + 0.5f);
        
        // x座標がこの小節内にある場合
        if (x < px + barWidth) {
            // 小節内でのX座標を計算
            int xInBar = x - px;
            // X座標からtickへの変換（四捨五入を使用して一貫性を保つ）
            float exactTickInBar = xInBar / pixelsPerTick;
            int tickInBar = static_cast<int>(exactTickInBar + 0.5f);
            
            // 小節内範囲チェック
            if (tickInBar >= barTicks)
                tickInBar = barTicks - 1;
            if (tickInBar < 0)
                tickInBar = 0;
                
            return tick + tickInBar;
        }
        
        // この小節ではない場合、累積値を更新
        px += barWidth;
        tick += barTicks;
    }
    
    // すべての小節を越えた場合は最大tickを返す
    return tick - 1;
}

int SequencerGrid::yToNote(int y) const
{
    return TOTAL_NOTES - 1 - (y / GRID_CELL_SIZE);
}

void SequencerGrid::updateTimerInterval()
{
    if (isPlaying)
    {
        stopTimer();
        
        // 現在の小節の拍子情報を取得
        int currentBar = getBarFromTick(currentPlayTick, timeSignatures);
        const auto& timeSig = timeSignatures[currentBar];
        
        // 拍子からtick数を取得
        int ticksPerBeat = timeSig.getTicksPerBeat();         // 1拍あたりのtick数
        
        // 1拍あたりの時間（ミリ秒）を計算
        double msPerBeat = 60000.0 / tempo;  // 1拍あたりの時間（ミリ秒）
        
        // 1tickあたりの時間（ミリ秒）を計算
        // 4分音符に対して480 ticksという比率で計算
        double msPerTick = msPerBeat * (static_cast<int>(TimeSignatureDenominator::QUARTER_NOTE) / static_cast<double>(ticksPerBeat));
        
        // タイマーを設定（最小1ms）
        startTimer(std::max(1, static_cast<int>(msPerTick)));
    }
}

bool SequencerGrid::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent)
{
    if (key.isKeyCode(KeyConfig::KEY_DELETE_NOTES))
    {
        clearSelectedNotes();
        return true;
    }
    else if (key.isKeyCode(KeyConfig::KEY_PLAYBACK_TOGGLE))
    {
        if (isPlaying)
            stopPlayback();
        else
            startPlayback();
        return true;
    }
    return false;
}

BarProperties SequencerGrid::getTimeSignature(int barIndex) const
{
    if (barIndex >= 0 && barIndex < numBars)
        return timeSignatures[barIndex];
    return BarProperties();  // デフォルトの拍子を返す
}

int SequencerGrid::getTotalTicks() const
{
    int total = 0;
    for (const auto& timeSig : timeSignatures)
    {
        total += timeSig.getTotalTicks();
    }
    return total;
}

int SequencerGrid::getBarFromTick(int tick, const std::vector<BarProperties>& timeSignatures)
{
    int currentTick = 0;
    for (int bar = 0; bar < timeSignatures.size(); ++bar)
    {
        int barTicks = timeSignatures[bar].getTotalTicks();
        if (tick < currentTick + barTicks)
            return bar;
        currentTick += barTicks;
    }
    return timeSignatures.size() - 1;
}

int SequencerGrid::getTickInBar(int tick) const
{
    int currentTick = 0;
    for (int bar = 0; bar < numBars; ++bar)
    {
        int barTicks = timeSignatures[bar].getTotalTicks();
        if (tick < currentTick + barTicks)
            return tick - currentTick;
        currentTick += barTicks;
    }
    return 0;
}

int SequencerGrid::tickToX(int tick) const
{
    int x = 0;
    int currentTick = 0;
    
    // 各小節を順に処理
    for (int bar = 0; bar < timeSignatures.size(); ++bar) {
        int barTicks = timeSignatures[bar].getTotalTicks();
        
        // tickがこの小節内にある場合
        if (tick < currentTick + barTicks) {
            // 小節内でのtick位置を計算
            int tickInBar = tick - currentTick;
            // 小節内範囲チェック
            if (tickInBar < 0) tickInBar = 0;
            if (tickInBar >= barTicks) tickInBar = barTicks - 1;
            // tickからX座標への変換（四捨五入による一貫性のある変換）
            return x + static_cast<int>(tickInBar * pixelsPerTick + 0.5f);
        }
        
        // この小節ではない場合、累積値を更新
        int barWidth = static_cast<int>(barTicks * pixelsPerTick + 0.5f);
        x += barWidth;
        currentTick += barTicks;
    }
    
    // すべての小節を越えた場合は最大X座標を返す
    return x;
}

// GridContent drawing
void SequencerGrid::GridContent::paint(juce::Graphics& g)
{
    // 背景色を設定
    if (isPlaying)
    {
        // 再生中は暗めの背景
        g.fillAll(juce::Colour(
            GridVisualConfig::BACKGROUND_COLOR_R * 0.8f,
            GridVisualConfig::BACKGROUND_COLOR_G * 0.8f,
            GridVisualConfig::BACKGROUND_COLOR_B * 0.8f
        ));
    }
    else
    {
        g.fillAll(juce::Colour(
            GridVisualConfig::BACKGROUND_COLOR_R,
            GridVisualConfig::BACKGROUND_COLOR_G,
            GridVisualConfig::BACKGROUND_COLOR_B
        ));
    }

    // 小節ごとの基準ピッチに基づいて行の背景色を描画
    int currentBarStartTick = 0;
    for (int barIndex = 0; barIndex < timeSignatures.size(); ++barIndex)
    {
        // 小節の範囲を計算
        int barTicks = timeSignatures[barIndex].getTotalTicks();
        int barStartX = static_cast<int>(currentBarStartTick * pixelsPerTick + 0.5f);
        int barWidth = static_cast<int>(barTicks * pixelsPerTick + 0.5f);
        
        // 基準ピッチを取得
        int basePitch = timeSignatures[barIndex].basePitch;
        
        // 各音程の行に色をつける
        for (int note = 0; note < TOTAL_NOTES; ++note)
        {
            // ノートのピッチクラス（0-11）を取得
            int pitchClass = note % 12;
            
            // 基準ピッチからの相対位置を計算（0=Do, 1=Re, 2=Mi, ...）
            int relativePitch = (pitchClass - basePitch + 12) % 12;
            
            // 各階名ごとに色を設定
            juce::Colour rowColor;
            bool shouldColorRow = true;
            
            switch (relativePitch)
            {
                case 0: // Do（ド）
                    rowColor = juce::Colour(
                        GridVisualConfig::ScaleDegreeColors::DO_COLOR_R,
                        GridVisualConfig::ScaleDegreeColors::DO_COLOR_G,
                        GridVisualConfig::ScaleDegreeColors::DO_COLOR_B,
                        GridVisualConfig::ScaleDegreeColors::DO_COLOR_ALPHA
                    );
                    break;
                
                case 2: // Re（レ）
                    rowColor = juce::Colour(
                        GridVisualConfig::ScaleDegreeColors::RE_COLOR_R,
                        GridVisualConfig::ScaleDegreeColors::RE_COLOR_G,
                        GridVisualConfig::ScaleDegreeColors::RE_COLOR_B,
                        GridVisualConfig::ScaleDegreeColors::RE_COLOR_ALPHA
                    );
                    break;
                
                case 4: // Mi（ミ）
                    rowColor = juce::Colour(
                        GridVisualConfig::ScaleDegreeColors::MI_COLOR_R,
                        GridVisualConfig::ScaleDegreeColors::MI_COLOR_G,
                        GridVisualConfig::ScaleDegreeColors::MI_COLOR_B,
                        GridVisualConfig::ScaleDegreeColors::MI_COLOR_ALPHA
                    );
                    break;
                
                case 5: // Fa（ファ）
                    rowColor = juce::Colour(
                        GridVisualConfig::ScaleDegreeColors::FA_COLOR_R,
                        GridVisualConfig::ScaleDegreeColors::FA_COLOR_G,
                        GridVisualConfig::ScaleDegreeColors::FA_COLOR_B,
                        GridVisualConfig::ScaleDegreeColors::FA_COLOR_ALPHA
                    );
                    break;
                
                case 7: // So（ソ）
                    rowColor = juce::Colour(
                        GridVisualConfig::ScaleDegreeColors::SO_COLOR_R,
                        GridVisualConfig::ScaleDegreeColors::SO_COLOR_G,
                        GridVisualConfig::ScaleDegreeColors::SO_COLOR_B,
                        GridVisualConfig::ScaleDegreeColors::SO_COLOR_ALPHA
                    );
                    break;
                
                case 9: // La（ラ）
                    rowColor = juce::Colour(
                        GridVisualConfig::ScaleDegreeColors::LA_COLOR_R,
                        GridVisualConfig::ScaleDegreeColors::LA_COLOR_G,
                        GridVisualConfig::ScaleDegreeColors::LA_COLOR_B,
                        GridVisualConfig::ScaleDegreeColors::LA_COLOR_ALPHA
                    );
                    break;
                
                case 11: // Ti（シ）
                    rowColor = juce::Colour(
                        GridVisualConfig::ScaleDegreeColors::TI_COLOR_R,
                        GridVisualConfig::ScaleDegreeColors::TI_COLOR_G,
                        GridVisualConfig::ScaleDegreeColors::TI_COLOR_B,
                        GridVisualConfig::ScaleDegreeColors::TI_COLOR_ALPHA
                    );
                    break;
                
                default: // その他の音は色付けしない
                    shouldColorRow = false;
                    break;
            }
            
            // 色をつける必要がある音のみ処理
            if (shouldColorRow)
            {
                // 行の位置を計算
                int rowY = (TOTAL_NOTES - 1 - note) * GRID_CELL_SIZE;
                
                // 行の背景を描画
                g.setColour(rowColor);
                g.fillRect(barStartX, rowY, barWidth, GRID_CELL_SIZE);
            }
        }
        
        // 次の小節の開始位置を更新
        currentBarStartTick += barTicks;
    }

    // グリッド描画に使用する定数
    // const float pixelsPerTick = 0.5f; - 削除して変数を使う
    
    // 全小節のグリッドを描画
    int currentTick = 0;
    int bar = 0;
    
    for (size_t i = 0; i < gridLinePositions.size(); ++i)
    {
        int tickPos = gridLinePositions[i].tick;
        int xPos = static_cast<int>(tickPos * pixelsPerTick + 0.5f);
        
        // グリッド線タイプに基づいて描画
        GridLineType lineType = gridLinePositions[i].type;
        
        // 適切な線の色と太さで描画
        if (lineType == GridLineType::Bar)
        {
            g.setColour(juce::Colours::white.withAlpha(GridVisualConfig::BAR_LINE_ALPHA));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(xPos, 0.0f, xPos, (float)(TOTAL_NOTES * GRID_CELL_SIZE)), 
                              GridVisualConfig::BAR_LINE_THICKNESS);
            g.strokePath(path, juce::PathStrokeType(GridVisualConfig::BAR_LINE_THICKNESS));
            
            // 小節番号を特定（小節位置からループマーカー参照用）
            int barIndex = -1;
            
            // 各小節の開始位置と現在のtickPos位置を比較して、正確な小節インデックスを特定する
            int barStartTick = 0;
            for (int b = 0; b < timeSignatures.size(); ++b) {
                int nextBarStartTick = barStartTick + timeSignatures[b].getTotalTicks();
                // 許容誤差を持って比較（浮動小数点の丸め誤差対策）
                const float epsilon = 0.5f;
                if (std::abs(tickPos - barStartTick) < epsilon) {
                    barIndex = b;
                    break;
                }
                barStartTick = nextBarStartTick;
            }
            
            // 有効な小節インデックスが見つかった場合のみループマーカーを処理
            if (barIndex >= 0 && barIndex < timeSignatures.size())
            {
                // ループマーカーの描画
                auto it = std::find_if(loopMarkers.begin(), loopMarkers.end(),
                                     [barIndex](const LoopMarker& marker) {
                                         return marker.barIndex == barIndex;
                                     });
                
                if (it != loopMarkers.end())
                {
                    // ループマーカーがある小節線を強調表示
                    g.setColour(juce::Colour(
                        GridVisualConfig::LOOP_MARKER_COLOR_R,
                        GridVisualConfig::LOOP_MARKER_COLOR_G,
                        GridVisualConfig::LOOP_MARKER_COLOR_B,
                        GridVisualConfig::LOOP_MARKER_ALPHA
                    ));
                    juce::Path markerPath;
                    markerPath.addLineSegment(juce::Line<float>(xPos, 0.0f, xPos, (float)(TOTAL_NOTES * GRID_CELL_SIZE)), 
                                            GridVisualConfig::LOOP_MARKER_THICKNESS);
                    g.strokePath(markerPath, juce::PathStrokeType(GridVisualConfig::LOOP_MARKER_THICKNESS));
                }
            }
        }
        else if (lineType == GridLineType::Beat)
        {
            // 拍線の描画
            g.setColour(juce::Colours::white.withAlpha(GridVisualConfig::BEAT_LINE_ALPHA));
            juce::Path beatPath;
            beatPath.addLineSegment(juce::Line<float>(xPos, 0.0f, xPos, (float)(TOTAL_NOTES * GRID_CELL_SIZE)),
                                  GridVisualConfig::BEAT_LINE_THICKNESS);
            g.strokePath(beatPath, juce::PathStrokeType(GridVisualConfig::BEAT_LINE_THICKNESS));
        }
        else // GridLineType::Division
        {
            // 分割線の描画
            g.setColour(juce::Colours::darkgrey.withAlpha(GridVisualConfig::GRID_LINE_ALPHA));
            juce::Path subdivPath;
            subdivPath.addLineSegment(juce::Line<float>(xPos, 0.0f, xPos, (float)(TOTAL_NOTES * GRID_CELL_SIZE)),
                                    GridVisualConfig::GRID_LINE_THICKNESS);
            g.strokePath(subdivPath, juce::PathStrokeType(GridVisualConfig::GRID_LINE_THICKNESS));
        }
    }

    // オクターブ線とグリッド線
    for (int y = 0; y <= TOTAL_NOTES; ++y)
    {
        // オクターブ線は通常のグリッド線と同じ扱いに変更
        g.setColour(juce::Colours::darkgrey.withAlpha(GridVisualConfig::GRID_LINE_ALPHA));
        juce::Path path;
        path.addLineSegment(juce::Line<float>(0.0f, y * GRID_CELL_SIZE, (float)getWidth(), y * GRID_CELL_SIZE),
                          GridVisualConfig::GRID_LINE_THICKNESS);
        g.strokePath(path, juce::PathStrokeType(GridVisualConfig::GRID_LINE_THICKNESS));
    }

    // ノート描画（新しいノート管理方式）
    for (const auto& note : notes)
    {
        // ノートの位置と大きさを計算
        int noteStartX = static_cast<int>(note.startTick * pixelsPerTick + 0.5f);
        int noteDurationPx = static_cast<int>((note.endTick - note.startTick + 1) * pixelsPerTick + 0.5f);
        
        // ノートの描画範囲を調整
        int rectPadding = 1;
        juce::Rectangle<int> noteRect(
            noteStartX + rectPadding,
            (TOTAL_NOTES - 1 - note.pitch) * GRID_CELL_SIZE + rectPadding,
            noteDurationPx - (rectPadding * 2),
            GRID_CELL_SIZE - (rectPadding * 2)
        );

        // ノートの色を設定
        juce::Colour noteColor(
            GridVisualConfig::NOTE_COLOR_R,
            GridVisualConfig::NOTE_COLOR_G,
            GridVisualConfig::NOTE_COLOR_B,
            GridVisualConfig::NOTE_COLOR_ALPHA
        );

        if (note.isSelected)
        {
            g.setColour(noteColor.brighter(GridVisualConfig::SELECTED_NOTE_BRIGHTNESS));
        }
        else
        {
            g.setColour(noteColor);
        }
        g.fillRect(noteRect);

        if (note.isSelected)
        {
            g.setColour(noteColor.darker(GridVisualConfig::SELECTED_NOTE_BORDER_DARKNESS));
            g.drawRect(noteRect, GridVisualConfig::SELECTED_NOTE_BORDER_THICKNESS);
        }
    }
    
    // プレビューの描画
    if (currentPreview.isActive)
    {
        // プレビューノートの位置と大きさを計算
        int noteStartX = static_cast<int>(currentPreview.startTick * pixelsPerTick + 0.5f);
        int noteDurationPx = static_cast<int>((currentPreview.endTick - currentPreview.startTick + 1) * pixelsPerTick + 0.5f);
        
        // プレビューノートの描画範囲を調整
        int rectPadding = 1;
        juce::Rectangle<int> noteRect(
            noteStartX + rectPadding,
            (TOTAL_NOTES - 1 - currentPreview.pitch) * GRID_CELL_SIZE + rectPadding,
            noteDurationPx - (rectPadding * 2),
            GRID_CELL_SIZE - (rectPadding * 2)
        );

        // プレビューノートの色を設定（通常のノートより半透明に）
        juce::Colour previewColor(
            GridVisualConfig::NOTE_COLOR_R,
            GridVisualConfig::NOTE_COLOR_G,
            GridVisualConfig::NOTE_COLOR_B,
            GridVisualConfig::NOTE_COLOR_ALPHA * 0.7f
        );
        
        g.setColour(previewColor);
        g.fillRect(noteRect);
        
        // 枠線を描画
        g.setColour(previewColor.darker(0.3f).withAlpha(0.7f));
        g.drawRect(noteRect, 1.5f);
    }

    // 再生位置の表示（現在の小節の背景）
    if (isPlaying && !precalculatedBarEvents.empty())
    {
        // 現在の小節のイベントを探して表示
        int displayBarIndex = currentBarIndex;
        if (displayBarIndex >= 0 && displayBarIndex < timeSignatures.size())
        {
            // 現在の小節の開始位置と長さを計算
            int barStartTick = 0;
            for (int i = 0; i < displayBarIndex; ++i) {
                barStartTick += timeSignatures[i].getTotalTicks();
            }
            int barTicks = timeSignatures[displayBarIndex].getTotalTicks();
            
            // 現在の小節を背景色で表示
            int xPos = static_cast<int>(barStartTick * pixelsPerTick + 0.5f);
            int barWidth = static_cast<int>(barTicks * pixelsPerTick + 0.5f);
            g.setColour(juce::Colours::yellow.withAlpha(0.3f));
            g.fillRect(xPos, 0, barWidth, TOTAL_NOTES * GRID_CELL_SIZE);
        }

        // 再生位置を赤線で表示
        int playX = static_cast<int>(displayPlayTick * pixelsPerTick + 0.5f);
        g.setColour(juce::Colours::red);
        g.drawLine(playX, 0, playX, TOTAL_NOTES * GRID_CELL_SIZE, 2.0f);
    }
}

void SequencerGrid::setTimeSignature(int barIndex, const BarProperties& timeSig)
{
    if (barIndex >= 0 && barIndex < numBars)
    {
        timeSignatures[barIndex] = timeSig;
        totalTicks = getTotalTicks();
        
        // ノートの範囲を調整
        adjustNotesToTotalTicks();
        
        // グリッド線の位置を再計算
        calculateGridLinePositions();
        
        // すべてのループマーカーの位置を更新
        for (auto& marker : loopMarkers)
        {
            // マーカーの小節位置を更新
            marker.tickPosition = getTickPositionForBar(marker.barIndex);
        }
        
        // ループイベントを再計算
        precalculatedLoopEvents.clear();
        precalculateLoopEvents();
        
        // グリッドサイズを更新
        updateGridSize();
        gridContent.repaint();
        
        // BarSettingsComponentのUIを更新（ループマーカー表示を含む）
        if (barSettingsComponent != nullptr)
        {
            for (auto& marker : loopMarkers)
            {
                barSettingsComponent->updateLoopMarkerUI(marker.barIndex);
            }
        }
    }
}

// ループマーカーをトグルする
void SequencerGrid::toggleLoopMarker(int barIndex)
{
    if (barIndex < 0 || barIndex >= numBars)
        return;

    // 既存のマーカーを探す
    auto it = std::find_if(loopMarkers.begin(), loopMarkers.end(),
                          [barIndex](const LoopMarker& marker) {
                              return marker.barIndex == barIndex;
                          });

    if (it != loopMarkers.end())
    {
        // マーカーが存在する場合は削除
        loopMarkers.erase(it);
        
        // BarSettingsComponentに反復回数表示をクリアするよう通知
        if (barSettingsComponent != nullptr)
        {
            barSettingsComponent->updateLoopIterationCount(barIndex, 0, 0);
        }
    }
    else
    {
        // マーカーが存在しない場合は追加
        int tickPos = getTickPositionForBar(barIndex);
        loopMarkers.push_back(LoopMarker(barIndex, 1, 1, tickPos));
        
        // BarSettingsComponentに初期状態を通知
        if (barSettingsComponent != nullptr)
        {
            barSettingsComponent->updateLoopIterationCount(barIndex, 0, 1);
        }
    }
    
    // ループイベントを再計算
    precalculatedLoopEvents.clear();
    precalculateLoopEvents();
    
    // グリッドのUI更新
    gridContent.repaint();
    
    // BarSettingsComponentがセットされている場合、そのUIも更新
    if (barSettingsComponent != nullptr)
    {
        barSettingsComponent->updateLoopMarkerUI(barIndex);
    }
}

int SequencerGrid::getLoopMarkerCount(int barIndex) const
{
    auto it = std::find_if(loopMarkers.begin(), loopMarkers.end(),
                         [barIndex](const LoopMarker& marker) {
                             return marker.barIndex == barIndex;
                         });

    if (it != loopMarkers.end())
        return it->loopCount;
    
    return 0;  // マーカーが存在しない場合
}

void SequencerGrid::setLoopMarkerCount(int barIndex, int count)
{
    if (count < 0)
        return;

    auto it = std::find_if(loopMarkers.begin(), loopMarkers.end(),
                         [barIndex](const LoopMarker& marker) {
                             return marker.barIndex == barIndex;
                         });

    if (it != loopMarkers.end())
    {
        it->loopCount = count;
        it->initialLoopCount = count; // 初期値も更新
        it->currentIteration = 0; // 反復回数もリセット
        
        // BarSettingsComponentに反復回数を通知
        if (barSettingsComponent != nullptr)
        {
            barSettingsComponent->updateLoopIterationCount(
                barIndex, 
                0,
                count
            );
        }
        
        // ループイベントを再計算
        precalculatedLoopEvents.clear();
        precalculateLoopEvents();
    }
}

bool SequencerGrid::hasLoopMarker(int barIndex) const
{
    return std::any_of(loopMarkers.begin(), loopMarkers.end(),
                      [barIndex](const LoopMarker& marker) {
                          return marker.barIndex == barIndex;
                      });
}

void SequencerGrid::clearAllLoopMarkers()
{
    // すべての小節のループマーカー表示をクリア
    if (barSettingsComponent != nullptr)
    {
        for (const auto& marker : loopMarkers)
        {
            barSettingsComponent->updateLoopIterationCount(marker.barIndex, 0, 0);
            barSettingsComponent->updateLoopMarkerUI(marker.barIndex);
        }
    }
    
    loopMarkers.clear();
    gridContent.repaint();
}

int SequencerGrid::getTickPositionForBar(int barIndex) const
{
    int tickPos = 0;
    for (int i = 0; i < barIndex && i < timeSignatures.size(); ++i)
    {
        tickPos += timeSignatures[i].getTotalTicks();
    }
    return tickPos;
}

void SequencerGrid::precalculateLoopEvents()
{
    if (loopMarkers.empty())
        return;

    // ループマーカーをtick位置でソート
    std::sort(loopMarkers.begin(), loopMarkers.end(), 
             [](const LoopMarker& a, const LoopMarker& b) {
                 return a.tickPosition < b.tickPosition;
             });

    // ループイベントを生成
    for (size_t i = 0; i < loopMarkers.size(); ++i)
    {
        int endTick;
        int targetTick = loopMarkers[i].tickPosition;
        
        // 次のマーカーか曲の終わりまでをループ範囲とする
        if (i < loopMarkers.size() - 1)
            endTick = loopMarkers[i + 1].tickPosition;
        else
            endTick = totalTicks;
        
        // ループイベントを追加
        precalculatedLoopEvents.push_back({
            endTick - 1,  // 終了tickの直前でループ
            targetTick,   // 戻り先のtick
            loopMarkers[i].loopCount  // ループ回数
        });
    }
}

int SequencerGrid::findNextLoopMarkerTick(int currentTick) const
{
    for (const auto& marker : loopMarkers)
    {
        if (marker.tickPosition > currentTick)
            return marker.tickPosition;
    }
    return totalTicks;  // 次のマーカーがない場合は曲の終わり
}

// ノートをtotalTicksの範囲内に調整するメソッド
void SequencerGrid::adjustNotesToTotalTicks()
{
    // 各ノートがtotalTicksの範囲を超えていないかチェック
    for (auto& note : notes)
    {
        if (note.startTick >= totalTicks)
        {
            // 範囲外のノートは削除対象にマーク
            note.isSelected = true;
        }
        else if (note.endTick >= totalTicks)
        {
            // 終了位置が範囲を超える場合は調整
            note.endTick = totalTicks - 1;
        }
    }

    // 範囲外のノートを削除
    notes.erase(
        std::remove_if(notes.begin(), notes.end(), 
                     [this](const Note& note) { return note.isSelected && note.startTick >= totalTicks; }),
        notes.end());
}

// 与えられたtickの左側にある最も近いグリッド線の位置を返す
int SequencerGrid::findLeftGridPosition(int tick) const
{
    if (gridLinePositions.empty())
        return tick;
    
    // tick位置が最初のグリッド線より前の場合
    if (tick <= gridLinePositions.front().tick)
        return gridLinePositions.front().tick;
    
    // 二分探索で位置を検索
    auto it = std::lower_bound(gridLinePositions.begin(), gridLinePositions.end(), tick,
                              [](const GridLinePosition& pos, int tickValue) {
                                  return pos.tick < tickValue;
                              });
    
    // 左側のグリッド線を取得
    if (it != gridLinePositions.begin()) {
        return (it - 1)->tick;
    }
    
    return gridLinePositions.front().tick;
}

// 与えられたtickの右側にある最も近いグリッド線の位置を返す
int SequencerGrid::findRightGridPosition(int tick) const
{
    if (gridLinePositions.empty())
        return tick;
    
    // tick位置が最後のグリッド線より後の場合
    if (tick >= gridLinePositions.back().tick)
        return totalTicks; // 曲の終わりまでを返す
    
    // 二分探索で位置を検索
    auto it = std::lower_bound(gridLinePositions.begin(), gridLinePositions.end(), tick,
                              [](const GridLinePosition& pos, int tickValue) {
                                  return pos.tick < tickValue;
                              });
    
    // ちょうどtickと一致するグリッド線がある場合
    if (it != gridLinePositions.end())
        return it->tick;
    
    return gridLinePositions.back().tick;
}

void SequencerGrid::setPixelsPerTick(float newValue)
{
    // 値の範囲を0.1から5.0に制限
    newValue = juce::jlimit(0.1f, 5.0f, newValue);
    
    if (pixelsPerTick != newValue)
    {
        // スクロール位置を記憶
        juce::Point<int> currentViewPos = viewport.getViewPosition();
        float centreTick = xToTick(currentViewPos.x + viewport.getWidth() / 2);
        
        // pixelsPerTickを更新
        pixelsPerTick = newValue;
        
        // グリッドサイズ更新
        updateGridSize();
        
        // グリッド描画更新
        gridContent.repaint();
        
        // スクロール位置を中心基準で再計算
        int newX = tickToX(centreTick) - viewport.getWidth() / 2;
        viewport.setViewPosition(newX, currentViewPos.y);
        
        // BarSettingsComponentのサイズも更新
        if (barSettingsComponent != nullptr)
        {
            barSettingsComponent->syncViewportPosition(newX, currentViewPos.y);
        }
    }
}

void SequencerGrid::setBasePitch(int barIndex, int basePitch)
{
    if (barIndex >= 0 && barIndex < numBars)
    {
        timeSignatures[barIndex].basePitch = basePitch;
        gridContent.repaint();
    }
}

int SequencerGrid::getBasePitch(int barIndex) const
{
    if (barIndex >= 0 && barIndex < numBars)
        return timeSignatures[barIndex].basePitch;
    return 0; // Default to C
}
