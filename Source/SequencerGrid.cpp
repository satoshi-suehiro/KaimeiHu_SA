#include "SequencerGrid.h"

SequencerGrid::SequencerGrid(int bars)
    : numBars(bars),
      totalSteps(bars * STEPS_PER_BAR)
{
    grid.resize(TOTAL_NOTES, std::vector<Note>(totalSteps));
    addAndMakeVisible(viewport);
    viewport.setViewedComponent(&gridContent, false);
    updateGridSize();

    gridContent.addMouseListener(this, false);
    addKeyListener(this);  // キーリスナーを追加
    setWantsKeyboardFocus(true);  // キーボードフォーカスを有効化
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
    grabKeyboardFocus();
    auto pos = event.getEventRelativeTo(&gridContent).getPosition();
    dragStartStep = xToStep(pos.x);
    dragStartNote = yToNote(pos.y);

    isSelectionDrag = event.mods.isShiftDown();

    if (dragStartStep >= 0 && dragStartStep < totalSteps &&
        dragStartNote >= 0 && dragStartNote < TOTAL_NOTES)
    {
        isDragging = true;
        dragEndStep = dragStartStep;
        dragEndNote = dragStartNote;

        if (!isSelectionDrag)
        {
            // 通常のノート編集モード
            bool isNoteAtPosition = false;

            // クリックした位置から左側にノートの開始位置があるかチェック
            for (int step = dragStartStep; step >= 0; --step)
            {
                if (grid[dragStartNote][step].isOn)
                {
                    int duration = grid[dragStartNote][step].duration;
                    if (step + duration > dragStartStep)
                    {
                        // ノートの領域内をクリックした場合
                        isNoteAtPosition = true;
                        grid[dragStartNote][step].isOn = false;
                        grid[dragStartNote][step].duration = 1;
                        break;
                    }
                }
            }

            // 既存のノートが見つからなかった場合は新しいノートを作成
            if (!isNoteAtPosition)
            {
                grid[dragStartNote][dragStartStep].isOn = true;
                grid[dragStartNote][dragStartStep].duration = 1;
            }
        }
        else
        {
            // 選択モード
            selectNotesInRange(dragStartStep, dragStartNote, dragStartStep, dragStartNote);
        }

        gridContent.repaint();
    }
}

void SequencerGrid::mouseDrag(const juce::MouseEvent& event)
{
    if (isDragging)
    {
        auto pos = event.getEventRelativeTo(&gridContent).getPosition();
        int currentStep = xToStep(pos.x);
        int currentNote = yToNote(pos.y);

        if (currentStep >= 0 && currentStep < totalSteps &&
            currentNote >= 0 && currentNote < TOTAL_NOTES)
        {
            dragEndStep = currentStep;
            dragEndNote = currentNote;

            if (isSelectionDrag)
            {
                // 選択モード
                selectNotesInRange(dragStartStep, dragStartNote, dragEndStep, dragEndNote);
            }
            else if (dragEndNote == dragStartNote)  // 同じノート上でのドラッグの場合のみ
            {
                if (event.mods.isCtrlDown())
                {
                    // Ctrlキーが押されている場合は連続する16分音符を配置
                    int first = std::min(dragStartStep, dragEndStep);
                    int last = std::max(dragStartStep, dragEndStep);

                    // 既存のノートをクリア
                    for (int step = first; step <= last; ++step)
                    {
                        grid[dragStartNote][step].isOn = false;
                        grid[dragStartNote][step].duration = 1;
                    }

                    // 連続する16分音符を配置
                    for (int step = first; step <= last; ++step)
                    {
                        grid[dragStartNote][step].isOn = true;
                        grid[dragStartNote][step].duration = 1;
                    }
                }
                else
                {
                    // 通常のドラッグ操作（1つの長いノート）
                    setNoteDuration(dragStartNote, dragStartStep, dragEndStep);
                }
            }
            gridContent.repaint();
        }
    }
}

void SequencerGrid::mouseUp(const juce::MouseEvent& event)
{
    isDragging = false;
}

