#pragma once

#include <juce_core/juce_core.h>

// 階名候補を表す構造体
struct KaimeiCandidate
{
    juce::String primary;    // 第一候補
    juce::String secondary;  // 第二候補（ない場合は空文字列）
    
    KaimeiCandidate(const juce::String& p, const juce::String& s = "")
        : primary(p), secondary(s) {}
    
    bool hasMultipleCandidates() const { return !secondary.isEmpty(); }
};

// 階名計算のユーティリティクラス
class KaimeiUtils
{
public:
    // ピッチクラス（0-11）から階名候補を取得
    static KaimeiCandidate getKaimeiCandidates(int pitchClass)
    {
        // 範囲チェック
        pitchClass = ((pitchClass % 12) + 12) % 12;
        
        switch (pitchClass)
        {
            case 0:  return KaimeiCandidate("d");
            case 1:  return KaimeiCandidate("di", "ra");
            case 2:  return KaimeiCandidate("r");
            case 3:  return KaimeiCandidate("ri", "ma");
            case 4:  return KaimeiCandidate("m");
            case 5:  return KaimeiCandidate("f", "i*");
            case 6:  return KaimeiCandidate("fi", "sa");
            case 7:  return KaimeiCandidate("s");
            case 8:  return KaimeiCandidate("si", "lo");
            case 9:  return KaimeiCandidate("l");
            case 10: return KaimeiCandidate("ta", "li");
            case 11: return KaimeiCandidate("t");
            default: return KaimeiCandidate("d");
        }
    }
    
    // MIDIピッチとベースピッチから階名ピッチクラスを計算
    static int calculateKaimeiPitchClass(int midiPitch, int basePitch)
    {
        int pitchClass = midiPitch % 12;
        return ((pitchClass - basePitch) + 12) % 12;
    }
    
    // 指定されたインデックス（0=primary, 1=secondary）の階名を取得
    static juce::String getKaimei(int pitchClass, int candidateIndex = 0)
    {
        KaimeiCandidate candidates = getKaimeiCandidates(pitchClass);
        
        if (candidateIndex == 0)
            return candidates.primary;
        else if (candidateIndex == 1 && candidates.hasMultipleCandidates())
            return candidates.secondary;
        else
            return candidates.primary;
    }
    
    // 複数の候補があるかどうかを判定
    static bool hasMultipleCandidates(int pitchClass)
    {
        return getKaimeiCandidates(pitchClass).hasMultipleCandidates();
    }
}; 