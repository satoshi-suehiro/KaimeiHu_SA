#include "SequencerGrid.h"

SequencerGrid::SequencerGrid(int bars)
    : numBars(bars),
      totalSteps(bars * STEPS_PER_BAR)
{
    grid.resize(TOTAL_NOTES, std::vector<bool>(totalSteps, false));
    addAndMakeVisible(viewport);
    viewport.setViewedComponent(&gridContent, false);
    updateGridSize();

    gridContent.addMouseListener(this, false);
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
    auto pos = event.getEventRelativeTo(&gridContent).getPosition();
    int step = xToStep(pos.x);
    int note = yToNote(pos.y);

    if (step >= 0 && step < totalSteps && note >= 0 && note < TOTAL_NOTES)
    {
        grid[note][step] = !grid[note][step];
        gridContent.repaint();
    }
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
    startTimer(60000.0 / (tempo * 4)); // 16th notes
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

        // グリッドのサイズを更新
        std::vector<std::vector<bool>> newGrid(TOTAL_NOTES, std::vector<bool>(totalSteps, false));

        // 既存のデータをコピー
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
        if (grid[note][currentPlayPosition])
        {
            if (onNoteEvent)
                onNoteEvent({note, currentPlayPosition, true});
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
        startTimer(60000.0 / (tempo * 4)); // 16th notes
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
    g.setColour(juce::Colours::lightblue);
    for (int note = 0; note < TOTAL_NOTES; ++note)
    {
        for (int step = 0; step < totalSteps; ++step)
        {
            if (grid[note][step])
            {
                g.fillRect(step * GRID_CELL_SIZE + 1,
                          (TOTAL_NOTES - 1 - note) * GRID_CELL_SIZE + 1,
                          GRID_CELL_SIZE - 2,
                          GRID_CELL_SIZE - 2);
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