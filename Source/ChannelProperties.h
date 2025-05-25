#pragma once
#include <juce_gui_extra/juce_gui_extra.h>

class ChannelProperties
{
public:
    ChannelProperties(int channelNumber = 1)
        : channelNumber(channelNumber),
          name("Ch" + juce::String(channelNumber)),
          velocity(100),
          colour(juce::Colours::white)
    {
        // 16チャンネル分の異なる色を設定（マイルドな色調）
        switch (channelNumber) {
            case 1:  colour = juce::Colour(220, 100, 100); break; // マイルドレッド
            case 2:  colour = juce::Colour(100, 200, 100); break; // マイルドグリーン
            case 3:  colour = juce::Colour(100, 150, 220); break; // マイルドブルー
            case 4:  colour = juce::Colour(220, 200, 80);  break; // マイルドイエロー
            case 5:  colour = juce::Colour(200, 120, 200); break; // マイルドマゼンタ
            case 6:  colour = juce::Colour(120, 200, 200); break; // マイルドシアン
            case 7:  colour = juce::Colour(255, 128, 0);   break; // オレンジ
            case 8:  colour = juce::Colour(128, 0, 255);   break; // 紫
            case 9:  colour = juce::Colour(0, 255, 128);   break; // ライトグリーン
            case 10: colour = juce::Colour(255, 0, 128);   break; // ピンク
            case 11: colour = juce::Colour(128, 255, 0);   break; // ライムグリーン
            case 12: colour = juce::Colour(0, 128, 255);   break; // ライトブルー
            case 13: colour = juce::Colour(255, 128, 128); break; // ライトレッド
            case 14: colour = juce::Colour(128, 255, 128); break; // ペールグリーン
            case 15: colour = juce::Colour(128, 128, 255); break; // ライトパープル
            case 16: colour = juce::Colour(192, 192, 192); break; // シルバー
            default: colour = juce::Colours::white;        break;
        }
    }

    int getChannelNumber() const { return channelNumber; }
    const juce::String& getName() const { return name; }
    void setName(const juce::String& newName) { name = newName; }
    int getVelocity() const { return velocity; }
    void setVelocity(int newVelocity) { velocity = juce::jlimit(0, 127, newVelocity); }
    const juce::Colour& getColour() const { return colour; }
    void setColour(juce::Colour newColour) { colour = newColour; }

private:
    int channelNumber;      // MIDIチャンネル番号 (1-16)
    juce::String name;      // チャンネル名
    int velocity;          // ベロシティ (0-127)
    juce::Colour colour;   // チャンネルの色
}; 