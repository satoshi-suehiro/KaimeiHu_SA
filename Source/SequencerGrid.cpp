#include "SequencerGrid.h"
#include "MainComponent.h"
#include "KeyConfig.h"
#include "GridVisualConfig.h"
#include "BarSettingsComponent.h"
#include "PitchUtils.h"
#include "KaimeiUtils.h"
#include "ChannelSettingsComponent.h"

SequencerGrid::SequencerGrid(int bars)
    : numBars(bars),
      gridContent(notes, currentPlayTick, isPlaying, barProperties,
                 gridLinePositions, useCustomPlayPosition, customPlayTick,
                 precalculatedBarEvents, currentBarIndex,
                 displayPlayTick, loopMarkers, currentPreview, pixelsPerTick, testStartTick)
{
    // GridContentに所有者を設定
    gridContent.setOwnerGrid(this);
    
    // デフォルトの拍子を4/4拍子、4小節に設定
    barProperties.resize(bars, BarProperties());
    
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
    // 現在のポップアップをクリーンアップ
    closeCurrentKaimeiSelector();
    
    stopTimer();
}

void SequencerGrid::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_R),
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_G),
        static_cast<juce::uint8>(GridVisualConfig::BACKGROUND_COLOR_B)
    ));
}

void SequencerGrid::resized()
{
    viewport.setBounds(getLocalBounds());
}

void SequencerGrid::mouseDown(const juce::MouseEvent& event)
{
    // qキーが押されている場合はテスト演奏を開始（ロック状態でも許可）
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_TEST_PLAY))
    {
        startTestPlayAtPosition(event.x, event.y);
        return;
    }

    grabKeyboardFocus();
    auto pos = event.getEventRelativeTo(&gridContent).getPosition();
    int rawTick = xToTick(pos.x);
    int rawNote = yToNote(pos.y);

    // 左側のグリッド位置を取得
    int leftGridTick = findLeftGridPosition(rawTick);
    
    // テスト用スタート位置設定キーが押されている場合（ロック状態でも許可）
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_TEST_START))
    {
        if (leftGridTick >= 0 && leftGridTick < totalTicks)
        {
            // クリックした位置の最も右側の小節線を取得
            int barIndex = getBarFromTick(leftGridTick, barProperties);
            int barStartTick = getTickPositionForBar(barIndex);

            // 小節の始端をテスト用スタート位置として設定
            setTestStartPosition(barStartTick);
            gridContent.repaint();
            return;
        }
    }

    // ロック状態の場合、以下の編集操作は制限される
    if (isEditingLocked())
    {
        return;
    }
    
    // 再生位置設定キーが押されている場合
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_PLAYHEAD))
    {
        if (leftGridTick >= 0 && leftGridTick < totalTicks)
        {
            // 小節開始位置でドラッグ
            int bar = getBarFromTick(leftGridTick, barProperties);
            toggleLoopMarker(bar);
            gridContent.repaint();
            return;
        }
    }

    // ノート作成時は常に左側のグリッドを使用
    dragStartTick = leftGridTick;
    
    dragStartNote = rawNote;
    editingNotePitch = rawNote; // 編集中のノートを記録

    // 階名切り替えキーが押されている場合
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_TOGGLE_KAIMEI))
    {
        if (dragStartTick >= 0 && dragStartTick < totalTicks &&
            dragStartNote >= 0 && dragStartNote < TOTAL_NOTES)
        {
            // クリックした位置のノートの階名を切り替え
            toggleNoteKaimeiAtPosition(rawTick, rawNote);
            return;
        }
    }

    // 第二階名選択キーが押されている場合
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SELECT_ALTERNATIVE_KAIMEI))
    {
        if (dragStartTick >= 0 && dragStartTick < totalTicks &&
            dragStartNote >= 0 && dragStartNote < TOTAL_NOTES)
        {
            // 第二階名選択UIを表示
            showAlternativeKaimeiSelector(rawTick, rawNote);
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
                // 編集可能なチャンネルのノートのみ選択可能
                if (isNoteEditable(note))
                {
                    clickedNoteIndex = static_cast<int>(i);
                    break;
                }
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
        }
        else // ノートが検出されなかった場合はプレビュー開始
        {
            // 右側のグリッド位置を取得
            int nextGridPos = findRightGridPosition(dragStartTick + 1);
            
            // プレビューを設定
            currentPreview.pitch = dragStartNote;
            currentPreview.startTick = dragStartTick;
            currentPreview.endTick = nextGridPos;
            currentPreview.isActive = true;
            currentPreview.channel = getCurrentChannel(); // チャンネル情報を追加
        }

        gridContent.repaint();
    }
}

void SequencerGrid::mouseDrag(const juce::MouseEvent& event)
{
    // ロック状態の場合は編集操作を制限
    if (isEditingLocked())
    {
        return;
    }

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
                    last = totalTicks;
                
                currentPreview.startTick = first;
                currentPreview.endTick = last;
            }
            gridContent.repaint();
        }
    }
}