void SequencerGrid::setNoteDuration(int note, int startStep, int endStep)
{
    // 開始位置と終了位置を正規化
    int first = std::min(startStep, endStep);
    int last = std::max(startStep, endStep);

    // 既存の音符をクリアするのは、ドラッグ範囲内のみに制限
    for (int step = first; step <= last; ++step)
    {
        if (step != first)  // 開始位置以外をクリア
        {
            grid[note][step].isOn = false;
            grid[note][step].duration = 1;
        }
    }

    // 新しい音符の長さを設定
    grid[note][first].isOn = true;
    grid[note][first].duration = last - first + 1;
}

void SequencerGrid::setTempo(double newTempo)
{
    tempo = newTempo;
    updateTimerInterval();
}

void SequencerGrid::startPlayback()
{
    currentPlayPosition = 0;
    isPlaying = true;
    updateTimerInterval();
    startTimer(60000.0 / (tempo * 4)); // 16分音符
}

void SequencerGrid::stopPlayback()
{
    isPlaying = false;
    stopTimer();
    currentPlayPosition = 0;
    gridContent.repaint();
}

void SequencerGrid::setNumBars(int newNumBars)
{
    if (newNumBars != numBars)
    {
        numBars = newNumBars;
        totalSteps = numBars * STEPS_PER_BAR;

        std::vector<std::vector<Note>> newGrid(TOTAL_NOTES, std::vector<Note>(totalSteps));

        for (int note = 0; note < TOTAL_NOTES; ++note)
        {
            for (int step = 0; step < std::min(totalSteps, (int)grid[note].size()); ++step)
            {
                newGrid[note][step] = grid[note][step];
            }
        }

        grid = std::move(newGrid);
        updateGridSize();
    }
}

void SequencerGrid::updateGridSize()
{
    gridContent.setSize(totalSteps * GRID_CELL_SIZE, TOTAL_NOTES * GRID_CELL_SIZE);
}

void SequencerGrid::timerCallback()
{
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        // ノートオンイベントの処理
        if (grid[note][currentPlayPosition].isOn)
        {
            if (onNoteEvent)
            {
                // ノートの長さ情報を含めてイベントを送信
                NoteEvent noteOn = {
                    note,
                    currentPlayPosition,
                    grid[note][currentPlayPosition].duration,
                    true  // Note On
                };
                onNoteEvent(noteOn);

                // この音符の終了位置を記録
                int endPosition = (currentPlayPosition + grid[note][currentPlayPosition].duration) % totalSteps;
                activeNotes[note] = {currentPlayPosition, endPosition};
            }
        }

        // アクティブなノートの終了をチェック
        auto it = activeNotes.find(note);
        if (it != activeNotes.end())
        {
            if (currentPlayPosition == it->second.endStep)
            {
                if (onNoteEvent)
                {
                    // ノートオフイベントを送信
                    NoteEvent noteOff = {
                        note,
                        currentPlayPosition,
                        0,  // ノートオフの場合、長さは0
                        false  // Note Off
                    };
                    onNoteEvent(noteOff);
                }
                activeNotes.erase(it);
            }
        }
    }

    currentPlayPosition = (currentPlayPosition + 1) % totalSteps;
    gridContent.repaint();
}

int SequencerGrid::xToStep(int x) const
{
    return x / GRID_CELL_SIZE;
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
        startTimer(60000.0 / (tempo * 4)); // 16分音符
    }
}

bool SequencerGrid::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent)
{
    if (key.isKeyCode(juce::KeyPress::backspaceKey))
    {
        clearSelectedNotes();
        return true;
    }
    return false;
}

void SequencerGrid::clearSelectedNotes()
{
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int step = 0; step < totalSteps; ++step)
        {
            if (grid[note][step].isSelected)
            {
                grid[note][step].isOn = false;
                grid[note][step].duration = 1;
                grid[note][step].isSelected = false;
            }
        }
    }
    gridContent.repaint();
}

