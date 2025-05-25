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
        // 16チャンネル分の異なる色を設定（適度な鮮やかさの配色）
        switch (channelNumber) {
            case 1:  colour = juce::Colour(80, 200, 200);  break;   // 鮮やかなシアン
            case 2:  colour = juce::Colour(200, 100, 200); break;   // 鮮やかな紫
            case 3:  colour = juce::Colour(230, 140, 60);  break;   // オレンジ
            case 4:  colour = juce::Colour(150, 200, 100); break;   // ライムグリーン
            case 5:  colour = juce::Colour(200, 160, 120); break;   // ゴールドベージュ
            case 6:  colour = juce::Colour(100, 160, 220); break;   // スカイブルー
            case 7:  colour = juce::Colour(220, 120, 160); break;   // ピンク
            case 8:  colour = juce::Colour(250, 250, 250); break;   // ホワイト
            case 9:  colour = juce::Colour(180, 130, 90);  break;   // ブラウン
            case 10: colour = juce::Colour(130, 200, 160); break;   // ミントグリーン
            case 11: colour = juce::Colour(160, 130, 200); break;   // ラベンダー
            case 12: colour = juce::Colour(220, 80, 80);   break;   // 鮮やかな赤
            case 13: colour = juce::Colour(80, 180, 80);   break;   // 鮮やかな緑
            case 14: colour = juce::Colour(80, 130, 220);  break;   // 鮮やかな青
            case 15: colour = juce::Colour(220, 190, 60);  break;   // 鮮やかな黄色
            case 16: colour = juce::Colour(150, 150, 150); break;   // グレー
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