void SequencerGrid::mouseUp(const juce::MouseEvent& event)
{
    // テスト演奏が有効な場合は停止（ロック状態でも許可）
    if (currentTestNote.isActive)
    {
        stopTestPlay();
        return;
    }

    // ロック状態の場合は編集操作を制限
    if (isEditingLocked())
    {
        return;
    }

    // ノート削除の処理
    if (isDragging && isDeleteOperation && clickedNoteIndex >= 0 && !isSelectionDrag)
    {
        // ドラッグしていないまたは小さなドラッグの場合のみ削除を実行
        if (!isDragMoved || (abs(dragEndTick - dragStartTick) < 10 && dragEndNote == dragStartNote))
        {
            if (clickedNoteIndex >= 0 && clickedNoteIndex < notes.size()) {
                // 再生中の場合は削除されたノートのイベントも削除
                if (isPlaying) {
                    removeNoteFromPrecalculatedEvents(notes[clickedNoteIndex]);
                }
                notes.erase(notes.begin() + clickedNoteIndex);
            }
        }
    }
    // ノート作成の処理
    else if (isDragging && currentPreview.isActive && !isSelectionDrag && !isDeleteOperation)
    {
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
            Note newNote(currentPreview.pitch, currentPreview.startTick, currentPreview.endTick, false, getCurrentChannel());
            notes.emplace_back(newNote);
            
            // 再生中の場合は新規ノートのイベントを追加
            if (isPlaying) {
                addNoteToPrecalculatedEvents(newNote);
            }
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

void SequencerGrid::createOrUpdateNote(int pitch, int startTick, int endTick, 
                                      bool isSelected, 
                                      bool useSecondaryKaimei, 
                                      const juce::String& alternativeKaimei)
{
    // 開始と終了を正規化
    int first = std::min(startTick, endTick);
    int last = std::max(startTick, endTick);
    
    // 範囲チェック
    if (first < 0) first = 0;
    if (last >= totalTicks) last = totalTicks;

    std::vector<Note> removedNotesWhilePlaying; // 削除されるノートを記録

    // 重複するノートを削除または分割
    for (size_t i = 0; i < notes.size(); /* インクリメントは中で行う */)
    {
        auto& note = notes[i];
        // チャンネルとピッチの両方が一致する場合のみ編集可能
        if (note.pitch == pitch && note.channel == getCurrentChannel())
        {
            // 完全に包含されるノートを削除
            if (first <= note.startTick && last >= note.endTick)
            {
                if (isPlaying) {
                    removedNotesWhilePlaying.push_back(note);
                }
                notes.erase(notes.begin() + i);
                continue;
            }
            // 新しいノートが既存ノートに完全に含まれる場合（真ん中をくり抜き）
            else if (first > note.startTick && last < note.endTick)
            {
                // 元のノートを2つに分割
                Note leftNote = note;
                leftNote.endTick = first;
                
                Note rightNote = note;
                rightNote.startTick = last;
                
                if (isPlaying) {
                    // 元のノートのイベントを削除
                    removeNoteFromPrecalculatedEvents(note);
                    // 分割されたノートのイベントを追加
                    addNoteToPrecalculatedEvents(leftNote);
                    addNoteToPrecalculatedEvents(rightNote);
                }
                
                // 元のノートを削除
                notes.erase(notes.begin() + i);
                
                // 分割されたノートを追加
                notes.emplace_back(leftNote);
                notes.emplace_back(rightNote);
                continue;
            }
            // 左側の重複
            else if (first <= note.startTick && last >= note.startTick && last < note.endTick)
            {
                if (isPlaying) {
                    Note oldNote = note;
                    note.startTick = last;
                    updatePrecalculatedEventsForNote(oldNote, note);
                } else {
                    note.startTick = last;
                }
                ++i;
                continue;
            }
            // 右側の重複
            else if (first > note.startTick && first <= note.endTick && last >= note.endTick)
            {
                if (isPlaying) {
                    Note oldNote = note;
                    note.endTick = first;
                    updatePrecalculatedEventsForNote(oldNote, note);
                } else {
                    note.endTick = first;
                }
                ++i;
                continue;
            }
        }
        ++i;
    }

    // 削除されたノートのイベントを削除
    if (isPlaying) {
        for (const auto& removedNote : removedNotesWhilePlaying) {
            removeNoteFromPrecalculatedEvents(removedNote);
        }
    }

    // 新しいノートを追加
    Note newNote(pitch, first, last, isSelected, getCurrentChannel());
    newNote.useSecondaryKaimei = useSecondaryKaimei;
    newNote.alternativeKaimei = alternativeKaimei;
    notes.emplace_back(newNote);
    
    // 再生中の場合は新規ノートのイベントを追加
    if (isPlaying) {
        addNoteToPrecalculatedEvents(newNote);
    }
}

void SequencerGrid::createContinuousNotes(int pitch, int startTick, int endTick)
{
    // 開始と終了を正規化
    int first = std::min(startTick, endTick);
    int last = std::max(startTick, endTick);
    
    // 範囲チェック
    if (first < 0) first = 0;
    if (last >= totalTicks) last = totalTicks;

    std::vector<Note> removedNotesWhilePlaying; // 削除されるノートを記録

    // 重複するノートを削除または分割
    for (size_t i = 0; i < notes.size(); /* インクリメントは中で行う */)
    {
        auto& note = notes[i];
        // チャンネルとピッチの両方が一致する場合のみ編集可能
        if (note.pitch == pitch && note.channel == getCurrentChannel())
        {
            // 完全に包含されるノートを削除
            if (first <= note.startTick && last >= note.endTick)
            {
                if (isPlaying) {
                    removedNotesWhilePlaying.push_back(note);
                }
                notes.erase(notes.begin() + i);
                continue;
            }
            // 左側の重複
            else if (first <= note.startTick && last >= note.startTick && last < note.endTick)
            {
                if (isPlaying) {
                    Note oldNote = note;
                    note.startTick = last;
                    updatePrecalculatedEventsForNote(oldNote, note);
                } else {
                    note.startTick = last;
                }
                ++i;
                continue;
            }
            // 右側の重複
            else if (first > note.startTick && first <= note.endTick && last >= note.endTick)
            {
                if (isPlaying) {
                    Note oldNote = note;
                    note.endTick = first;
                    updatePrecalculatedEventsForNote(oldNote, note);
                } else {
                    note.endTick = first;
                }
                ++i;
                continue;
            }
        }
        ++i;
    }

    // 削除されたノートのイベントを削除
    if (isPlaying) {
        for (const auto& removedNote : removedNotesWhilePlaying) {
            removeNoteFromPrecalculatedEvents(removedNote);
        }
    }

    // 範囲内の各グリッド位置にノートを配置
    int currentTick = first;
    while (currentTick <= last)
    {
        // 現在のグリッド位置から次のグリッド位置を取得
        int nextGridPos = findRightGridPosition(currentTick + 1);
        
        // 連続するノートを作成
        Note newNote(pitch, currentTick, nextGridPos, false, getCurrentChannel());
        notes.emplace_back(newNote);
        
        // 再生中の場合は新規ノートのイベントを追加
        if (isPlaying) {
            addNoteToPrecalculatedEvents(newNote);
        }
        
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

    // 選択範囲と重なるノートを選択（編集可能なチャンネルのノートのみ）
    for (auto& note : notes)
    {
        if (isNoteEditable(note) && note.pitch >= minNote && note.pitch <= maxNote)
        {
            // ノートの終了位置が選択範囲の開始位置と同じ場合は重なりとみなさない
            bool isOverlapping = (note.startTick < maxTick && note.endTick > minTick);
            if (isOverlapping)
            {
                note.isSelected = true;
            }
        }
    }
}

void SequencerGrid::clearSelectedNotes()
{
    // 再生中の場合は削除されるノートのイベントを削除
    if (isPlaying) {
        for (const auto& note : notes) {
            if (note.isSelected) {
                removeNoteFromPrecalculatedEvents(note);
            }
        }
    }
    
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
    
    for (int bar = 0; bar < barProperties.size(); ++bar)
    {
        const auto& barProperty = barProperties[bar];
        int barTicks = barProperty.getTotalTicks();
        int ticksPerBeat = barProperty.getTicksPerBeat();
        float ticksPerSubdivision = barProperty.getTicksPerSubdivision();
        
        // 小節の開始位置を追加（小節線）
        gridLinePositions.push_back(GridLinePosition(currentTick, GridLineType::Bar));
        
        // 拍線と分割線を1つのループで追加
        for (int beat = 0; beat < barProperty.numerator; ++beat)
        {
            int beatStartTick = currentTick + (beat * ticksPerBeat);
            
            // 最初の拍以外は拍線を追加
            if (beat > 0) {
                gridLinePositions.push_back(GridLinePosition(beatStartTick, GridLineType::Beat));
            }
            
            // 各拍内の分割線を追加
            for (int subdiv = 1; subdiv < barProperty.subdivisions; ++subdiv)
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
    
}

void SequencerGrid::setTempo(double newTempo)
{
    tempo = newTempo;
    
    // msPerTickも即座に再計算
    double msPerBeat = 60000.0 / tempo;  // 1拍あたりの時間（ミリ秒）
    msPerTick = msPerBeat / 480.0;       // 1tickあたりの時間（480 ticksが1拍）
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
    for (int bar = 0; bar < barProperties.size(); ++bar)
    {
        int barTicks = barProperties[bar].getTotalTicks();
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
        precalculatedEvents.push_back(PrecalculatedNoteEvent{
            note.startTick,
            note.pitch,
            note.getDuration(),
            true,
            note.channel
        });

        // ノートオフイベントを追加（終了位置の次のtick）
        int endTick = note.endTick;
        if (endTick >= totalTicks)
            endTick = totalTicks;
        precalculatedEvents.push_back(PrecalculatedNoteEvent{
            endTick, // 終了位置で発生
            note.pitch,
            0,
            false,
            note.channel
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
    
    // 1tickあたりの時間を計算（テスト用スタート位置の計算で使用するため先に計算）
    double msPerBeat = 60000.0 / tempo;  // 1拍あたりの時間（ミリ秒）
    msPerTick = msPerBeat / 480.0;       // 1tickあたりの時間（480 ticksが1拍）
    
    // 開始位置の設定（テスト用スタート位置が設定されている場合はそこから開始）
    if (hasTestStartPosition())
    {
        currentPlayTick = testStartTick;
        accumulatedTimeMs = testStartTick * msPerTick;
        currentBarIndex = getBarFromTick(testStartTick, barProperties);
    }
    else
    {
        currentPlayTick = 0;
        accumulatedTimeMs = 0.0;
        currentBarIndex = 0;
    }
    
    isPlaying = true;
    
    // イベントを事前計算
    precalculatedEvents.clear();
    precalculatedBarEvents.clear();
    precalculatedLoopEvents.clear();
    
    // 1ループあたりの総tick数を計算
    allTicksPerLoop = getTotalTicks();

    // 小節変更イベントを計算
    int currentTick = 0;
    for (int bar = 0; bar < barProperties.size(); ++bar)
    {
        int barTicks = barProperties[bar].getTotalTicks();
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
        // testStartTickが設定されている場合の特別な処理
        if (hasTestStartPosition())
        {
            // testStartTickより前に開始して、testStartTickで終了するノートは除外
            if (note.startTick < testStartTick && note.endTick <= testStartTick)
            {
                continue; // このノートは処理しない
            }
            
            // testStartTickより前に開始して、testStartTickより後に終了するノートの場合
            if (note.startTick < testStartTick && note.endTick > testStartTick)
            {
                // ノートオンイベントはtestStartTickで作成（継続中のノートとして扱う）
                precalculatedEvents.push_back(PrecalculatedNoteEvent{
                    testStartTick,
                    note.pitch,
                    note.endTick - testStartTick, // 残りの長さ（+1を削除）
                    true,
                    note.channel
                });

                // ノートオフイベントを追加（終了位置の次のtick）
                int endTick = note.endTick;
                if (endTick >= totalTicks)
                    endTick = totalTicks;
                precalculatedEvents.push_back(PrecalculatedNoteEvent{
                    endTick, // 終了位置で発生
                    note.pitch,
                    0,
                    false,
                    note.channel
                });
                continue;
            }
        }
        
        // 通常の処理（testStartTickが設定されていない場合、またはtestStartTick以降に開始するノート）
        // ノートオンイベントを追加
        precalculatedEvents.push_back(PrecalculatedNoteEvent{
            note.startTick,
            note.pitch,
            note.getDuration(),
            true,
            note.channel
        });

        // ノートオフイベントを追加（終了位置の次のtick）
        int endTick = note.endTick;
        if (endTick >= totalTicks)
            endTick = totalTicks;
        precalculatedEvents.push_back(PrecalculatedNoteEvent{
            endTick, // 終了位置で発生
            note.pitch,
            0,
            false,
            note.channel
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
    
    // タイマーを開始（1ミリ秒間隔で統一）
    startTimer(1);
    
    // 時間計測開始
    lastTimeMs = juce::Time::getMillisecondCounterHiRes();
    
    // ログファイルに詳細を出力
    // outputPlaybackLogToFile();
}

void SequencerGrid::stopPlayback()
{
    isPlaying = false;
    stopTimer();
    
    // 再生停止時に全てのアクティブなノートをオフにする
    for (const auto& noteEntry : activeNotes)
    {
        if (onNoteEvent)
        {
            const auto& noteKey = noteEntry.first;  // (pitch, channel)
            
            NoteEvent noteOff = {
                noteKey.first,   // ピッチ
                totalTicks - 1,
                0,
                false,
                noteKey.second   // チャンネル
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
            barProperties.resize(newNumBars);
            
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
            barProperties.resize(newNumBars, BarProperties());
        }
        
        totalTicks = getTotalTicks();

        // ノートの範囲を調整
        adjustNotesToTotalTicks();

        // グリッド線の位置を再計算
        calculateGridLinePositions();

        updateGridSize();
        
        // 小節変更イベントを計算
        precalculatedBarEvents.clear();
        int currentTick = 0;
        for (int bar = 0; bar < barProperties.size(); ++bar)
        {
            int barTicks = barProperties[bar].getTotalTicks();
            precalculatedBarEvents.push_back({
                currentTick,
                bar,
                currentTick,
                barTicks
            });
            currentTick += barTicks;
        }
    }
}

void SequencerGrid::updateGridSize()
{
    // グリッドの幅を計算（小節ごとの異なる拍子を考慮）
    int totalWidth = 0;
    
    // 各小節のピクセル幅を計算して合計
    for (int bar = 0; bar < barProperties.size(); ++bar) {
        int barTicks = barProperties[bar].getTotalTicks();
        int barWidth = static_cast<int>(barTicks * pixelsPerTick + 0.5f);
        totalWidth += barWidth;
    }
    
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
            currentBarIndex = 0;
            
            // アクティブなノートをクリア
            for (const auto& note : activeNotes)
            {
                if (onNoteEvent)
                {
                    const auto& noteKey = note.first;  // (pitch, channel)
                    
                    NoteEvent noteOff = {
                        noteKey.first,   // ピッチ
                        totalTicks - 1,
                        0,
                        false,
                        noteKey.second   // チャンネル
                    };
                    onNoteEvent(noteOff);
                }
            }
            activeNotes.clear();
            
            // 全ノートイベントを再計算
            precalculateEvents();
            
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
        }
        else
        {
            // 全体自動リスタートが無効の場合は再生を停止
            stopPlayback();
            return;
        }
    }

    if (currentBarIndex >= 0 && currentBarIndex < precalculatedBarEvents.size())
    {
        const auto& currentBarEvent = precalculatedBarEvents[currentBarIndex];
        int currentBarEndTick = currentBarEvent.tick + currentBarEvent.barTicks;
        
        // 現在の小節を超えた場合
        if (currentPlayTick >= currentBarEndTick)
        {
            // 次の小節に進む（通常の場合）
            if (currentBarIndex + 1 < precalculatedBarEvents.size())
            {
                currentBarIndex += 1;
                gridContent.repaint();
            }
        }
    }

    // 現在のtickまでのイベントを処理
    while (currentEventIndex < precalculatedEvents.size() && 
           precalculatedEvents[currentEventIndex].tick <= currentPlayTick)
    {
        // 同じtickにある全てのノートオフイベントを先に処理
        int currentTick = precalculatedEvents[currentEventIndex].tick;
        
        // 1. まず同じtickのノートオフイベントを処理
        int tempIndex = currentEventIndex;
        while (tempIndex < precalculatedEvents.size() && 
               precalculatedEvents[tempIndex].tick == currentTick)
        {
            const auto& event = precalculatedEvents[tempIndex];
            if (!event.isOn && onNoteEvent)
            {
                NoteEvent noteEvent = {
                    event.note,
                    event.tick,
                    event.duration,
                    event.isOn,
                    event.channel  // 保存されたチャンネル情報を使用
                };
                onNoteEvent(noteEvent);
                activeNotes.erase({event.note, event.channel});  // ピッチとチャンネルの組み合わせで削除
            }
            ++tempIndex;
        }
        
        // 2. 次に同じtickのノートオンイベントを処理
        tempIndex = currentEventIndex;
        while (tempIndex < precalculatedEvents.size() && 
               precalculatedEvents[tempIndex].tick == currentTick)
        {
            const auto& event = precalculatedEvents[tempIndex];
            if (event.isOn && onNoteEvent)
            {
                NoteEvent noteEvent = {
                    event.note,
                    event.tick,
                    event.duration,
                    event.isOn,
                    event.channel  // チャンネル情報を追加
                };
                onNoteEvent(noteEvent);
                activeNotes[{event.note, event.channel}] = ActiveNote(event.tick, event.tick + event.duration, event.channel);
            }
            ++tempIndex;
        }
        
        // 次のtickのイベントに進む
        while (currentEventIndex < precalculatedEvents.size() && 
               precalculatedEvents[currentEventIndex].tick == currentTick)
        {
            ++currentEventIndex;
        }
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
                currentBarIndex = loopEvent.barIndex;
                
                // ノートイベントのインデックスを更新
                currentEventIndex = 0;
                while (currentEventIndex < precalculatedEvents.size() && 
                      precalculatedEvents[currentEventIndex].tick < currentPlayTick)
                {
                    currentEventIndex++;
                }
                
                // アクティブなノートをクリア
                for (const auto& noteEntry : activeNotes)
                {
                    if (onNoteEvent)
                    {
                        const auto& noteKey = noteEntry.first;  // (pitch, channel)
                        
                        NoteEvent noteOff = {
                            noteKey.first,   // ピッチ
                            loopEvent.tick,
                            0,
                            false,
                            noteKey.second   // チャンネル
                        };
                        onNoteEvent(noteOff);
                    }
                }
                activeNotes.clear();
                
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
    for (int bar = 0; bar < barProperties.size(); ++bar) {
        int barTicks = barProperties[bar].getTotalTicks();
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

bool SequencerGrid::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent)
{
    // ロック状態でも許可されるキー操作
    if (key.isKeyCode(KeyConfig::KEY_PLAYBACK_TOGGLE))
    {
        if (isPlaying)
            stopPlayback();
        else
            startPlayback();
        return true;
    }
    else if (key.getTextCharacter() == KeyConfig::KEY_CLEAR_TEST_START)
    {
        // rキーが押された場合はテスト用スタート位置をクリア
        clearTestStartPosition();
        gridContent.repaint();
        return true;
    }
    
    // ロック状態の場合、以下の操作は制限される
    if (isEditingLocked())
    {
        return false; // 編集操作を拒否
    }
    
    // コピー・ペースト機能（Ctrl+C, Ctrl+V）
    if (key.getModifiers().isCtrlDown())
    {
        // デバッグ用：押されたキーの文字を確認
        char pressedChar = key.getTextCharacter();

        if (key.getKeyCode() == KeyConfig::KEY_COPY)
        {
            copySelectedNotes();
            return true;
        }
        else if (key.getKeyCode() == KeyConfig::KEY_PASTE)
        {
            pasteNotes();
            return true;
        }
    }
    
    // ロック状態でない場合のみ、編集操作を許可
    if (key.isKeyCode(KeyConfig::KEY_DELETE_NOTES))
    {
        clearSelectedNotes();
        return true;
    }
    else if (key.isKeyCode(KeyConfig::KEY_MOVE_UP))
    {
        moveSelectedNotesUp();
        return true;
    }
    else if (key.isKeyCode(KeyConfig::KEY_MOVE_DOWN))
    {
        moveSelectedNotesDown();
        return true;
    }
    else if (key.isKeyCode(KeyConfig::KEY_MOVE_LEFT))
    {
        moveSelectedNotesLeft();
        return true;
    }
    else if (key.isKeyCode(KeyConfig::KEY_MOVE_RIGHT))
    {
        moveSelectedNotesRight();
        return true;
    }
    else if (key.getTextCharacter() == KeyConfig::KEY_SET_MELODY)
    {
        // Gキーが押された場合は選択されたノートのメロディ状態を切り替え
        toggleSelectedNotesMelody();
        return true;
    }
    
    return false;
}

bool SequencerGrid::keyStateChanged(bool isKeyDown, juce::Component* originatingComponent)
{
    // qキーが離された場合はテスト演奏を停止
    if (!isKeyDown && currentTestNote.isActive)
    {
        if (!juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_TEST_PLAY))
        {
            stopTestPlay();
        }
    }
    return false;
}

BarProperties SequencerGrid::getBarProperties(int barIndex) const
{
    if (barIndex >= 0 && barIndex < numBars)
        return barProperties[barIndex];
    return BarProperties();  // デフォルトの拍子を返す
}

int SequencerGrid::getTotalTicks() const
{
    int total = 0;
    for (const auto& barProperty : barProperties)
    {
        total += barProperty.getTotalTicks();
    }
    return total;
}

int SequencerGrid::getBarFromTick(int tick, const std::vector<BarProperties>& barProperties)
{
    int currentTick = 0;
    for (int bar = 0; bar < barProperties.size(); ++bar)
    {
        int barTicks = barProperties[bar].getTotalTicks();
        if (tick < currentTick + barTicks)
            return bar;
        currentTick += barTicks;
    }
    return barProperties.size() - 1;
}

int SequencerGrid::getTickInBar(int tick) const
{
    int currentTick = 0;
    for (int bar = 0; bar < numBars; ++bar)
    {
        int barTicks = barProperties[bar].getTotalTicks();
        if (tick < currentTick + barTicks)
            return tick - currentTick;
        currentTick += barTicks;
    }
    return 0;
}

int SequencerGrid::tickToX(int tick) const
{
    // tickからX座標への単純な変換（四捨五入による一貫性のある変換）
    return static_cast<int>(tick * pixelsPerTick + 0.5f);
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
    for (int barIndex = 0; barIndex < barProperties.size(); ++barIndex)
    {
        // 小節の範囲を計算
        int barTicks = barProperties[barIndex].getTotalTicks();
        int barStartX = static_cast<int>(currentBarStartTick * pixelsPerTick + 0.5f);
        int barWidth = static_cast<int>(barTicks * pixelsPerTick + 0.5f);
        
        // 基準ピッチを取得
        int basePitch = barProperties[barIndex].basePitch;
        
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
            for (int b = 0; b < barProperties.size(); ++b) {
                int nextBarStartTick = barStartTick + barProperties[b].getTotalTicks();
                // 許容誤差を持って比較（浮動小数点の丸め誤差対策）
                const float epsilon = 0.5f;
                if (std::abs(tickPos - barStartTick) < epsilon) {
                    barIndex = b;
                    break;
                }
                barStartTick = nextBarStartTick;
            }
            
            // 有効な小節インデックスが見つかった場合のみループマーカーを処理
            if (barIndex >= 0 && barIndex < barProperties.size())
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
    // まず選択チャンネル以外のノートを描画
    int selectedChannel = ownerGrid->getCurrentChannel();
    
    for (const auto& note : notes)
    {
        if (note.channel == selectedChannel) continue; // 選択チャンネルは後で描画
        
        // ノートの位置と大きさを計算
        int noteStartX = static_cast<int>(note.startTick * pixelsPerTick + 0.5f);
        int noteDurationPx = static_cast<int>((note.endTick - note.startTick) * pixelsPerTick + 0.5f);
        
        // ノートの描画範囲を調整
        int rectPadding = 1;
        juce::Rectangle<int> noteRect(
            noteStartX + rectPadding,
            (TOTAL_NOTES - 1 - note.pitch) * GRID_CELL_SIZE + rectPadding,
            noteDurationPx - (rectPadding * 2),
            GRID_CELL_SIZE - (rectPadding * 2)
        );

        // チャンネルの色を取得
        jassert(ownerGrid != nullptr); // 所有者は必ず存在する
        juce::Colour noteColor = ownerGrid->getChannelColour(note.channel);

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
        
        // メロディノートの場合は黒い枠線を描画
        if (note.isMelody)
        {
            g.setColour(juce::Colours::black);
            g.drawRect(noteRect, 2.0f);
        }
    }
    
    // 次に選択チャンネルのノートを描画（最前面）
    for (const auto& note : notes)
    {
        if (note.channel != selectedChannel) continue; // 選択チャンネルのみ描画
        
        // ノートの位置と大きさを計算
        int noteStartX = static_cast<int>(note.startTick * pixelsPerTick + 0.5f);
        int noteDurationPx = static_cast<int>((note.endTick - note.startTick) * pixelsPerTick + 0.5f);
        
        // ノートの描画範囲を調整
        int rectPadding = 1;
        juce::Rectangle<int> noteRect(
            noteStartX + rectPadding,
            (TOTAL_NOTES - 1 - note.pitch) * GRID_CELL_SIZE + rectPadding,
            noteDurationPx - (rectPadding * 2),
            GRID_CELL_SIZE - (rectPadding * 2)
        );

        // チャンネルの色を取得
        jassert(ownerGrid != nullptr); // 所有者は必ず存在する
        juce::Colour noteColor = ownerGrid->getChannelColour(note.channel);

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
        
        // メロディノートの場合は黒い枠線を描画
        if (note.isMelody)
        {
            g.setColour(juce::Colours::black);
            g.drawRect(noteRect, 2.0f);
        }
    }
    
    // 階名表示
    for (const auto& note : notes)
    {
        // ノートの位置と大きさを計算
        int noteStartX = static_cast<int>(note.startTick * pixelsPerTick + 0.5f);
        int noteDurationPx = static_cast<int>((note.endTick - note.startTick) * pixelsPerTick + 0.5f);
        
        // ノートの描画範囲を調整
        int rectPadding = 1;
        juce::Rectangle<int> noteRect(
            noteStartX + rectPadding,
            (TOTAL_NOTES - 1 - note.pitch) * GRID_CELL_SIZE + rectPadding,
            noteDurationPx - (rectPadding * 2),
            GRID_CELL_SIZE - (rectPadding * 2)
        );

        // そのノートが属する小節のbasePitchを取得
        int barIndex = ownerGrid->getBarFromTick(note.startTick, barProperties);
        if (barIndex >= 0 && barIndex < barProperties.size())
        {
            int basePitch = barProperties[barIndex].basePitch;
            
            // ノートのgetKaimeiメソッドを使用して階名を取得（第二階名も含む）
            juce::String kaimei = note.getKaimei(basePitch);
            
            // ノートのサイズに応じて階名を表示するかどうかを判定
            if (noteRect.getWidth() > 0 && noteRect.getHeight() > 0)
            {
                // 階名を表示
                g.setColour(juce::Colours::black);
                
                // ノートのサイズに応じてフォントサイズを調整
                float maxFontSize = 20.0f;
                float minFontSize = 10.0f;
                
                // ノートの高さに基づいてフォントサイズを決定（高さの70%程度）
                float heightBasedFontSize = noteRect.getHeight() * 0.95f;
                
                // 階名の文字列の幅を考慮してフォントサイズを調整
                juce::Font testFont(maxFontSize);
                float textWidth = testFont.getStringWidthFloat(kaimei);
                float widthBasedFontSize = (noteRect.getWidth() * 0.95f) * maxFontSize / textWidth;
                
                // 最終的なフォントサイズを決定（高さと幅の制約、最小・最大値を考慮）
                float fontSize = juce::jmin(maxFontSize, 
                                          juce::jmin(heightBasedFontSize, widthBasedFontSize));
                fontSize = juce::jmax(minFontSize, fontSize);
                
                // フォントサイズが最小値より小さい場合は描画しない
                if (fontSize >= minFontSize)
                {
                    // イタリック体のフォントを設定
                    g.setFont(juce::Font(fontSize, juce::Font::italic));
                    
                    // ノートの範囲内に階名を描画（ノートからはみ出さない）
                    g.drawText(kaimei, noteRect, juce::Justification::centred, true);
                }
            }
        }
    }
    
    // プレビューの描画
    if (currentPreview.isActive)
    {
        // プレビューノートの位置と大きさを計算
        int noteStartX = static_cast<int>(currentPreview.startTick * pixelsPerTick + 0.5f);
        int noteDurationPx = static_cast<int>((currentPreview.endTick - currentPreview.startTick) * pixelsPerTick + 0.5f);
        
        // プレビューノートの描画範囲を調整
        int rectPadding = 1;
        juce::Rectangle<int> noteRect(
            noteStartX + rectPadding,
            (TOTAL_NOTES - 1 - currentPreview.pitch) * GRID_CELL_SIZE + rectPadding,
            noteDurationPx - (rectPadding * 2),
            GRID_CELL_SIZE - (rectPadding * 2)
        );

        // チャンネルの色を取得
        jassert(ownerGrid != nullptr); // 所有者は必ず存在する
        juce::Colour previewColor = ownerGrid->getChannelColour(currentPreview.channel).withAlpha(0.7f);
        
        g.setColour(previewColor);
        g.fillRect(noteRect);
        
        // 枠線を描画
        g.setColour(previewColor.darker(0.3f));
        g.drawRect(noteRect, 1.5f);
    }

    // 再生位置の表示（現在の小節の背景）
    if (isPlaying && !precalculatedBarEvents.empty())
    {
        // 現在の小節のイベントを探して表示
        int displayBarIndex = currentBarIndex;
        if (displayBarIndex >= 0 && displayBarIndex < barProperties.size())
        {
            // 現在の小節の開始位置と長さを計算
            int barStartTick = 0;
            for (int i = 0; i < displayBarIndex; ++i) {
                barStartTick += barProperties[i].getTotalTicks();
            }
            int barTicks = barProperties[displayBarIndex].getTotalTicks();
            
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
    
    // テスト用スタート位置を青線で表示
    if (testStartTick >= 0)
    {
        int testStartX = static_cast<int>(testStartTick * pixelsPerTick + 0.5f);
        g.setColour(juce::Colours::blue);
        g.drawLine(testStartX, 0, testStartX, TOTAL_NOTES * GRID_CELL_SIZE, 3.0f);
    }

    // ロック状態の表示
    if (ownerGrid != nullptr && ownerGrid->isEditingLocked())
    {
        // 全体に半透明の赤いオーバーレイを表示（さらに薄く）
        g.setColour(juce::Colours::red.withAlpha(0.03f));
        g.fillRect(getLocalBounds());
    }
}

void SequencerGrid::setBarProperties(int barIndex, const BarProperties& barProperty)
{
    if (barIndex >= 0 && barIndex < numBars)
    {
        // 現在のbasePitchを保存
        int oldBasePitch = barProperties[barIndex].basePitch;
        
        barProperties[barIndex] = barProperty;
        totalTicks = getTotalTicks();
        
        // basePitch変更時の階名リセットを削除（階名設定は保持される）
        // if (oldBasePitch != barProperty.basePitch)
        // {
        //     updateNotesKaimeiForBar(barIndex);
        // }
        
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
    for (int i = 0; i < barIndex && i < barProperties.size(); ++i)
    {
        tickPos += barProperties[i].getTotalTicks();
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
        
        // ジャンプ先のtickに対応するbarIndexを計算
        int targetBarIndex = 0;
        int cumTick = 0;
        for (int bar = 0; bar < barProperties.size(); ++bar)
        {
            int barTicks = barProperties[bar].getTotalTicks();
            if (targetTick < cumTick + barTicks)
            {
                targetBarIndex = bar;
                break;
            }
            cumTick += barTicks;
        }
        
        // ループイベントを追加
        precalculatedLoopEvents.push_back({
            endTick - 1,  // 終了tickの直前でループ
            targetTick,   // 戻り先のtick
            loopMarkers[i].loopCount,  // ループ回数
            targetBarIndex  // ジャンプ先の小節インデックス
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
        return 0;
    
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
        return totalTicks;
    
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
        // 現在のbasePitchを保存
        int oldBasePitch = barProperties[barIndex].basePitch;
        
        barProperties[barIndex].basePitch = basePitch;
        
        // basePitch変更時の階名リセットを削除（階名設定は保持される）
        // if (oldBasePitch != basePitch)
        // {
        //     updateNotesKaimeiForBar(barIndex);
        // }
        
        gridContent.repaint();
    }
}

int SequencerGrid::getBasePitch(int barIndex) const
{
    if (barIndex >= 0 && barIndex < numBars)
        return barProperties[barIndex].basePitch;
    return 0; // Default to C
}

// 小節ごとの関係性とベースピッチの操作関連の実装を追加

// doRelationIdを設定するメソッド
void SequencerGrid::setDoRelationId(int barIndex, int relationId)
{
    if (barIndex >= 0 && barIndex < numBars)
    {
        // 範囲チェック (1-12)
        if (relationId < 1 || relationId > 12)
            return;
            
        // 現在のBarPropertiesを取得
        BarProperties barProperty = barProperties[barIndex];
        
        // 現在のbasePitchを保存
        int oldBasePitch = barProperty.basePitch;
        
        // doRelationIdを変更
        barProperty.doRelationId = relationId;
        
        // globalBasePitchからbasePitchを計算
        int globalBasePitch = 0;
        if (mainComponent != nullptr)
        {
            globalBasePitch = mainComponent->getGlobalBasePitch();
        }
        
        // 新しいbasePitchを計算して設定
        int newBasePitch = BarProperties::calculateBasePitch(globalBasePitch, relationId);
        barProperty.basePitch = newBasePitch;
        
        // 更新した設定を適用
        barProperties[barIndex] = barProperty;
        
        // basePitch変更時の階名リセットを削除（階名設定は保持される）
        // if (oldBasePitch != newBasePitch)
        // {
        //     updateNotesKaimeiForBar(barIndex);
        // }
        
        // グリッドの再描画
        gridContent.repaint();
    }
}

// doRelationIdを取得するメソッド
int SequencerGrid::getDoRelationId(int barIndex) const
{
    if (barIndex >= 0 && barIndex < numBars)
        return barProperties[barIndex].doRelationId;
    return 1; // デフォルトは1 (orig)
}

// 全小節のbasePitchを更新するメソッド
void SequencerGrid::updateAllBarsBasePitch(int globalBasePitch)
{
    // 各小節のdoRelationIdに基づいてbasePitchを再計算
    for (int barIndex = 0; barIndex < numBars; ++barIndex)
    {
        // 現在のbasePitchを保存
        int oldBasePitch = barProperties[barIndex].basePitch;
        
        int relationId = barProperties[barIndex].doRelationId;
        int newBasePitch = BarProperties::calculateBasePitch(globalBasePitch, relationId);
        barProperties[barIndex].basePitch = newBasePitch;
        
        // basePitch変更時の階名リセットを削除（階名設定は保持される）
        // if (oldBasePitch != newBasePitch)
        // {
        //     updateNotesKaimeiForBar(barIndex);
        // }
    }
    
    // グリッドの再描画
    gridContent.repaint();
}

bool SequencerGrid::isNoteEditable(const Note& note) const
{
    if (channelSettingsComponent == nullptr)
        return true;
        
    return note.channel == channelSettingsComponent->getSelectedChannel();
}

// 階名関連のメソッドの実装

// 全ノートの階名を第一候補にリセット
void SequencerGrid::updateAllNotesKaimei()
{
    for (auto& note : notes)
    {
        note.useSecondaryKaimei = false;
        note.alternativeKaimei = "";  // 第二階名もリセット
    }
}

// 指定小節のノートの階名を第一候補にリセット
void SequencerGrid::updateNotesKaimeiForBar(int barIndex)
{
    if (barIndex < 0 || barIndex >= numBars)
        return;
        
    // 指定小節の開始tickと終了tickを計算
    int barStartTick = getTickPositionForBar(barIndex);
    int barEndTick = barStartTick + barProperties[barIndex].getTotalTicks() - 1;
    
    for (auto& note : notes)
    {
        // ノートが指定小節に含まれるかチェック
        if (note.startTick >= barStartTick && note.startTick <= barEndTick)
        {
            note.useSecondaryKaimei = false;
            note.alternativeKaimei = "";  // 第二階名もリセット
        }
    }
}

// 指定ノートの階名候補を切り替え
void SequencerGrid::toggleNoteKaimei(Note& note)
{
    // ノートが属する小節のbasePitchを取得
    int barIndex = getBarFromTick(note.startTick, barProperties);
    if (barIndex >= 0 && barIndex < barProperties.size())
    {
        int basePitch = barProperties[barIndex].basePitch;
        int kaimeiPitchClass = KaimeiUtils::calculateKaimeiPitchClass(note.pitch, basePitch);
        
        if (KaimeiUtils::hasMultipleCandidates(kaimeiPitchClass))
        {
            note.useSecondaryKaimei = !note.useSecondaryKaimei;
            gridContent.repaint();
        }
    }
}

// 位置指定でノートの階名候補を切り替え
void SequencerGrid::toggleNoteKaimeiAtPosition(int tick, int pitch)
{
    int currentChannel = getCurrentChannel();
    
    for (auto& note : notes)
    {
        if (note.pitch == pitch && 
            tick >= note.startTick && 
            tick <= note.endTick &&
            note.channel == currentChannel)  // 現在選択されているチャンネルのノートのみ
        {
            toggleNoteKaimei(note);
            break; // 最初に見つかったノートのみ切り替え
        }
    }
}

// 第二階名選択UIを表示
void SequencerGrid::showAlternativeKaimeiSelector(int tick, int pitch)
{
    int currentChannel = getCurrentChannel();
    
    // 指定位置にノートが存在するかチェック
    bool noteFound = false;
    for (const auto& note : notes)
    {
        if (note.pitch == pitch && 
            tick >= note.startTick && 
            tick <= note.endTick &&
            note.channel == currentChannel)
        {
            noteFound = true;
            break;
        }
    }
    
    if (noteFound)
    {
        // 既存のポップアップがあれば閉じる
        closeCurrentKaimeiSelector();
        
        // 第二階名選択ポップアップを表示
        currentKaimeiSelector = new AlternativeKaimeiSelector(this, tick, pitch);
        
        // GridContent内での座標を計算
        int gridX = tickToX(tick);
        int gridY = (TOTAL_NOTES - pitch - 1) * GRID_CELL_SIZE;
        
        // GridContentからSequencerGridへの座標変換
        // ViewportのスクロールオフセットとGridContentの位置を考慮
        auto viewportBounds = viewport.getBounds();
        auto viewPosition = viewport.getViewPosition();
        
        // SequencerGrid座標系での位置を計算
        int x = viewportBounds.getX() + gridX - viewPosition.getX();
        int y = viewportBounds.getY() + gridY - viewPosition.getY();
        
        // ポップアップのサイズ
        int popupWidth = 285;
        int popupHeight = 165;
        
        // 画面内に収まるように調整（SequencerGridの境界内）
        if (x + popupWidth > getWidth())
            x = getWidth() - popupWidth;
        if (x < 0)
            x = 0;
            
        if (y + popupHeight > getHeight())
            y = getHeight() - popupHeight;
        if (y < 0)
            y = 0;
        
        currentKaimeiSelector->setBounds(x, y, popupWidth, popupHeight);
        addAndMakeVisible(currentKaimeiSelector);
        
        // ポップアップを前面に表示
        currentKaimeiSelector->toFront(true);
    }
}

// AlternativeKaimeiSelectorクラスの実装

SequencerGrid::AlternativeKaimeiSelector::AlternativeKaimeiSelector(SequencerGrid* owner, int tick, int pitch)
    : ownerGrid(owner), targetTick(tick), targetPitch(pitch)
{
    // 全ての階名候補のボタンを作成
    auto kaimeiOptions = getAllKaimeiOptions();
    
    for (const auto& kaimei : kaimeiOptions)
    {
        auto button = std::make_unique<juce::TextButton>(kaimei);
        button->addListener(this);
        
        // 階名に応じて色を設定
        juce::Colour buttonColour = juce::Colours::lightgrey; // デフォルト色
        
        if (kaimei == "d")
        {
            buttonColour = juce::Colour(GridVisualConfig::ScaleDegreeColors::DO_COLOR_R,
                                      GridVisualConfig::ScaleDegreeColors::DO_COLOR_G,
                                      GridVisualConfig::ScaleDegreeColors::DO_COLOR_B);
        }
        else if (kaimei == "r")
        {
            buttonColour = juce::Colour(GridVisualConfig::ScaleDegreeColors::RE_COLOR_R,
                                      GridVisualConfig::ScaleDegreeColors::RE_COLOR_G,
                                      GridVisualConfig::ScaleDegreeColors::RE_COLOR_B);
        }
        else if (kaimei == "m")
        {
            buttonColour = juce::Colour(GridVisualConfig::ScaleDegreeColors::MI_COLOR_R,
                                      GridVisualConfig::ScaleDegreeColors::MI_COLOR_G,
                                      GridVisualConfig::ScaleDegreeColors::MI_COLOR_B);
        }
        else if (kaimei == "f")
        {
            buttonColour = juce::Colour(GridVisualConfig::ScaleDegreeColors::FA_COLOR_R,
                                      GridVisualConfig::ScaleDegreeColors::FA_COLOR_G,
                                      GridVisualConfig::ScaleDegreeColors::FA_COLOR_B);
        }
        else if (kaimei == "s")
        {
            buttonColour = juce::Colour(GridVisualConfig::ScaleDegreeColors::SO_COLOR_R,
                                      GridVisualConfig::ScaleDegreeColors::SO_COLOR_G,
                                      GridVisualConfig::ScaleDegreeColors::SO_COLOR_B);
        }
        else if (kaimei == "l")
        {
            buttonColour = juce::Colour(GridVisualConfig::ScaleDegreeColors::LA_COLOR_R,
                                      GridVisualConfig::ScaleDegreeColors::LA_COLOR_G,
                                      GridVisualConfig::ScaleDegreeColors::LA_COLOR_B);
        }
        else if (kaimei == "t")
        {
            buttonColour = juce::Colour(GridVisualConfig::ScaleDegreeColors::TI_COLOR_R,
                                      GridVisualConfig::ScaleDegreeColors::TI_COLOR_G,
                                      GridVisualConfig::ScaleDegreeColors::TI_COLOR_B);
        }
        
        // ボタンの色を設定
        button->setColour(juce::TextButton::buttonColourId, buttonColour);
        button->setColour(juce::TextButton::textColourOffId, juce::Colours::black);
        
        addAndMakeVisible(button.get());
        kaimeiButtons.push_back(std::move(button));
    }
    
    // クリアボタンを作成
    clearButton = std::make_unique<juce::TextButton>("Clear");
    clearButton->addListener(this);
    clearButton->setColour(juce::TextButton::buttonColourId, juce::Colours::lightgrey);
    clearButton->setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(clearButton.get());
}

SequencerGrid::AlternativeKaimeiSelector::~AlternativeKaimeiSelector()
{
}

void SequencerGrid::AlternativeKaimeiSelector::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    float cornerRadius = 8.0f;
    
    // 角丸の背景を描画
    g.setColour(juce::Colours::lightgrey);
    g.fillRoundedRectangle(bounds, cornerRadius);
    
    // 角丸の枠線を描画
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(bounds.reduced(1.0f), cornerRadius, 2.0f);
    
    // タイトルテキストを描画
    g.setFont(14.0f);
    g.setColour(juce::Colours::black);
    g.drawText("Select Alternative Kaimei:", 10, 5, getWidth() - 20, 20, juce::Justification::centred);
}

void SequencerGrid::AlternativeKaimeiSelector::resized()
{
    auto area = getLocalBounds().reduced(10);
    area.removeFromTop(25); // タイトル用のスペース
    
    int buttonWidth = 40;
    int buttonHeight = 25;
    int buttonsPerRow = 6;
    int spacing = 5;
    
    // 階名ボタンを配置（areaの座標系を使用）
    for (int i = 0; i < kaimeiButtons.size(); ++i)
    {
        int row = i / buttonsPerRow;
        int col = i % buttonsPerRow;
        
        int x = area.getX() + col * (buttonWidth + spacing);
        int y = area.getY() + row * (buttonHeight + spacing);
        
        kaimeiButtons[i]->setBounds(x, y, buttonWidth, buttonHeight);
    }
    
    // クリアボタンを最下部に配置（areaの座標系を使用）
    int clearButtonY = area.getY() + ((kaimeiButtons.size() - 1) / buttonsPerRow + 1) * (buttonHeight + spacing) + spacing;
    clearButton->setBounds(area.getX(), clearButtonY, buttonWidth * 2, buttonHeight);
}

void SequencerGrid::AlternativeKaimeiSelector::buttonClicked(juce::Button* button)
{
    if (!ownerGrid)
        return;
    
    int currentChannel = ownerGrid->getCurrentChannel();
    
    // 対象ノートを検索
    for (auto& note : ownerGrid->notes)
    {
        if (note.pitch == targetPitch && 
            targetTick >= note.startTick && 
            targetTick <= note.endTick &&
            note.channel == currentChannel)
        {
            if (button == clearButton.get())
            {
                // 第二階名をクリア
                note.alternativeKaimei = "";
            }
            else
            {
                // 選択された階名を設定
                note.alternativeKaimei = button->getButtonText();
            }
            
            ownerGrid->gridContent.repaint();
            break;
        }
    }
    
    // ポップアップを閉じる（ownerGridのメソッドを使用）
    ownerGrid->closeCurrentKaimeiSelector();
}

// 現在の第二階名選択UIを閉じる
void SequencerGrid::closeCurrentKaimeiSelector()
{
    if (currentKaimeiSelector != nullptr)
    {
        removeChildComponent(currentKaimeiSelector);
        delete currentKaimeiSelector;
        currentKaimeiSelector = nullptr;
    }
}

// プレビュー演奏機能の実装

void SequencerGrid::startTestPlayAtPosition(int x, int y)
{
    int rawNote = yToNote(y);
    
    // 有効なノート範囲かチェック
    if (rawNote < 0 || rawNote >= TOTAL_NOTES)
        return;
    
    int currentChannel = getCurrentChannel();
    int currentVelocity = getCurrentChannelVelocity();
    
    // 既に演奏中の音があれば停止
    if (currentTestNote.isActive)
    {
        if (onNoteEvent)
        {
            NoteEvent noteEvent;
            noteEvent.pitch = currentTestNote.pitch;
            noteEvent.position = 0;
            noteEvent.duration = 1;
            noteEvent.isOn = false;
            noteEvent.channel = currentTestNote.channel;
            onNoteEvent(noteEvent);
        }
    }
    
    // 新しいテスト演奏を開始
    currentTestNote = TestNote(rawNote, currentChannel, currentVelocity);
    
    if (onNoteEvent)
    {
        NoteEvent noteEvent;
        noteEvent.pitch = rawNote;
        noteEvent.position = 0;
        noteEvent.duration = 0;
        noteEvent.isOn = true;
        noteEvent.channel = currentChannel;
        onNoteEvent(noteEvent);
    }
}

void SequencerGrid::stopTestPlay()
{
    if (currentTestNote.isActive)
    {
        // MIDI信号を送信してノートオフ
        if (onNoteEvent)
        {
            NoteEvent noteEvent;
            noteEvent.pitch = currentTestNote.pitch;
            noteEvent.position = 0;
            noteEvent.duration = 1;
            noteEvent.isOn = false;
            noteEvent.channel = currentTestNote.channel;
            onNoteEvent(noteEvent);
        }
        
        // テスト演奏状態をクリア
        currentTestNote.clear();
    }
}

// テスト用スタート位置機能の実装

void SequencerGrid::setTestStartPosition(int tick)
{
    if (tick >= 0 && tick <= totalTicks)
    {
        testStartTick = tick;
    }
}

void SequencerGrid::clearTestStartPosition()
{
    testStartTick = -1;
}

// 動的イベント管理メソッドの実装

void SequencerGrid::addNoteToPrecalculatedEvents(const Note& note)
{
    if (!isPlaying)
        return;
    
    // ノートオンイベントを追加
    PrecalculatedNoteEvent noteOnEvent{
        note.startTick,
        note.pitch,
        note.getDuration(),
        true,
        note.channel
    };
    
    // ノートオフイベントを追加
    int endTick = note.endTick;
    if (endTick >= totalTicks)
        endTick = totalTicks;
    
    PrecalculatedNoteEvent noteOffEvent{
        endTick, // 終了位置で発生
        note.pitch,
        0,
        false,
        note.channel
    };
    
    // 適切な位置に挿入（tick順を維持）
    auto insertPos = std::lower_bound(precalculatedEvents.begin(), precalculatedEvents.end(),
                                     noteOnEvent, [](const PrecalculatedNoteEvent& a, const PrecalculatedNoteEvent& b) {
                                         return a.tick < b.tick;
                                     });
    precalculatedEvents.insert(insertPos, noteOnEvent);
    
    // ノートオフイベントも挿入
    insertPos = std::lower_bound(precalculatedEvents.begin(), precalculatedEvents.end(),
                                noteOffEvent, [](const PrecalculatedNoteEvent& a, const PrecalculatedNoteEvent& b) {
                                    return a.tick < b.tick;
                                });
    precalculatedEvents.insert(insertPos, noteOffEvent);
    
    // currentEventIndexを調整（各イベントが現在の再生位置より前にあるかを個別に確認）
    int indexAdjustment = 0;
    if (noteOnEvent.tick <= currentPlayTick)
        indexAdjustment++;
    if (noteOffEvent.tick <= currentPlayTick)
        indexAdjustment++;
    
    if (indexAdjustment > 0 && currentEventIndex < precalculatedEvents.size())
    {
        currentEventIndex += indexAdjustment;
    }
}

void SequencerGrid::removeNoteFromPrecalculatedEvents(const Note& note)
{
    if (!isPlaying)
        return;
    
    // 削除対象のノートが現在再生中かチェック
    bool isCurrentlyPlaying = (currentPlayTick >= note.startTick && currentPlayTick <= note.endTick);
    
    // 現在再生中のノートの場合、即座にノートオフを送信
    if (isCurrentlyPlaying)
    {
        // activeNotesから削除
        auto noteKey = std::make_pair(note.pitch, note.channel);
        auto activeNoteIt = activeNotes.find(noteKey);
        if (activeNoteIt != activeNotes.end())
        {
            // 即座にノートオフイベントを送信
            if (onNoteEvent)
            {
                NoteEvent noteOff = {
                    note.pitch,
                    currentPlayTick,
                    0,
                    false,      // ノートオフ
                    note.channel
                };
                onNoteEvent(noteOff);
            }
            
            // activeNotesから削除
            activeNotes.erase(activeNoteIt);
        }
    }
    
    // 削除対象のイベントを検索して削除
    auto it = precalculatedEvents.begin();
    while (it != precalculatedEvents.end())
    {
        // 同じピッチ、チャンネル、tick位置のイベントを削除
        if (it->note == note.pitch && it->channel == note.channel &&
            ((it->isOn && it->tick == note.startTick) ||
             (!it->isOn && it->tick == note.endTick)))
        {
            // currentEventIndexを調整
            if (std::distance(precalculatedEvents.begin(), it) < currentEventIndex)
            {
                currentEventIndex--;
            }
            it = precalculatedEvents.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

void SequencerGrid::updatePrecalculatedEventsForNote(const Note& oldNote, const Note& newNote)
{
    if (!isPlaying)
        return;
    
    // 古いノートのイベントを削除
    removeNoteFromPrecalculatedEvents(oldNote);
    
    // 新しいノートのイベントを追加
    addNoteToPrecalculatedEvents(newNote);
}

bool SequencerGrid::isEditingLocked() const
{
    return mainComponent != nullptr && mainComponent->isLocked();
}

// ノート移動関連の実装

void SequencerGrid::moveSelectedNotesUp()
{
    bool hasSelectedNotes = false;
    std::vector<Note> selectedNotes;
    
    // 選択されたノートを収集
    for (const auto& note : notes)
    {
        if (note.isSelected)
        {
            selectedNotes.push_back(note);
            hasSelectedNotes = true;
        }
    }
    
    if (!hasSelectedNotes)
        return;
    
    // 選択されたノートの中の最高ピッチを見つける
    int highestPitch = INT_MIN;
    for (const auto& note : selectedNotes)
    {
        highestPitch = std::max(highestPitch, note.pitch);
    }
    
    // 最高ピッチが127の場合は移動しない
    if (highestPitch >= 127)
        return;
    
    // 選択されたノートを削除（再生中の場合はイベントも削除）
    for (auto it = notes.begin(); it != notes.end(); )
    {
        if (it->isSelected)
        {
            if (isPlaying)
            {
                removeNoteFromPrecalculatedEvents(*it);
            }
            it = notes.erase(it);
        }
        else
        {
            ++it;
        }
    }
    
    // 新しい位置にノートを作成（オーバーラップ処理付き）
    for (const auto& note : selectedNotes)
    {
        createOrUpdateNote(note.pitch + 1, note.startTick, note.endTick, 
                          true, // 移動後も選択状態を保持
                          note.useSecondaryKaimei, 
                          note.alternativeKaimei);
    }
    
    gridContent.repaint();
}

void SequencerGrid::moveSelectedNotesDown()
{
    bool hasSelectedNotes = false;
    std::vector<Note> selectedNotes;
    
    // 選択されたノートを収集
    for (const auto& note : notes)
    {
        if (note.isSelected)
        {
            selectedNotes.push_back(note);
            hasSelectedNotes = true;
        }
    }
    
    if (!hasSelectedNotes)
        return;
    
    // 選択されたノートの中の最低ピッチを見つける
    int lowestPitch = INT_MAX;
    for (const auto& note : selectedNotes)
    {
        lowestPitch = std::min(lowestPitch, note.pitch);
    }
    
    // 最低ピッチが0の場合は移動しない
    if (lowestPitch <= 0)
        return;
    
    // 選択されたノートを削除（再生中の場合はイベントも削除）
    for (auto it = notes.begin(); it != notes.end(); )
    {
        if (it->isSelected)
        {
            if (isPlaying)
            {
                removeNoteFromPrecalculatedEvents(*it);
            }
            it = notes.erase(it);
        }
        else
        {
            ++it;
        }
    }
    
    // 新しい位置にノートを作成（オーバーラップ処理付き）
    for (const auto& note : selectedNotes)
    {
        createOrUpdateNote(note.pitch - 1, note.startTick, note.endTick, 
                          true, // 移動後も選択状態を保持
                          note.useSecondaryKaimei, 
                          note.alternativeKaimei);
    }
    
    gridContent.repaint();
}

void SequencerGrid::moveSelectedNotesLeft()
{
    bool hasSelectedNotes = false;
    std::vector<Note> selectedNotes;
    
    // 選択されたノートを収集
    for (const auto& note : notes)
    {
        if (note.isSelected)
        {
            selectedNotes.push_back(note);
            hasSelectedNotes = true;
        }
    }
    
    if (!hasSelectedNotes)
        return;
    
    // 最も左のノートの開始位置を見つける
    int leftmostStartTick = INT_MAX;
    for (const auto& note : selectedNotes)
    {
        leftmostStartTick = std::min(leftmostStartTick, note.startTick);
    }
    
    // 現在位置より前のグリッド位置を探す
    int targetTick = findLeftGridPosition(leftmostStartTick - 1);
    
    // 移動量を計算
    int moveDelta = targetTick - leftmostStartTick;
    
    // 移動量が0の場合は移動しない（前に移動できない場合）
    if (moveDelta == 0)
        return;
    
    // 選択されたノートを削除（再生中の場合はイベントも削除）
    for (auto it = notes.begin(); it != notes.end(); )
    {
        if (it->isSelected)
        {
            if (isPlaying)
            {
                removeNoteFromPrecalculatedEvents(*it);
            }
            it = notes.erase(it);
        }
        else
        {
            ++it;
        }
    }
    
    // 新しい位置にノートを作成
    for (const auto& note : selectedNotes)
    {
        int newStartTick = note.startTick + moveDelta;
        int newEndTick = note.endTick + moveDelta;
        createOrUpdateNote(note.pitch, newStartTick, newEndTick, 
                          true, // 移動後も選択状態を保持
                          note.useSecondaryKaimei, 
                          note.alternativeKaimei);
    }
    
    gridContent.repaint();
}

void SequencerGrid::moveSelectedNotesRight()
{
    bool hasSelectedNotes = false;
    std::vector<Note> selectedNotes;
    
    // 選択されたノートを収集
    for (const auto& note : notes)
    {
        if (note.isSelected)
        {
            selectedNotes.push_back(note);
            hasSelectedNotes = true;
        }
    }
    
    if (!hasSelectedNotes)
        return;

    // 最も左のノートの開始位置を見つける
    int leftmostStartTick = INT_MAX;
    // 最も右のノートの終了位置を見つける
    int rightmostEndTick = 0;
    for (const auto& note : selectedNotes)
    {
        leftmostStartTick = std::min(leftmostStartTick, note.startTick);
        rightmostEndTick = std::max(rightmostEndTick, note.endTick);
    }
    
    // 現在位置より後のグリッド位置を探す
    int targetTick = findRightGridPosition(leftmostStartTick + 1);
    
    // 移動量を計算
    int moveDelta = targetTick - leftmostStartTick;
    
    // 最も右のノートの右端が移動後にtotalTicksを超えないかチェック
    if (rightmostEndTick + moveDelta > totalTicks)
        return;
    
    // 選択されたノートを削除（再生中の場合はイベントも削除）
    for (auto it = notes.begin(); it != notes.end(); )
    {
        if (it->isSelected)
        {
            if (isPlaying)
            {
                removeNoteFromPrecalculatedEvents(*it);
            }
            it = notes.erase(it);
        }
        else
        {
            ++it;
        }
    }
    
    // 新しい位置にノートを作成
    for (const auto& note : selectedNotes)
    {
        int newStartTick = note.startTick + moveDelta;
        int newEndTick = note.endTick + moveDelta;
        createOrUpdateNote(note.pitch, newStartTick, newEndTick, 
                          true, // 移動後も選択状態を保持
                          note.useSecondaryKaimei, 
                          note.alternativeKaimei);
    }
    
    gridContent.repaint();
}

// ログ出力メソッドの実装
void SequencerGrid::outputPlaybackLogToFile()
{
    // ログファイルのパスを設定（プロジェクトディレクトリ内）
    juce::File logFile = juce::File::getCurrentWorkingDirectory().getChildFile("playback_log.txt");
    
    // 現在の日時を取得
    juce::Time currentTime = juce::Time::getCurrentTime();
    juce::String timestamp = currentTime.toString(true, true, true, true);
    
    juce::String logContent;
    logContent << "=== Playback Start Log (" << timestamp << ") ===\n\n";
    
    // 1. 基本情報
    logContent << "[Basic Information]\n";
    logContent << "Tempo: " << tempo << " BPM\n";
    logContent << "Number of Bars: " << numBars << "\n";
    logContent << "Total Ticks: " << totalTicks << "\n";
    logContent << "Pixels per Tick: " << pixelsPerTick << "\n";
    logContent << "Current Channel: " << getCurrentChannel() << "\n";
    if (hasTestStartPosition()) {
        logContent << "Test Start Position: " << testStartTick << " tick\n";
    }
    logContent << "Auto Restart: " << (isAutoRestartEnabled() ? "Enabled" : "Disabled") << "\n\n";
    
    // 2. 各小節の設定
    logContent << "[Bar Settings]\n";
    for (int i = 0; i < barProperties.size(); ++i) {
        const auto& bar = barProperties[i];
        logContent << "Bar " << (i + 1) << ": ";
        logContent << bar.numerator << "/" << static_cast<int>(bar.denominator) << " ";
        logContent << "subdivisions=" << bar.subdivisions << " ";
        logContent << "basePitch=" << bar.basePitch << " ";
        logContent << "doRelation=" << bar.doRelationId << " ";
        logContent << "totalTicks=" << bar.getTotalTicks() << "\n";
    }
    logContent << "\n";
    
    // 3. 全ノートの詳細
    logContent << "[All Notes] (" << notes.size() << " notes)\n";
    for (size_t i = 0; i < notes.size(); ++i) {
        const auto& note = notes[i];
        logContent << "Note " << (i + 1) << ": ";
        logContent << "pitch=" << note.pitch << " ";
        logContent << "start=" << note.startTick << " ";
        logContent << "end=" << note.endTick << " ";
        logContent << "duration=" << note.getDuration() << " ";
        logContent << "channel=" << note.channel << " ";
        logContent << "selected=" << (note.isSelected ? "Yes" : "No") << " ";
        logContent << "useSecondaryKaimei=" << (note.useSecondaryKaimei ? "Yes" : "No");
        if (!note.alternativeKaimei.isEmpty()) {
            logContent << " alt=\"" << note.alternativeKaimei << "\"";
        }
        logContent << "\n";
    }
    logContent << "\n";
    
    // 4. 事前計算されたノートイベント
    logContent << "[Precalculated Note Events] (" << precalculatedEvents.size() << " events)\n";
    for (size_t i = 0; i < precalculatedEvents.size(); ++i) {
        const auto& event = precalculatedEvents[i];
        logContent << "Event " << (i + 1) << ": ";
        logContent << "tick=" << event.tick << " ";
        logContent << "pitch=" << event.note << " ";
        logContent << "duration=" << event.duration << " ";
        logContent << "type=" << (event.isOn ? "NoteOn" : "NoteOff") << " ";
        logContent << "channel=" << event.channel << "\n";
    }
    logContent << "\n";
    
    // 5. 小節変更イベント
    logContent << "[Bar Change Events] (" << precalculatedBarEvents.size() << " events)\n";
    for (size_t i = 0; i < precalculatedBarEvents.size(); ++i) {
        const auto& event = precalculatedBarEvents[i];
        logContent << "Bar Event " << (i + 1) << ": ";
        logContent << "tick=" << event.tick << " ";
        logContent << "barIndex=" << (event.barIndex + 1) << " ";
        logContent << "barStartTick=" << event.barStartTick << " ";
        logContent << "barTicks=" << event.barTicks << "\n";
    }
    logContent << "\n";
    
    // 6. ループマーカー
    logContent << "[Loop Markers] (" << loopMarkers.size() << " markers)\n";
    for (size_t i = 0; i < loopMarkers.size(); ++i) {
        const auto& marker = loopMarkers[i];
        logContent << "Loop Marker " << (i + 1) << ": ";
        logContent << "barIndex=" << (marker.barIndex + 1) << " ";
        logContent << "loopCount=" << marker.loopCount << "/" << marker.initialLoopCount << " ";
        logContent << "tickPosition=" << marker.tickPosition << " ";
        logContent << "currentIteration=" << marker.currentIteration << "\n";
    }
    logContent << "\n";
    
    // 7. 事前計算されたループイベント
    logContent << "[Precalculated Loop Events] (" << precalculatedLoopEvents.size() << " events)\n";
    for (size_t i = 0; i < precalculatedLoopEvents.size(); ++i) {
        const auto& event = precalculatedLoopEvents[i];
        logContent << "Loop Event " << (i + 1) << ": ";
        logContent << "triggerTick=" << event.tick << " ";
        logContent << "jumpToTick=" << event.targetTick << " ";
        logContent << "remainingLoops=" << event.remainingLoops << " ";
        logContent << "targetBarIndex=" << (event.barIndex + 1) << "\n";
    }
    logContent << "\n";
    
    // 8. グリッド線位置
    logContent << "[Grid Line Positions] (" << gridLinePositions.size() << " positions)\n";
    for (size_t i = 0; i < std::min(gridLinePositions.size(), size_t(50)); ++i) { // Show first 50 only
        const auto& gridLine = gridLinePositions[i];
        logContent << "Grid " << (i + 1) << ": ";
        logContent << "tick=" << gridLine.tick << " ";
        logContent << "type=";
        switch (gridLine.type) {
            case GridLineType::Bar: logContent << "BarLine"; break;
            case GridLineType::Beat: logContent << "BeatLine"; break;
            case GridLineType::Division: logContent << "DivisionLine"; break;
        }
        logContent << "\n";
    }
    if (gridLinePositions.size() > 50) {
        logContent << "... and " << (gridLinePositions.size() - 50) << " more\n";
    }
    logContent << "\n";
    
    logContent << "=== End of Log ===\n\n\n";
    
    // デバッグ: コピーされたノートの情報も出力
    logContent << "\n[Copied Notes Debug Information]\n";
    logContent << "Number of copied notes: " << copiedNotes.size() << "\n";
    if (!copiedNotes.empty())
    {
        for (size_t i = 0; i < copiedNotes.size(); ++i)
        {
            const auto& note = copiedNotes[i];
            logContent << "  Note " << (i + 1) << ": Pitch=" << note.pitch 
                      << ", StartTick=" << note.startTick 
                      << ", EndTick=" << note.endTick 
                      << ", Channel=" << note.channel << "\n";
        }
    }
    else
    {
        logContent << "  No notes copied.\n";
    }
    
    // ファイルに書き込み
    logFile.replaceWithText(logContent);
}

// デバッグ用：シンプルなメッセージをファイルに書き込む
void SequencerGrid::writeDebugMessage(const juce::String& message, bool append)
{
    juce::File logFile = juce::File::getCurrentWorkingDirectory().getChildFile("playback_log.txt");
    
    if (append)
    {
        // 追記モード：既存の内容に追加
        logFile.appendText(message + "\n");
    }
    else
    {
        // 上書きモード：ファイル全体を置き換え
        logFile.replaceWithText(message);
    }
}



// コピー・ペースト機能の実装
void SequencerGrid::copySelectedNotes()
{
    copiedNotes.clear();
    
    // 選択されたノートをコピー
    for (const auto& note : notes)
    {
        if (note.isSelected)
        {
            copiedNotes.push_back(note);
        }
    }
}

void SequencerGrid::pasteNotes()
{
    if (copiedNotes.empty())
    {
        return; // コピーされたノートがない場合は何もしない
    }
    
    // 現在のマウス位置を取得
    auto globalMousePos = juce::Desktop::getInstance().getMainMouseSource().getScreenPosition();
    auto localMousePos = getLocalPoint(nullptr, globalMousePos.toInt());
    
    // グリッドコンテンツ内の相対位置に変換
    auto gridPos = localMousePos - gridContent.getPosition();
    int rawTick = xToTick(gridPos.x);
    int targetTick = findLeftGridPosition(rawTick);
    
    if (targetTick < 0 || targetTick >= totalTicks)
    {
        return; // 無効な位置の場合は何もしない
    }
    
    pasteNotesAtPosition(targetTick);
}

void SequencerGrid::pasteNotesAtPosition(int targetTick)
{
    if (copiedNotes.empty())
    {
        return;
    }
    
    // ペースト時点で既存の全ノートの選択状態をクリア
    for (auto& note : notes)
    {
        note.isSelected = false;
    }
    
    // コピーされたノート群の最も左の開始位置を見つける
    int minStartTick = INT_MAX;
    for (const auto& note : copiedNotes)
    {
        minStartTick = std::min(minStartTick, note.startTick);
    }
    
    // 相対位置を保持してペースト
    for (const auto& note : copiedNotes)
    {
        // 相対位置を計算
        int relativeStartTick = note.startTick - minStartTick;
        int relativeDuration = note.getDuration();
        
        // 新しい位置を計算
        int newStartTick = targetTick + relativeStartTick;
        int newEndTick = newStartTick + relativeDuration;
        
        // ペースト後のノートがグリッドの右端を超える場合はスキップ
        if (newEndTick > totalTicks)
        {
            continue;
        }
        
        // createOrUpdateNoteを使用してオーバーラップ処理付きでノートを作成
        createOrUpdateNote(note.pitch, newStartTick, newEndTick);
    }
    
    gridContent.repaint();
}

// メロディノート関連のメソッド実装
void SequencerGrid::toggleSelectedNotesMelody()
{
    bool hasSelectedNotes = false;
    bool allSelectedAreMelody = true;
    
    // 選択されたノートがあるかチェックし、全てがメロディかどうかを確認
    for (const auto& note : notes)
    {
        if (note.isSelected)
        {
            hasSelectedNotes = true;
            if (!note.isMelody)
            {
                allSelectedAreMelody = false;
            }
        }
    }
    
    if (!hasSelectedNotes)
    {
        return; // 選択されたノートがない場合は何もしない
    }
    
    // 全てがメロディの場合は解除、そうでなければ設定
    bool newMelodyState = !allSelectedAreMelody;
    
    for (auto& note : notes)
    {
        if (note.isSelected)
        {
            note.isMelody = newMelodyState;
        }
    }
    
    gridContent.repaint();
}

void SequencerGrid::setNoteMelody(int tick, int pitch, int channel, bool isMelody)
{
    for (auto& note : notes)
    {
        if (note.pitch == pitch && note.channel == channel && 
            note.startTick <= tick && tick < note.endTick)
        {
            note.isMelody = isMelody;
            gridContent.repaint();
            return;
        }
    }
}

std::vector<SequencerGrid::Note> SequencerGrid::getMelodyNotes() const
{
    std::vector<Note> melodyNotes;
    
    for (const auto& note : notes)
    {
        if (note.isMelody)
        {
            melodyNotes.push_back(note);
        }
    }
    
    return melodyNotes;
}
