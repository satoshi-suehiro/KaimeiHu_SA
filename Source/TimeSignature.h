#pragma once

#include <juce_core/juce_core.h>

// 拍子の分母を表す列挙型（MIDI tick単位）
enum class TimeSignatureDenominator : int
{
    WHOLE_NOTE = 1920,      // 全音符
    HALF_NOTE = 960,        // 2分音符
    QUARTER_NOTE = 480,     // 4分音符
    EIGHTH_NOTE = 240,      // 8分音符
    SIXTEENTH_NOTE = 120,   // 16分音符
    THIRTY_SECOND_NOTE = 60,// 32分音符
    SIXTY_FOURTH_NOTE = 30  // 64分音符
};

// 小節ごとの拍子情報を保持する構造体
struct BarProperties
{
    TimeSignatureDenominator denominator;  // 拍子の分母（音符の種類）
    int numerator;                         // 拍子の分子（1小節あたりの拍数）
    int subdivisions;                      // 1拍あたりの細分数（1-16）
    int basePitch;                         // 基準ピッチ（Do）の音名（0=C, 1=C#/Db, ... 11=B）

    BarProperties(TimeSignatureDenominator denom = TimeSignatureDenominator::QUARTER_NOTE,
                 int num = 4,
                 int subdiv = 4,
                 int base = 0)  // デフォルトのDoをCに設定
        : denominator(denom), numerator(num), subdivisions(subdiv), basePitch(base)
    {
        jassert(subdiv >= 1 && subdiv <= 16);  // 細分数は1-16の範囲内
        jassert(base >= 0 && base <= 11);      // 基準ピッチは0-11の範囲内（C-B）
    }

    // 1小節あたりの総tick数を計算
    int getTotalTicks() const
    {
        return static_cast<int>(denominator) * numerator;
    }

    // 1拍あたりのtick数を計算
    int getTicksPerBeat() const
    {
        return static_cast<int>(denominator);
    }

    // 1細分あたりのtick数を計算
    int getTicksPerSubdivision() const
    {
        return getTicksPerBeat() / subdivisions;
    }

    // 小節内の位置から拍番号を計算
    int getBeatNumber(int tickPosition) const
    {
        return tickPosition / getTicksPerBeat();
    }

    // 小節内の位置から細分番号を計算
    int getSubdivisionNumber(int tickPosition) const
    {
        int beatPosition = tickPosition % getTicksPerBeat();
        return beatPosition / getTicksPerSubdivision();
    }
}; 
