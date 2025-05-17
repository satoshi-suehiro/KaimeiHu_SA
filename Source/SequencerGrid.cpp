#include "SequencerGrid.h"
#include "KeyConfig.h"
#include "GridVisualConfig.h"

SequencerGrid::SequencerGrid(int bars)
    : numBars(bars),
      gridContent(grid, currentPlayTick, isPlaying, timeSignatures,
                 useCustomPlayPosition, customPlayTick,
                 precalculatedBarEvents, currentBarIndex,
                 hasLoopStartPosition, loopStartTick, displayPlayTick)
{
    // デフォルトの拍子を4/4拍子、4小節に設定
    timeSignatures.resize(bars, TimeSignature());
    
    // グリッドの初期化
    totalTicks = getTotalTicks();
    grid.resize(TOTAL_NOTES, std::vector<Note>(totalTicks));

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

    // 現在の小節の拍子情報を取得
    int currentBar = getBarFromTick(rawTick, timeSignatures);
    const auto& timeSig = timeSignatures[currentBar];
    int ticksPerSubdivision = timeSig.getTicksPerSubdivision();

    // ドラッグ開始
    dragStartTick = (rawTick / ticksPerSubdivision) * ticksPerSubdivision;
    dragStartNote = rawNote;

    // 再生位置設定キーが押されている場合
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_PLAYHEAD))
    {
        if (dragStartTick >= 0 && dragStartTick < totalTicks)
        {
            // 小節開始位置でドラッグ
            int bar = getBarFromTick(dragStartTick, timeSignatures);
            int barStartTick = 0;
            for (int i = 0; i < bar; ++i)
            {
                barStartTick += timeSignatures[i].getTotalTicks();
            }

            if (hasLoopStartPosition && loopStartTick == barStartTick)
            {
                // 同じ小節開始位置を選択した場合は解除
                hasLoopStartPosition = false;
                loopStartTick = 0;
            }
            else
            {
                // 新しい開始位置を設定
                hasLoopStartPosition = true;
                loopStartTick = barStartTick;
            }
            gridContent.repaint();
            return;
        }
    }

    isSelectionDrag = event.mods.isShiftDown();

    if (dragStartTick >= 0 && dragStartTick < totalTicks &&
        dragStartNote >= 0 && dragStartNote < TOTAL_NOTES)
    {
        isDragging = true;
        dragEndTick = dragStartTick;
        dragEndNote = dragStartNote;

        if (!isSelectionDrag)
        {
            bool isNoteAtPosition = false;

            // Check if there's a note start position to the left of click
            for (int tick = dragStartTick; tick >= 0; --tick)
            {
                if (grid[dragStartNote][tick].isOn)
                {
                    int duration = grid[dragStartNote][tick].duration;
                    if (tick + duration > dragStartTick)
                    {
                        isNoteAtPosition = true;
                        grid[dragStartNote][tick].isOn = false;
                        grid[dragStartNote][tick].duration = 1;
                        break;
                    }
                }
            }

            if (!isNoteAtPosition)
            {
                grid[dragStartNote][dragStartTick].isOn = true;
                grid[dragStartNote][dragStartTick].duration = ticksPerSubdivision;
            }
        }
        else
        {
            selectNotesInRange(dragStartTick, dragStartNote, dragStartTick, dragStartNote);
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

        // 現在の小節の拍子情報を取得
        int currentBar = getBarFromTick(rawTick, timeSignatures);
        const auto& timeSig = timeSignatures[currentBar];
        int ticksPerSubdivision = timeSig.getTicksPerSubdivision();

        // ドラッグ
        int currentTick = (rawTick / ticksPerSubdivision) * ticksPerSubdivision;
        int currentNote = rawNote;

        if (currentTick >= 0 && currentTick < totalTicks &&
            currentNote >= 0 && currentNote < TOTAL_NOTES)
        {
            dragEndTick = currentTick;
            dragEndNote = currentNote;

            if (isSelectionDrag)
            {
                selectNotesInRange(dragStartTick, dragStartNote, dragEndTick, dragEndNote);
            }
            else if (dragEndNote == dragStartNote)
            {
                bool isContinuousMode = juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_CONTINUOUS_INPUT);
                
                if (isContinuousMode)
                {
                    int first = std::min(dragStartTick, dragEndTick);
                    int last = std::max(dragStartTick, dragEndTick);

                    // Clear existing notes in range
                    for (int tick = first; tick <= last; tick += ticksPerSubdivision)
                    {
                        grid[dragStartNote][tick].isOn = false;
                        grid[dragStartNote][tick].duration = 1;
                    }

                    // Place continuous notes
                    for (int tick = first; tick <= last; tick += ticksPerSubdivision)
                    {
                        grid[dragStartNote][tick].isOn = true;
                        grid[dragStartNote][tick].duration = ticksPerSubdivision;
                    }
                }
                else
                {
                    setNoteDuration(dragStartNote, dragStartTick, dragEndTick);
                }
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

    isDragging = false;
}

bool SequencerGrid::setNoteDuration(int note, int startTick, int endTick)
{
    // Normalize start and end positions
    int first = std::min(startTick, endTick);
    int last = std::max(startTick, endTick);

    // Clear existing notes only within the drag range
    for (int tick = first; tick <= last; ++tick)
    {
        if (tick != first)  // Don't clear the start position
        {
            grid[note][tick].isOn = false;
            grid[note][tick].duration = 1;
        }
    }

    // Set the new note length
    grid[note][first].isOn = true;
    grid[note][first].duration = last - first + 1;

    return true;  // ノートが変更されたことを示す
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

    // 全小節のノートを走査してイベントを計算
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int tick = 0; tick < totalTicks; ++tick)
        {
            if (grid[note][tick].isOn)
            {
                // ノートオンイベントを追加
                precalculatedEvents.push_back({
                    tick,
                    note,
                    grid[note][tick].duration,
                    true
                });

                // ノートオフイベントを追加
                int endTick = tick + grid[note][tick].duration;
                if (endTick >= totalTicks)
                    endTick = totalTicks - 1;
                precalculatedEvents.push_back({
                    endTick,
                    note,
                    0,
                    false
                });
            }
        }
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
    
    // イベントを事前計算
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

    // 全小節のノートを走査してイベントを計算
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int tick = 0; tick < totalTicks; ++tick)
        {
            if (grid[note][tick].isOn)
            {
                // ノートオンイベントを追加
                precalculatedEvents.push_back({
                    tick,
                    note,
                    grid[note][tick].duration,
                    true
                });

                // ノートオフイベントを追加
                int endTick = tick + grid[note][tick].duration;
                if (endTick >= totalTicks)
                    endTick = totalTicks - 1;
                precalculatedEvents.push_back({
                    endTick,
                    note,
                    0,
                    false
                });
            }
        }
    }

    // ループ開始位置が設定されている場合はイベントのtickを調整
    if (hasLoopStartPosition)
    {
        // イベントのtickからloopStartTickを引く
        for (auto& event : precalculatedEvents)
        {
            event.tick -= loopStartTick;
        }

        // 小節変更イベントのtickも調整
        for (auto& barEvent : precalculatedBarEvents)
        {
            barEvent.tick -= loopStartTick;
            barEvent.barStartTick -= loopStartTick;
        }

        // 負のtickを持つイベントを削除
        precalculatedEvents.erase(
            std::remove_if(precalculatedEvents.begin(), precalculatedEvents.end(),
                [](const PrecalculatedNoteEvent& event) { return event.tick < 0; }),
            precalculatedEvents.end()
        );

        // 負のtickを持つ小節変更イベントを削除
        precalculatedBarEvents.erase(
            std::remove_if(precalculatedBarEvents.begin(), precalculatedBarEvents.end(),
                [](const PrecalculatedBarEvent& event) { return event.tick < 0; }),
            precalculatedBarEvents.end()
        );

        // 小節変更イベントが空の場合は、ループ開始位置の小節を追加
        if (precalculatedBarEvents.empty())
        {
            int barForLoopStart = getBarFromTick(loopStartTick, timeSignatures);
            int tickInBar = getTickInBar(loopStartTick);
            int remainingBarTicks = timeSignatures[barForLoopStart].getTotalTicks() - tickInBar;
            
            precalculatedBarEvents.push_back({
                0,                  // tick = 0に調整済み
                barForLoopStart,    // ループ開始位置の小節番号
                0,                  // barStartTick = 0に調整済み
                remainingBarTicks   // 残りの小節のtick数
            });
        }

        // ループ開始位置以降のtick数を計算
        allTicksPerLoop = getTotalTicks() - loopStartTick;
    }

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
    
    currentPlayTick = 0;
    gridContent.repaint();
}

