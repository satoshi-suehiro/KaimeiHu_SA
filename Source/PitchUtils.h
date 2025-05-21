#pragma once
#include <juce_core/juce_core.h>

// ピッチ表記に関するユーティリティクラス
class PitchUtils
{
public:
    // MIDIノート番号からピッチ名に変換（例：60 → "C4"）
    static juce::String midiNoteToString(int midiNote)
    {
        static const char* noteNames[] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
        
        if (midiNote < 0 || midiNote > 127)
            return "---";
            
        int octave = (midiNote / 12) - 1;  // C4は中央のC（MIDI値60）
        int noteIndex = midiNote % 12;
        
        return juce::String(noteNames[noteIndex]) + juce::String(octave);
    }
    
    // MIDIノート番号からオクターブを取得
    static int getMidiNoteOctave(int midiNote)
    {
        return (midiNote / 12) - 1;
    }
    
    // MIDIノート番号から音名インデックスを取得（C=0, C#=1, ... B=11）
    static int getMidiNoteName(int midiNote)
    {
        return midiNote % 12;
    }
    
    // 特定のオクターブの特定の音名のMIDIノート番号を取得
    static int getNoteMidiNumber(int octave, int noteIndex)
    {
        return ((octave + 1) * 12) + noteIndex;
    }
}; 