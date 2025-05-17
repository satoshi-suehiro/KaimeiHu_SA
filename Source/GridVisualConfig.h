#pragma once

#include <juce_core/juce_core.h>
#include <cstdint>

namespace GridVisualConfig
{
    // 背景色
    static constexpr float BACKGROUND_COLOR_R = 30.0f;
    static constexpr float BACKGROUND_COLOR_G = 30.0f;
    static constexpr float BACKGROUND_COLOR_B = 30.0f;

    // 小節線の太さ
    static constexpr float BAR_LINE_THICKNESS = 1.8f;
    static constexpr float BAR_LINE_ALPHA = 0.7f;

    // 拍線の太さ
    static constexpr float BEAT_LINE_THICKNESS = 0.8f;
    static constexpr float BEAT_LINE_ALPHA = 0.4f;

    // グリッド線の太さ
    static constexpr float GRID_LINE_THICKNESS = 0.5f;
    static constexpr float GRID_LINE_ALPHA = 0.3f;

    // オクターブ線の太さ
    static constexpr float OCTAVE_LINE_THICKNESS = 0.8f;
    static constexpr float OCTAVE_LINE_ALPHA = 0.4f;

    // ノート色
    static constexpr uint8_t NOTE_COLOR_R = 173;  // lightblue
    static constexpr uint8_t NOTE_COLOR_G = 216;
    static constexpr uint8_t NOTE_COLOR_B = 230;
    static constexpr float NOTE_COLOR_ALPHA = 1.0f;

    // 選択されたノートの色調整
    static constexpr float SELECTED_NOTE_BRIGHTNESS = 0.3f;  // 選択時に明るくする度合い
    static constexpr float SELECTED_NOTE_BORDER_DARKNESS = 0.5f;  // 枠線を暗くする度合い
    static constexpr float SELECTED_NOTE_BORDER_THICKNESS = 2.0f;  // 枠線の太さ
    
    // ループマーカーの設定
    static constexpr float LOOP_MARKER_THICKNESS = 3.0f;  // ループマーカーの太さ
    static constexpr uint8_t LOOP_MARKER_COLOR_R = 50;   // 緑
    static constexpr uint8_t LOOP_MARKER_COLOR_G = 200;
    static constexpr uint8_t LOOP_MARKER_COLOR_B = 50;
    static constexpr float LOOP_MARKER_ALPHA = 0.8f;

    // ループカウント表示の設定
    static constexpr float LOOP_COUNT_FONT_SIZE = 14.0f;
} 
