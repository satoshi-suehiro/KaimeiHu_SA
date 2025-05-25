#include "ChannelSettingsComponent.h"
#include "SequencerGrid.h"

//==============================================================================
ChannelSettingsComponent::ChannelSettingsComponent()
{
    // 16チャンネル分のパネルを作成
    for (int i = 1; i <= 16; ++i)
    {
        auto panel = std::make_unique<ChannelPanel>(*this, i);
        addAndMakeVisible(panel.get());
        channelPanels.push_back(std::move(panel));
    }

    // デフォルトでチャンネル1を選択
    if (!channelPanels.empty())
    {
        channelPanels[0]->selectButton.setToggleState(true, juce::dontSendNotification);
    }
}

ChannelSettingsComponent::~ChannelSettingsComponent()
{
}

void ChannelSettingsComponent::paint(juce::Graphics& g)
{
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void ChannelSettingsComponent::resized()
{
    auto area = getLocalBounds();
    
    // 各パネルの幅を計算（16チャンネル分均等に分割）
    int panelWidth = area.getWidth() / 16;
    
    // 各パネルを配置
    for (int i = 0; i < channelPanels.size(); ++i)
    {
        channelPanels[i]->setBounds(i * panelWidth, 0, panelWidth, area.getHeight());
    }
}

const ChannelProperties& ChannelSettingsComponent::getChannelProperties(int channelNumber) const
{
    // チャンネル番号は1-16の範囲
    int index = channelNumber - 1;
    if (index >= 0 && index < channelPanels.size())
    {
        return channelPanels[index]->properties;
    }
    
    // 範囲外の場合は最初のチャンネルのプロパティを返す
    return channelPanels[0]->properties;
}

int ChannelSettingsComponent::getChannelVelocity(int channelNumber) const
{
    return getChannelProperties(channelNumber).getVelocity();
}

void ChannelSettingsComponent::buttonClicked(juce::Button* button)
{
    // ラジオボタンの処理
    for (int i = 0; i < channelPanels.size(); ++i)
    {
        auto* toggleButton = &channelPanels[i]->selectButton;
        if (button == toggleButton)
        {
            // クリックされたボタンのチャンネルを選択
            selectedChannel = i + 1;
            toggleButton->setToggleState(true, juce::dontSendNotification);
            
            // SequencerGridの再描画を行う（同じピッチの別チャンネルノートの描画順序を更新）
            if (sequencerGrid != nullptr)
            {
                sequencerGrid->repaint();
            }
        }
        else
        {
            // 他のボタンの選択を解除
            toggleButton->setToggleState(false, juce::dontSendNotification);
        }
    }

    // ベロシティ増減ボタンの処理
    for (auto& panel : channelPanels)
    {
        if (button == &panel->velocityDecButton)
        {
            int newVelocity = panel->properties.getVelocity() - 1;
            panel->properties.setVelocity(newVelocity);
            panel->velocitySlider.setValue(newVelocity, juce::dontSendNotification);
        }
        else if (button == &panel->velocityIncButton)
        {
            int newVelocity = panel->properties.getVelocity() + 1;
            panel->properties.setVelocity(newVelocity);
            panel->velocitySlider.setValue(newVelocity, juce::dontSendNotification);
        }
    }
}

void ChannelSettingsComponent::sliderValueChanged(juce::Slider* slider)
{
    // ベロシティスライダーの値変更を処理
    for (auto& panel : channelPanels)
    {
        if (slider == &panel->velocitySlider)
        {
            panel->properties.setVelocity((int)slider->getValue());
            break;
        }
    }
}

void ChannelSettingsComponent::textEditorReturnKeyPressed(juce::TextEditor& editor)
{
    // チャンネル名の変更を処理
    for (auto& panel : channelPanels)
    {
        if (&editor == &panel->nameEditor)
        {
            panel->properties.setName(editor.getText());
            break;
        }
    }
}

//==============================================================================
ChannelSettingsComponent::ChannelPanel::ChannelPanel(ChannelSettingsComponent& parent, int channelNumber)
    : owner(parent), properties(channelNumber)
{
    // ラジオボタンの設定
    selectButton.setRadioGroupId(1);
    selectButton.setButtonText("");
    selectButton.addListener(&owner);
    addAndMakeVisible(selectButton);

    // チャンネル番号ラベルの設定
    channelLabel.setText("Ch" + juce::String(channelNumber), juce::dontSendNotification);
    channelLabel.setJustificationType(juce::Justification::centredLeft);
    channelLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(channelLabel);

    // 名前入力欄の設定（別名を設定可能、デフォルトは空白）
    nameEditor.setMultiLine(false);
    nameEditor.setReturnKeyStartsNewLine(false);
    nameEditor.setText(""); // デフォルトは空白（別名入力用）
    nameEditor.addListener(&owner);
    addAndMakeVisible(nameEditor);

    // ベロシティスライダーの設定
    velocitySlider.setRange(0, 127, 1);
    velocitySlider.setValue(properties.getVelocity());
    velocitySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
    velocitySlider.addListener(&owner);
    addAndMakeVisible(velocitySlider);

    // ベロシティ増減ボタンの設定
    velocityDecButton.setButtonText("-");
    velocityDecButton.addListener(&owner);
    addAndMakeVisible(velocityDecButton);

    velocityIncButton.setButtonText("+");
    velocityIncButton.addListener(&owner);
    addAndMakeVisible(velocityIncButton);
}

void ChannelSettingsComponent::ChannelPanel::paint(juce::Graphics& g)
{
    auto area = getLocalBounds();
    
    // 背景
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
    
    // チャンネルの色を表示する小さい正方形（1行目）
    auto row1 = area.removeFromTop(20);
    auto colorRect = juce::Rectangle<int>(30, 4, 16, 16); // 小さい正方形
    g.setColour(properties.getColour());
    g.fillRect(colorRect);
    g.setColour(juce::Colours::black);
    g.drawRect(colorRect);
}

void ChannelSettingsComponent::ChannelPanel::resized()
{
    auto area = getLocalBounds().reduced(2);
    
    // 1行目: ラジオボタン、色表示（paintで描画）、チャンネル番号
    auto row1 = area.removeFromTop(20);
    selectButton.setBounds(row1.removeFromLeft(25));
    // 色表示は paint() で描画（x=30, y=2, 16x16）
    // channelLabel.setBounds(row1.removeFromLeft(row1.getWidth() - 50).withTrimmedLeft(25));
    channelLabel.setBounds(row1.removeFromLeft(80).withTrimmedLeft(15));
    
    // 2行目: 名前入力欄
    auto row2 = area.removeFromTop(25);
    nameEditor.setBounds(row2.reduced(2));
    
    // 3行目: ベロシティ設定
    auto row3 = area.removeFromTop(25);
    velocityDecButton.setBounds(row3.removeFromLeft(20));
    velocityIncButton.setBounds(row3.removeFromRight(20));
    velocitySlider.setBounds(row3);
}

void ChannelSettingsComponent::ChannelPanel::updateFromProperties()
{
    nameEditor.setText(properties.getName(), false);
    velocitySlider.setValue(properties.getVelocity(), juce::dontSendNotification);
    repaint(); // 色表示を更新
} 