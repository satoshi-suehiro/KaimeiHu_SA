#include "SequencerGrid.h"
#include "KeyConfig.h"

SequencerGrid::SequencerGrid(int bars)
    : numBars(bars),
      totalSteps(bars * STEPS_PER_BAR)
{
    grid.resize(TOTAL_NOTES, std::vector<Note>(totalSteps));
    addAndMakeVisible(viewport);
    viewport.setViewedComponent(&gridContent, false);
    updateGridSize();

    gridContent.addMouseListener(this, false);
    addKeyListener(this);  // Add key listener
    setWantsKeyboardFocus(true);  // Enable keyboard focus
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

    // 再生位置設定キーのチェック
    if (juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_SET_PLAYHEAD))
    {
        if (dragStartStep >= 0 && dragStartStep < totalSteps)
        {
            // If clicked on same position, clear the marker
            if (useCustomPlayPosition && customPlayPosition == dragStartStep)
            {
                useCustomPlayPosition = false;
            }
            else
            {
                customPlayPosition = dragStartStep;
                useCustomPlayPosition = true;
            }
            gridContent.repaint();
            return;
        }
    }

    isSelectionDrag = event.mods.isShiftDown();

    if (dragStartStep >= 0 && dragStartStep < totalSteps &&
        dragStartNote >= 0 && dragStartNote < TOTAL_NOTES)
    {
        isDragging = true;
        dragEndStep = dragStartStep;
        dragEndNote = dragStartNote;

        if (!isSelectionDrag)
        {
            bool isNoteAtPosition = false;

            // Check if there's a note start position to the left of click
            for (int step = dragStartStep; step >= 0; --step)
            {
                if (grid[dragStartNote][step].isOn)
                {
                    int duration = grid[dragStartNote][step].duration;
                    if (step + duration > dragStartStep)
                    {
                        // Clicked inside an existing note
                        isNoteAtPosition = true;
                        grid[dragStartNote][step].isOn = false;
                        grid[dragStartNote][step].duration = 1;
                        break;
                    }
                }
            }

            // If no existing note was found, create a new one
            if (!isNoteAtPosition)
            {
                grid[dragStartNote][dragStartStep].isOn = true;
                grid[dragStartNote][dragStartStep].duration = 1;
            }
        }
        else
        {
            // Selection mode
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
                // Selection mode
                selectNotesInRange(dragStartStep, dragStartNote, dragEndStep, dragEndNote);
            }
            else if (dragEndNote == dragStartNote)  // Only when dragging on same note row
            {
                // 連続16分音符入力モードのチェック
                bool isContinuousMode = juce::KeyPress::isKeyCurrentlyDown(KeyConfig::KEY_CONTINUOUS_INPUT);
                
                if (isContinuousMode)
                {
                    int first = std::min(dragStartStep, dragEndStep);
                    int last = std::max(dragStartStep, dragEndStep);

                    // Clear existing notes in range
                    for (int step = first; step <= last; ++step)
                    {
                        grid[dragStartNote][step].isOn = false;
                        grid[dragStartNote][step].duration = 1;
                    }

                    // Place continuous 16th notes
                    for (int step = first; step <= last; ++step)
                    {
                        grid[dragStartNote][step].isOn = true;
                        grid[dragStartNote][step].duration = 1;
                    }
                }
                else
                {
                    // Normal drag operation (one long note)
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
    // Normalize start and end positions
    int first = std::min(startStep, endStep);
    int last = std::max(startStep, endStep);

    // Clear existing notes only within the drag range
    for (int step = first; step <= last; ++step)
    {
        if (step != first)  // Don't clear the start position
        {
            grid[note][step].isOn = false;
            grid[note][step].duration = 1;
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

void SequencerGrid::startPlayback()
{
    // Start from custom position if set
    currentPlayPosition = useCustomPlayPosition ? customPlayPosition : 0;
    isPlaying = true;
    updateTimerInterval();
    startTimer(60000.0 / (tempo * 4)); // 16th note timing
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
        // Process note-on events
        if (grid[note][currentPlayPosition].isOn)
        {
            if (onNoteEvent)
            {
                // Send event with note length info
                NoteEvent noteOn = {
                    note,
                    currentPlayPosition,
                    grid[note][currentPlayPosition].duration,
                    true  // Note On
                };
                onNoteEvent(noteOn);

                // Record the end position of this note
                int endPosition = (currentPlayPosition + grid[note][currentPlayPosition].duration) % totalSteps;
                activeNotes[note] = {currentPlayPosition, endPosition};
            }
        }

        // Check for note endings
        auto it = activeNotes.find(note);
        if (it != activeNotes.end())
        {
            if (currentPlayPosition == it->second.endStep)
            {
                if (onNoteEvent)
                {
                    // Send note-off event
                    NoteEvent noteOff = {
                        note,
                        currentPlayPosition,
                        0,  // Zero duration for note off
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
        startTimer(60000.0 / (tempo * 4)); // 16th note timing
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
    // Clear all selections first
    for (auto& row : grid)
    {
        for (auto& note : row)
        {
            note.isSelected = false;
        }
    }

    // Normalize selection range
    int minStep = std::min(startStep, endStep);
    int maxStep = std::max(startStep, endStep);
    int minNote = std::min(startNote, endNote);
    int maxNote = std::max(startNote, endNote);

    // Select notes within range
    for (int note = minNote; note <= maxNote; ++note)
    {
        for (int step = 0; step < totalSteps; ++step)
        {
            if (grid[note][step].isOn)
            {
                // Calculate note start and end positions
                int noteEnd = step + grid[note][step].duration - 1;
                
                // Check if the note overlaps with selection range
                // A note overlaps with selection if:
                // 1. Note start is within selection
                // 2. Note end is within selection
                // 3. Note completely encompasses selection
                if ((step <= maxStep && step >= minStep) ||    // Note start within range
                    (noteEnd <= maxStep && noteEnd >= minStep) ||    // Note end within range
                    (step <= minStep && noteEnd >= maxStep))   // Note encompasses selection
                {
                    grid[note][step].isSelected = true;
                }
            }
        }
    }
}

// GridContent drawing
void SequencerGrid::GridContent::paint(juce::Graphics& g)
{
    // 背景色を少し明るい黒に変更
    g.fillAll(juce::Colour(30, 30, 30));

    // グリッドの基本線
    g.setColour(juce::Colours::darkgrey.withAlpha(0.3f));
    
    // 垂直線（小節と拍の区切り）
    for (int x = 0; x <= totalSteps; ++x)
    {
        if (x % STEPS_PER_BAR == 0)
        {
            // 小節頭の線（太く、明るい色）
            g.setColour(juce::Colours::white.withAlpha(0.7f));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(x * GRID_CELL_SIZE, 0.0f, x * GRID_CELL_SIZE, (float)(TOTAL_NOTES * GRID_CELL_SIZE)), 1.8f);
            g.strokePath(path, juce::PathStrokeType(1.8f));
        }
        else if (x % 4 == 0)  // 拍頭（4分音符の区切り）
        {
            // 拍頭の線（中程度の太さ）
            g.setColour(juce::Colours::white.withAlpha(0.4f));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(x * GRID_CELL_SIZE, 0.0f, x * GRID_CELL_SIZE, (float)(TOTAL_NOTES * GRID_CELL_SIZE)), 0.8f);
            g.strokePath(path, juce::PathStrokeType(0.8f));
        }
        else
        {
            // 通常のグリッド線
            g.setColour(juce::Colours::darkgrey.withAlpha(0.3f));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(x * GRID_CELL_SIZE, 0.0f, x * GRID_CELL_SIZE, (float)(TOTAL_NOTES * GRID_CELL_SIZE)), 0.5f);
            g.strokePath(path, juce::PathStrokeType(0.5f));
        }
    }

    // 水平線（オクターブの区切り）
    for (int y = 0; y <= TOTAL_NOTES; ++y)
    {
        if (y % NOTES_PER_OCTAVE == 0)
        {
            // オクターブの区切り線（やや薄く）
            g.setColour(juce::Colours::white.withAlpha(0.4f));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(0.0f, y * GRID_CELL_SIZE, (float)(totalSteps * GRID_CELL_SIZE), y * GRID_CELL_SIZE), 0.8f);
            g.strokePath(path, juce::PathStrokeType(0.8f));
        }
        else
        {
            // 通常の水平線
            g.setColour(juce::Colours::darkgrey.withAlpha(0.3f));
            juce::Path path;
            path.addLineSegment(juce::Line<float>(0.0f, y * GRID_CELL_SIZE, (float)(totalSteps * GRID_CELL_SIZE), y * GRID_CELL_SIZE), 0.5f);
            g.strokePath(path, juce::PathStrokeType(0.5f));
        }
    }

    // ノートの描画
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

                // ノートの色設定
                if (grid[note][step].isSelected)
                {
                    g.setColour(juce::Colours::lightblue.brighter(0.3f));
                }
                else
                {
                    g.setColour(juce::Colours::lightblue);
                }
                g.fillRect(noteRect);

                // 選択されたノートの枠線
                if (grid[note][step].isSelected)
                {
                    g.setColour(juce::Colours::lightblue.darker(0.5f));
                    g.drawRect(noteRect, 2.0f);
                }
            }
        }
    }

    // 再生位置の表示
    if (isPlaying)
    {
        g.setColour(juce::Colours::yellow.withAlpha(0.3f));
        g.fillRect(currentPlayPosition * GRID_CELL_SIZE, 0,
                  GRID_CELL_SIZE, TOTAL_NOTES * GRID_CELL_SIZE);
    }

    // カスタム再生位置マーカーの表示
    if (useCustomPlayPosition)
    {
        g.setColour(juce::Colours::green.withAlpha(0.2f));
        g.fillRect(customPlayPosition * GRID_CELL_SIZE, 0,
                  GRID_CELL_SIZE, TOTAL_NOTES * GRID_CELL_SIZE);

        // 三角形マーカー
        g.setColour(juce::Colours::green);
        juce::Path triangle;
        int x = customPlayPosition * GRID_CELL_SIZE + (GRID_CELL_SIZE / 2);
        triangle.addTriangle(x - 5, 0, x + 5, 0, x, 10);
        g.fillPath(triangle);
    }
}