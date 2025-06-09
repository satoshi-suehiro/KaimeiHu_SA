#pragma once

#include <juce_core/juce_core.h>

// Denominator of time signature (in MIDI tick units)
enum class TimeSignatureDenominator : int
{
    WHOLE_NOTE = 1920,      // Whole note
    HALF_NOTE = 960,        // Half note
    QUARTER_NOTE = 480,     // Quarter note
    EIGHTH_NOTE = 240,      // Eighth note
    SIXTEENTH_NOTE = 120,   // Sixteenth note
    THIRTY_SECOND_NOTE = 60,// Thirty-second note
    SIXTY_FOURTH_NOTE = 30  // Sixty-fourth note
};

// Structure for holding bar properties (time signature and pitch settings)
struct BarProperties
{
    TimeSignatureDenominator denominator;  // Denominator of time signature (note type)
    int numerator;                         // Numerator of time signature (beats per bar)
    int subdivisions;                      // Number of subdivisions per beat (1-16)
    int basePitch;                         // Base pitch for 'Do' (0=C, 1=C#/Db, ... 11=B)
    int doRelationId;                      // ID representing relation to global Do (1-12 for combobox)
    juce::String rehearsalMark;            // Rehearsal mark text (empty means no mark)

    BarProperties(TimeSignatureDenominator denom = TimeSignatureDenominator::QUARTER_NOTE,
                 int num = 4,
                 int subdiv = 4,
                 int base = 0,
                 int relation = 1,  // Default relation is 'orig' (no transposition)
                 const juce::String& rehearsal = "")  // Default no rehearsal mark
        : denominator(denom), numerator(num), subdivisions(subdiv), basePitch(base), doRelationId(relation), rehearsalMark(rehearsal)
    {
        jassert(subdiv >= 1 && subdiv <= 16);    // Subdivision must be between 1-16
        jassert(base >= 0 && base <= 11);        // Base pitch must be between 0-11 (C-B)
        jassert(relation >= 1 && relation <= 12); // doRelationId must be between 1-12
    }

    // Calculate total ticks per bar
    int getTotalTicks() const
    {
        return static_cast<int>(denominator) * numerator;
    }

    // Calculate ticks per beat
    int getTicksPerBeat() const
    {
        return static_cast<int>(denominator);
    }

    // Calculate ticks per subdivision (正確な値を返すためにfloatを使用)
    float getTicksPerSubdivision() const
    {
        return static_cast<float>(getTicksPerBeat()) / subdivisions;
    }

    // Calculate beat number from tick position within the bar
    int getBeatNumber(int tickPosition) const
    {
        return tickPosition / getTicksPerBeat();
    }

    // Calculate actual basePitch from doRelationId and globalBasePitch
    static int calculateBasePitch(int globalBasePitch, int relationId)
    {
        // Map relationId (1-12) to pitch offset (0-11)
        // 新しい順序: orig, +#1, +#2, +#3, +#4, +#5, +b6, +b5, +b4, +b3, +b2, +b1
        const int offsets[] = { 0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5 };
        int offset = offsets[relationId - 1]; // 配列インデックスは0から始まるため、-1を行う
        
        // 計算されたピッチ (0-11の範囲内に収める)
        return (globalBasePitch + offset) % 12;
    }
}; 