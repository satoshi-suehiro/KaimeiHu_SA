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
    static constexpr float BAR_LINE_THICKNESS = 2.5f;
    static constexpr float BAR_LINE_ALPHA = 0.8f;

    // 拍線の太さ
    static constexpr float BEAT_LINE_THICKNESS = 1.4f;
    static constexpr float BEAT_LINE_ALPHA = 0.6f;

    // グリッド線の太さ
    static constexpr float GRID_LINE_THICKNESS = 0.5f;
    static constexpr float GRID_LINE_ALPHA = 0.3f;

    // オクターブ線の太さ
    static constexpr float OCTAVE_LINE_THICKNESS = 1.5f;
    static constexpr float OCTAVE_LINE_ALPHA = 0.6f;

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
    
    // 音程別の背景色（各行の色）
    namespace ScaleDegreeColors {
        // ド (C)
        static constexpr uint8_t DO_COLOR_R = 255;  // 黄色
        static constexpr uint8_t DO_COLOR_G = 255;
        static constexpr uint8_t DO_COLOR_B = 0;
        static constexpr float DO_COLOR_ALPHA = 0.15f;
        
        // レ (D)
        static constexpr uint8_t RE_COLOR_R = 255;  // 橙色
        static constexpr uint8_t RE_COLOR_G = 165;
        static constexpr uint8_t RE_COLOR_B = 0;
        static constexpr float RE_COLOR_ALPHA = 0.15f;
        
        // ミ (E)
        static constexpr uint8_t MI_COLOR_R = 0;    // 緑色
        static constexpr uint8_t MI_COLOR_G = 255;
        static constexpr uint8_t MI_COLOR_B = 0;
        static constexpr float MI_COLOR_ALPHA = 0.15f;
        
        // ファ (F)
        static constexpr uint8_t FA_COLOR_R = 160;  // 紫色
        static constexpr uint8_t FA_COLOR_G = 32;
        static constexpr uint8_t FA_COLOR_B = 240;
        static constexpr float FA_COLOR_ALPHA = 0.15f;
        
        // ソ (G)
        static constexpr uint8_t SO_COLOR_R = 135;  // 空色
        static constexpr uint8_t SO_COLOR_G = 206;
        static constexpr uint8_t SO_COLOR_B = 250;
        static constexpr float SO_COLOR_ALPHA = 0.15f;
        
        // ラ (A)
        static constexpr uint8_t LA_COLOR_R = 0;    // 青色
        static constexpr uint8_t LA_COLOR_G = 0;
        static constexpr uint8_t LA_COLOR_B = 255;
        static constexpr float LA_COLOR_ALPHA = 0.15f;
        
        // シ (B)
        static constexpr uint8_t TI_COLOR_R = 255;  // 白色
        static constexpr uint8_t TI_COLOR_G = 255;
        static constexpr uint8_t TI_COLOR_B = 255;
        static constexpr float TI_COLOR_ALPHA = 0.15f;
    }
} 
