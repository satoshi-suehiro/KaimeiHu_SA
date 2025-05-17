#include "SequencerGrid.h"
#include "KeyConfig.h"
#include "GridVisualConfig.h"

SequencerGrid::SequencerGrid(int bars)
    : numBars(bars)
{
    // デフォルトの拍子（4/4拍子、1拍を4分割）を設定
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
    // 再生中はノート入力を無効化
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

    // クオンタイズ
    dragStartTick = (rawTick / ticksPerSubdivision) * ticksPerSubdivision;
    dragStartNote = rawNote;

    // 再生位置設定キーのチェック
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_PLAYHEAD))
    {
        if (dragStartTick >= 0 && dragStartTick < totalTicks)
        {
            if (useCustomPlayPosition && customPlayTick == dragStartTick)
            {
                useCustomPlayPosition = false;
            }
            else
            {
                customPlayTick = dragStartTick;
                useCustomPlayPosition = true;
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
    // 再生中はドラッグ操作を無効化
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

        // クオンタイズ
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
    // 再生中はマウスアップ処理を無効化
    if (isPlaying)
        return;

    isDragging = false;
}

void SequencerGrid::setNoteDuration(int note, int startTick, int endTick)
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
    double msPerBeat = 60000.0 / tempo;  // 1拍あたりの時間（ms）
    msPerTick = msPerBeat / 480.0;       // 1tickあたりの時間（480 ticksが1拍）

    // 小節変更イベントの計算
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

    // 全小節のノートをスキャンしてイベントを計算
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int tick = 0; tick < totalTicks; ++tick)
        {
            if (grid[note][tick].isOn)
            {
                // ノートオンメッセージを追加
                precalculatedEvents.push_back({
                    tick,
                    note,
                    grid[note][tick].duration,
                    true
                });

                // ノートオフメッセージを追加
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
    
    // Start from custom position if set
    currentPlayTick = useCustomPlayPosition ? customPlayTick : 0;
    accumulatedTimeMs = static_cast<double>(currentPlayTick) * msPerTick;
    isPlaying = true;
    
    // イベントを事前計算
    precalculateEvents();
    
    // タイマー間隔を5ミリ秒に固定
    startTimer(5);
    
    // 時間計測の開始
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
                0,  // 長さ0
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
    // グリッドの幅を計算（1tickあたりのピクセル数を調整）
    const float pixelsPerTick = 0.5f;  // この値は調整可能
    int totalWidth = static_cast<int>(totalTicks * pixelsPerTick);
    gridContent.setSize(totalWidth, TOTAL_NOTES * GRID_CELL_SIZE);
}

void SequencerGrid::timerCallback()
{
    if (!isPlaying)
        return;

    // 現在の時間を取得
    double currentTimeMs = juce::Time::getMillisecondCounterHiRes();
    // 前回のコールバックからの経過時間（ミリ秒）
    double elapsedMs = currentTimeMs - lastTimeMs;
    lastTimeMs = currentTimeMs;

    // 累積時間を更新
    accumulatedTimeMs += elapsedMs;

    // 現在のtickを計算
    int currentTick = static_cast<int>(accumulatedTimeMs / msPerTick);

    // ループ処理
    if (currentTick >= totalTicks)
    {
        // ループ時に残っているアクティブノートをオフにする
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

        // 累積時間をリセット
        accumulatedTimeMs = 0.0;
        currentTick = 0;
        currentBarIndex = 0;
    }

    // 小節変更イベントの処理
    for (const auto& barEvent : precalculatedBarEvents)
    {
        if (barEvent.tick <= currentTick && barEvent.tick + barEvent.barTicks > currentTick)
        {
            if (currentBarIndex != barEvent.barIndex)
            {
                currentBarIndex = barEvent.barIndex;
                gridContent.repaint();
            }
            break;
        }
    }

    // 現在のtickまでのイベントを処理
    while (!precalculatedEvents.empty() && precalculatedEvents.front().tick <= currentTick)
    {
        const auto& event = precalculatedEvents.front();
        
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

        precalculatedEvents.erase(precalculatedEvents.begin());
    }

    currentPlayTick = currentTick;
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
        
        // 拍子に応じた情報を取得
        int ticksPerBeat = timeSig.getTicksPerBeat();         // 1拍あたりのtick数
        
        // 1拍あたりの時間（ミリ秒）を計算
        double msPerBeat = 60000.0 / tempo;  // 1拍あたりの時間（ms）
        
        // 1tickあたりの時間（ミリ秒）を計算
        // 4分音符が常に480 ticksという基準で計算
        double msPerTick = msPerBeat * (static_cast<int>(TimeSignatureDenominator::QUARTER_NOTE) / static_cast<double>(ticksPerBeat));
        
        // タイマーを設定（最小1msを保証）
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
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int tick = 0; tick < totalTicks; ++tick)
        {
            if (grid[note][tick].isSelected)
            {
                grid[note][tick].isOn = false;
                grid[note][tick].duration = 1;
                grid[note][tick].isSelected = false;
            }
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
        // 再生中は少し暗めの色を使用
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

    // 各小節のグリッドを描画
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

        // 拍線と分割線
        int tick = 0;
        while (tick < barTicks)
        {
            int beatNumber = timeSig.getBeatNumber(tick);
            int subdivisionNumber = timeSig.getSubdivisionNumber(tick);
            int xPos = x + SequencerGrid::tickToX(tick);

            if (subdivisionNumber == 0)  // 拍頭
            {
                g.setColour(juce::Colours::white.withAlpha(GridVisualConfig::BEAT_LINE_ALPHA));
                juce::Path beatPath;
                beatPath.addLineSegment(juce::Line<float>(xPos, 0.0f, xPos, (float)(TOTAL_NOTES * GRID_CELL_SIZE)),
                                      GridVisualConfig::BEAT_LINE_THICKNESS);
                g.strokePath(beatPath, juce::PathStrokeType(GridVisualConfig::BEAT_LINE_THICKNESS));
            }
            else  // 分割線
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

    // 水平線（オクターブの区切り）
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

    // ノートの描画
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

                // 基本のノート色を設定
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

    // 再生位置の表示（現在の小節のみ）
    if (isPlaying)
    {
        // 事前計算された小節情報を使用
        const auto& currentBarEvent = precalculatedBarEvents[currentBarIndex];
        int xPos = SequencerGrid::tickToX(currentBarEvent.barStartTick);
        int barWidth = SequencerGrid::tickToX(currentBarEvent.barTicks);

        g.setColour(juce::Colours::yellow.withAlpha(0.3f));
        g.fillRect(xPos, 0, barWidth, TOTAL_NOTES * GRID_CELL_SIZE);
    }

    // カスタム再生位置マーカーの表示（小節単位）
    if (useCustomPlayPosition)
    {
        int customBar = SequencerGrid::getBarFromTick(customPlayTick, timeSignatures);
        int barStartTick = 0;
        for (int i = 0; i < customBar; ++i)
        {
            barStartTick += timeSignatures[i].getTotalTicks();
        }
        int barWidth = SequencerGrid::tickToX(timeSignatures[customBar].getTotalTicks());
        int xPos = SequencerGrid::tickToX(barStartTick);

        g.setColour(juce::Colours::green.withAlpha(0.2f));
        g.fillRect(xPos, 0, barWidth, TOTAL_NOTES * GRID_CELL_SIZE);

        // 三角形マーカー
        g.setColour(juce::Colours::green);
        juce::Path triangle;
        int centerX = xPos + (barWidth / 2);
        triangle.addTriangle(centerX - 5, 0, centerX + 5, 0, centerX, 10);
        g.fillPath(triangle);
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