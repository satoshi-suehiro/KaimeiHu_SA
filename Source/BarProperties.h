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

    BarProperties(TimeSignatureDenominator denom = TimeSignatureDenominator::QUARTER_NOTE,
                 int num = 4,
                 int subdiv = 4,
                 int base = 0)  // Default 'Do' is set to C
        : denominator(denom), numerator(num), subdivisions(subdiv), basePitch(base)
    {
        jassert(subdiv >= 1 && subdiv <= 16);  // Subdivision must be between 1-16
        jassert(base >= 0 && base <= 11);      // Base pitch must be between 0-11 (C-B)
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

    // Calculate ticks per subdivision
    int getTicksPerSubdivision() const
    {
        return getTicksPerBeat() / subdivisions;
    }

    // Calculate beat number from tick position within the bar
    int getBeatNumber(int tickPosition) const
    {
        return tickPosition / getTicksPerBeat();
    }

    // Calculate subdivision number from tick position within the bar
    int getSubdivisionNumber(int tickPosition) const
    {
        int beatPosition = tickPosition % getTicksPerBeat();
        return beatPosition / getTicksPerSubdivision();
    }
}; 