void SequencerGrid::selectNotesInRange(int startStep, int startNote, int endStep, int endNote)
{
    // まず全ての選択を解除
    for (auto& row : grid)
    {
        for (auto& note : row)
        {
            note.isSelected = false;
        }
    }

    // 選択範囲の正規化
    int minStep = std::min(startStep, endStep);
    int maxStep = std::max(startStep, endStep);
    int minNote = std::min(startNote, endNote);
    int maxNote = std::max(startNote, endNote);

    // 範囲内のノートを選択
    for (int note = minNote; note <= maxNote; ++note)
    {
        for (int step = minStep; step <= maxStep; ++step)
        {
            if (grid[note][step].isOn)
            {
                grid[note][step].isSelected = true;
            }
        }
    }
}

// グリッドコンテンツの描画
void SequencerGrid::GridContent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);

    // グリッド線を描画
    g.setColour(juce::Colours::darkgrey);
    
    // 縦線（小節線は太く）
    for (int x = 0; x <= totalSteps; ++x)
    {
        float lineThickness = (x % STEPS_PER_BAR == 0) ? 2.0f : 0.5f;
        g.drawVerticalLine(x * GRID_CELL_SIZE, 0.0f, (float)(TOTAL_NOTES * GRID_CELL_SIZE));
    }

    // 横線（オクターブの境界は太く）
    for (int y = 0; y <= TOTAL_NOTES; ++y)
    {
        float lineThickness = (y % NOTES_PER_OCTAVE == 0) ? 2.0f : 0.5f;
        g.drawHorizontalLine(y * GRID_CELL_SIZE, 0.0f, (float)(totalSteps * GRID_CELL_SIZE));
    }

    // ノートを描画
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int step = 0; step < totalSteps; ++step)
        {
            if (grid[note][step].isOn)
            {
                juce::Rectangle<int> noteRect(
                    step * GRID_CELL_SIZE + 1,
                    (TOTAL_NOTES - 1 - note) * GRID_CELL_SIZE + 1,
                    grid[note][step].duration * GRID_CELL_SIZE - 2,
                    GRID_CELL_SIZE - 2
                );

                // ノートの基本的な矩形を描画
                g.setColour(juce::Colours::lightblue);
                g.fillRect(noteRect);

                // 選択状態の表示
                if (grid[note][step].isSelected)
                {
                    // 点線の枠を描画
                    float dashLengths[2] = { 2.0f, 2.0f };
                    g.setColour(juce::Colours::white.withAlpha(0.7f));
                    g.drawDashedLine(juce::Line<float>(noteRect.getX(), noteRect.getY(), 
                                                      noteRect.getRight(), noteRect.getY()),
                                   dashLengths, 2);
                    g.drawDashedLine(juce::Line<float>(noteRect.getRight(), noteRect.getY(),
                                                      noteRect.getRight(), noteRect.getBottom()),
                                   dashLengths, 2);
                    g.drawDashedLine(juce::Line<float>(noteRect.getRight(), noteRect.getBottom(),
                                                      noteRect.getX(), noteRect.getBottom()),
                                   dashLengths, 2);
                    g.drawDashedLine(juce::Line<float>(noteRect.getX(), noteRect.getBottom(),
                                                      noteRect.getX(), noteRect.getY()),
                                   dashLengths, 2);

                    // 斜線パターンを描画
                    g.setColour(juce::Colours::white.withAlpha(0.2f));
                    for (float x = noteRect.getX(); x < noteRect.getRight(); x += 4.0f)
                    {
                        g.drawLine(x, noteRect.getY(),
                                 x + noteRect.getHeight(), noteRect.getBottom());
                    }
                }
            }
        }
    }

    // 再生位置を表示
    if (isPlaying)
    {
        g.setColour(juce::Colours::yellow.withAlpha(0.5f));
        g.fillRect(currentPlayPosition * GRID_CELL_SIZE, 0,
                  GRID_CELL_SIZE, TOTAL_NOTES * GRID_CELL_SIZE);
    }
}