void SequencerGrid::setNumBars(int newNumBars)
{
    if (newNumBars != numBars)
    {
        numBars = newNumBars;
        timeSignatures.resize(numBars, TimeSignature());
        totalTicks = getTotalTicks();

        std::vector<std::vector<Note>> newGrid(TOTAL_NOTES, std::vector<Note>(totalTicks));

        for (int note = 0; note < TOTAL_NOTES; ++note)
        {
            for (int tick = 0; tick < std::min(totalTicks, (int)grid[note].size()); ++tick)
            {
                newGrid[note][tick] = grid[note][tick];
            }
        }

        grid = std::move(newGrid);
        updateGridSize();
    }
}

void SequencerGrid::updateGridSize()
{
    // グリッドの幅を計算（tickあたりのピクセル数を設定）
    const float pixelsPerTick = 0.5f;  // この値は適宜調整可能
    int totalWidth = static_cast<int>(totalTicks * pixelsPerTick);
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
    
    // ループを考慮した現在のtickを計算
    int currentTick;
    if (isLoopEnabled)
    {
        // 累積tickをallTicksPerLoopで割った余りを計算
        currentTick = totalTicksElapsed % allTicksPerLoop;
        
        // 表示用のtick位置を計算（loopStartTickを加算）
        displayPlayTick = currentTick + (hasLoopStartPosition ? loopStartTick : 0);
        
        // ループした場合、tickが小さくなったらイベントインデックスをリセット
        if (currentTick < previousTick)
        {
            // ループ時にイベントインデックスをリセット
            currentEventIndex = 0;
            
            // アクティブなノートをクリア
            for (const auto& note : activeNotes)
            {
                if (onNoteEvent)
                {
                    NoteEvent noteOff = {
                        note.first,
                        allTicksPerLoop - 1,
                        0,
                        false
                    };
                    onNoteEvent(noteOff);
                }
            }
            activeNotes.clear();
        }
    }
    else
    {
        currentTick = totalTicksElapsed;
        displayPlayTick = currentTick;
        if (currentTick >= allTicksPerLoop)
        {
            stopPlayback();
            return;
        }
    }

    // 小節変更イベントを検索（currentTickを使用）
    int foundBarIndex = -1;
    for (const auto& barEvent : precalculatedBarEvents)
    {
        if (barEvent.tick <= currentTick && barEvent.tick + barEvent.barTicks > currentTick)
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

    // 現在のtickまでのイベントを処理（currentTickを使用）
    while (currentEventIndex < precalculatedEvents.size() && 
           precalculatedEvents[currentEventIndex].tick <= currentTick)
    {
        const auto& event = precalculatedEvents[currentEventIndex];
        
        if (onNoteEvent)
        {
            NoteEvent noteEvent = {
                event.note,
                event.tick + (hasLoopStartPosition ? loopStartTick : 0),  // イベントのtickにloopStartTickを加算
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

    previousTick = currentTick;
    currentPlayTick = currentTick;  // 内部的な再生位置はcurrentTickを使用
    gridContent.repaint();
}

int SequencerGrid::xToTick(int x) const
{
    const float pixelsPerTick = 0.5f;
    return static_cast<int>(x / pixelsPerTick);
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

void SequencerGrid::clearSelectedNotes()
{
    bool notesWereCleared = false;
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int tick = 0; tick < totalTicks; ++tick)
        {
            if (grid[note][tick].isSelected)
            {
                grid[note][tick].isOn = false;
                grid[note][tick].duration = 1;
                grid[note][tick].isSelected = false;
                notesWereCleared = true;
            }
        }
    }

    // ノートが削除された場合のみイベントを再計算
    if (notesWereCleared && isPlaying)
    {
        // 現在の再生位置を保存
        int savedPlayTick = currentPlayTick;
        
        // イベントを再計算
        precalculateEvents();
        
        // 再生位置を復元
        currentPlayTick = savedPlayTick;
        currentEventIndex = 0;
        
        // 現在のtickより前のイベントインデックスを探す
        while (currentEventIndex < precalculatedEvents.size() &&
               precalculatedEvents[currentEventIndex].tick <= currentPlayTick)
        {
            currentEventIndex++;
        }
    }
    
    gridContent.repaint();
}

void SequencerGrid::selectNotesInRange(int startTick, int startNote, int endTick, int endNote)
{
    // Clear all selections first
    for (auto& row : grid)
    {
        for (auto& note : row)
        {
            note.isSelected = false;
        }
    }

    // Normalize selection range
    int minTick = std::min(startTick, endTick);
    int maxTick = std::max(startTick, endTick);
    int minNote = std::min(startNote, endNote);
    int maxNote = std::max(startNote, endNote);

    // Select notes within range
    for (int note = minNote; note <= maxNote; ++note)
    {
        for (int tick = 0; tick < totalTicks; ++tick)
        {
            if (grid[note][tick].isOn)
            {
                // Calculate note start and end positions
                int noteEnd = tick + grid[note][tick].duration - 1;
                
                // Check if the note overlaps with selection range
                // A note overlaps with selection if:
                // 1. Note start is within selection
                // 2. Note end is within selection
                // 3. Note completely encompasses selection
                if ((tick <= maxTick && tick >= minTick) ||    // Note start within range
                    (noteEnd <= maxTick && noteEnd >= minTick) ||    // Note end within range
                    (tick <= minTick && noteEnd >= maxTick))   // Note encompasses selection
                {
                    grid[note][tick].isSelected = true;
                }
            }
        }
    }
}

TimeSignature SequencerGrid::getTimeSignature(int barIndex) const
{
    if (barIndex >= 0 && barIndex < numBars)
        return timeSignatures[barIndex];
    return TimeSignature();  // デフォルトの拍子を返す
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

int SequencerGrid::getBarFromTick(int tick, const std::vector<TimeSignature>& timeSignatures)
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

int SequencerGrid::tickToX(int tick)
{
    const float pixelsPerTick = 0.5f;
    return static_cast<int>(tick * pixelsPerTick);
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

    // 現在の小節を取得
    int currentBar = 0;
    int currentTick = 0;
    int x = 0;

    // 全小節のグリッドを描画
    for (int bar = 0; bar < timeSignatures.size(); ++bar)
    {
        const auto& timeSig = timeSignatures[bar];
        int barTicks = timeSig.getTotalTicks();
        int barWidth = SequencerGrid::tickToX(barTicks);

        // 小節線
        g.setColour(juce::Colours::white.withAlpha(GridVisualConfig::BAR_LINE_ALPHA));
        juce::Path path;
        path.addLineSegment(juce::Line<float>(x, 0.0f, x, (float)(TOTAL_NOTES * GRID_CELL_SIZE)), 
                          GridVisualConfig::BAR_LINE_THICKNESS);
        g.strokePath(path, juce::PathStrokeType(GridVisualConfig::BAR_LINE_THICKNESS));

        // 拍線と小節線
        int tick = 0;
        while (tick < barTicks)
        {
            int beatNumber = timeSig.getBeatNumber(tick);
            int subdivisionNumber = timeSig.getSubdivisionNumber(tick);
            int xPos = x + SequencerGrid::tickToX(tick);

            if (subdivisionNumber == 0)  // 拍線
            {
                g.setColour(juce::Colours::white.withAlpha(GridVisualConfig::BEAT_LINE_ALPHA));
                juce::Path beatPath;
                beatPath.addLineSegment(juce::Line<float>(xPos, 0.0f, xPos, (float)(TOTAL_NOTES * GRID_CELL_SIZE)),
                                      GridVisualConfig::BEAT_LINE_THICKNESS);
                g.strokePath(beatPath, juce::PathStrokeType(GridVisualConfig::BEAT_LINE_THICKNESS));
            }
            else  // 小節線
            {
                g.setColour(juce::Colours::darkgrey.withAlpha(GridVisualConfig::GRID_LINE_ALPHA));
                juce::Path subdivPath;
                subdivPath.addLineSegment(juce::Line<float>(xPos, 0.0f, xPos, (float)(TOTAL_NOTES * GRID_CELL_SIZE)),
                                        GridVisualConfig::GRID_LINE_THICKNESS);
                g.strokePath(subdivPath, juce::PathStrokeType(GridVisualConfig::GRID_LINE_THICKNESS));
            }

            tick += timeSig.getTicksPerSubdivision();
        }

        x += barWidth;
    }

    // オクターブ線とグリッド線
    for (int y = 0; y <= TOTAL_NOTES; ++y)
    {
        if (y % NOTES_PER_OCTAVE == 0)
        {
            g.setColour(juce::Colours::white.withAlpha(GridVisualConfig::OCTAVE_LINE_ALPHA));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(0.0f, y * GRID_CELL_SIZE, (float)getWidth(), y * GRID_CELL_SIZE),
                              GridVisualConfig::OCTAVE_LINE_THICKNESS);
            g.strokePath(path, juce::PathStrokeType(GridVisualConfig::OCTAVE_LINE_THICKNESS));
        }
        else
        {
            g.setColour(juce::Colours::darkgrey.withAlpha(GridVisualConfig::GRID_LINE_ALPHA));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(0.0f, y * GRID_CELL_SIZE, (float)getWidth(), y * GRID_CELL_SIZE),
                              GridVisualConfig::GRID_LINE_THICKNESS);
            g.strokePath(path, juce::PathStrokeType(GridVisualConfig::GRID_LINE_THICKNESS));
        }
    }

    // ノート描画
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int tick = 0; tick < grid[note].size(); ++tick)
        {
            if (grid[note][tick].isOn)
            {
                juce::Rectangle<int> noteRect(
                    SequencerGrid::tickToX(tick) + 1,
                    (TOTAL_NOTES - 1 - note) * GRID_CELL_SIZE + 1,
                    SequencerGrid::tickToX(grid[note][tick].duration) - 2,
                    GRID_CELL_SIZE - 2
                );

                // ノートの色を設定
                juce::Colour noteColor(
                    GridVisualConfig::NOTE_COLOR_R,
                    GridVisualConfig::NOTE_COLOR_G,
                    GridVisualConfig::NOTE_COLOR_B,
                    GridVisualConfig::NOTE_COLOR_ALPHA
                );

                if (grid[note][tick].isSelected)
                {
                    g.setColour(noteColor.brighter(GridVisualConfig::SELECTED_NOTE_BRIGHTNESS));
                }
                else
                {
                    g.setColour(noteColor);
                }
                g.fillRect(noteRect);

                if (grid[note][tick].isSelected)
                {
                    g.setColour(noteColor.darker(GridVisualConfig::SELECTED_NOTE_BORDER_DARKNESS));
                    g.drawRect(noteRect, GridVisualConfig::SELECTED_NOTE_BORDER_THICKNESS);
                }
            }
        }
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
            int xPos = SequencerGrid::tickToX(barStartTick);
            int barWidth = SequencerGrid::tickToX(barTicks);
            g.setColour(juce::Colours::yellow.withAlpha(0.3f));
            g.fillRect(xPos, 0, barWidth, TOTAL_NOTES * GRID_CELL_SIZE);
        }

        // 再生位置を赤線で表示
        int playX = SequencerGrid::tickToX(displayPlayTick);
        g.setColour(juce::Colours::red);
        g.drawLine(playX, 0, playX, TOTAL_NOTES * GRID_CELL_SIZE, 2.0f);
    }

    // ループ開始位置の表示（小節開始位置）
    if (hasLoopStartPosition && !isPlaying)
    {
        int barStartTick = loopStartTick;
        int bar = SequencerGrid::getBarFromTick(barStartTick, timeSignatures);
        int barWidth = SequencerGrid::tickToX(timeSignatures[bar].getTotalTicks());
        int xPos = SequencerGrid::tickToX(barStartTick);

        g.setColour(juce::Colours::green.withAlpha(0.2f));
        g.fillRect(xPos, 0, barWidth, TOTAL_NOTES * GRID_CELL_SIZE);
    }
}

void SequencerGrid::setTimeSignature(int barIndex, const TimeSignature& timeSig)
{
    if (barIndex >= 0 && barIndex < numBars)
    {
        timeSignatures[barIndex] = timeSig;
        totalTicks = getTotalTicks();

        // グリッドのサイズを更新
        std::vector<std::vector<Note>> newGrid(TOTAL_NOTES, std::vector<Note>(totalTicks));

        // 既存のノートを新しいグリッドにコピー
        for (int note = 0; note < TOTAL_NOTES; ++note)
        {
            for (int tick = 0; tick < std::min(totalTicks, (int)grid[note].size()); ++tick)
            {
                newGrid[note][tick] = grid[note][tick];
            }
        }

        grid = std::move(newGrid);
        updateGridSize();
        gridContent.repaint();
    }
}
