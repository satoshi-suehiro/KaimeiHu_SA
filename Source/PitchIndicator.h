#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "SequencerGrid.h"
#include "PitchUtils.h"
#include "GridVisualConfig.h"

// グリッドの左側に表示されるピッチインジケーターコンポーネント
class PitchIndicator : public juce::Component,
                        public juce::Timer
{
public:
    PitchIndicator(SequencerGrid* grid)
        : sequencerGrid(grid)
    {
        // 背景色を少し暗めに設定
        backgroundColour = juce::Colour(40, 40, 40);
        
        // 表示間隔を設定（ピッチ名を表示する間隔：すべての音を表示するとごちゃごちゃするため）
        pitchDisplayInterval = 1;  // 1つおき（C, D, E...）
        
        // タイマーを開始して、ビューポートの位置変更を検出
        startTimer(50);  // 50msごとにタイマーイベント
    }
    
    ~PitchIndicator() override
    {
        stopTimer();
    }
    
    void paint(juce::Graphics& g) override
    {
        // 背景を塗りつぶす
        g.fillAll(backgroundColour);
        
        // グリッドコンポーネントのViewportを取得
        auto* viewport = sequencerGrid->getViewport();
        if (viewport == nullptr)
            return;
            
        // 現在表示されている範囲を取得
        int viewY = viewport->getViewPositionY();
        int viewHeight = viewport->getViewHeight();
        
        // グリッドセルサイズを取得
        const int gridCellSize = sequencerGrid->GRID_CELL_SIZE;
        
        // 見えている範囲のノートを計算
        int startNote = sequencerGrid->yToNote(viewY + viewHeight);
        int endNote = sequencerGrid->yToNote(viewY);
        
        // ノートの範囲をクリップ
        startNote = juce::jlimit(0, sequencerGrid->TOTAL_NOTES - 1, startNote);
        endNote = juce::jlimit(0, sequencerGrid->TOTAL_NOTES - 1, endNote);
        
        // 各ノートについて
        for (int note = startNote; note <= endNote; ++note)
        {
            // ノートの位置を計算
            int y = (sequencerGrid->TOTAL_NOTES - 1 - note) * gridCellSize;
            
            // スクロール位置を考慮して、コンポーネント内の座標に変換
            int localY = y - viewY;
            
            // C（ド）のノートなら、オクターブ線を描画
            if (note % 12 == 0)
            {
                // オクターブ線をC音の下に描画
                g.setColour(juce::Colours::lightgrey.withAlpha(GridVisualConfig::OCTAVE_LINE_ALPHA));
                g.drawLine(0.0f, static_cast<float>(localY + gridCellSize), 
                          static_cast<float>(getWidth()), 
                          static_cast<float>(localY + gridCellSize), 
                          GridVisualConfig::OCTAVE_LINE_THICKNESS);
            }
            
            // ピッチ名の表示間隔に合致する場合のみ表示
            if (note % 12 % pitchDisplayInterval == 0)
            {
                g.setColour(juce::Colours::white);
                g.setFont(12.0f);
                juce::Rectangle<int> textRect(5, localY + 2, getWidth() - 10, gridCellSize - 4);
                g.drawText(PitchUtils::midiNoteToString(note), textRect, juce::Justification::centredLeft, false);
            }
        }
    }
    
    void resized() override
    {
        // 必要に応じてサイズ変更処理
    }
    
    void timerCallback() override
    {
        // グリッドのビューポート位置が変更されたら再描画
        auto* viewport = sequencerGrid->getViewport();
        if (viewport != nullptr)
        {
            int currentY = viewport->getViewPositionY();
            
            if (currentY != lastViewY)
            {
                lastViewY = currentY;
                repaint();
            }
        }
    }
    
    // 表示間隔を設定
    void setPitchDisplayInterval(int interval)
    {
        pitchDisplayInterval = juce::jlimit(1, 12, interval);
        repaint();
    }
    
private:
    SequencerGrid* sequencerGrid;
    juce::Colour backgroundColour;
    int lastViewY = 0;
    int pitchDisplayInterval;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PitchIndicator)
}; 