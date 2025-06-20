#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace KeyConfig
{
    namespace KeyCodes
    {
        static constexpr int SPACE = 32;
        static constexpr int BACKSPACE = 8;
        // JUCEの矢印キーのキーコード（実際の値）
        static const int ARROW_UP = juce::KeyPress::upKey;
        static const int ARROW_DOWN = juce::KeyPress::downKey;
        static const int ARROW_LEFT = juce::KeyPress::leftKey;
        static const int ARROW_RIGHT = juce::KeyPress::rightKey;
    }

    // 再生/停止のキー設定
    static constexpr int KEY_PLAYBACK_TOGGLE = KeyCodes::SPACE;

    // 再生位置設定用のキー設定
    static constexpr char KEY_SET_PLAYHEAD = 's';

    // 連続入力モードのキー設定
    static constexpr char KEY_CONTINUOUS_INPUT = 'c';

    // 階名切り替え用のキー設定
    static constexpr char KEY_TOGGLE_KAIMEI = 'e';

    // 第二階名選択用のキー設定
    static constexpr char KEY_SELECT_ALTERNATIVE_KAIMEI = 'w';

    // テスト演奏機能のキー設定
    static constexpr char KEY_TEST_PLAY = 'q';

    // テスト用スタート位置設定のキー設定
    static constexpr char KEY_SET_TEST_START = 'd';

    // テスト用スタート位置クリアのキー設定
    static constexpr char KEY_CLEAR_TEST_START = 'r';

    // コード伸張機能のキー設定
    static constexpr char KEY_CHORD_RESIZE = 'f';

    // 選択したノート削除
    static constexpr int KEY_DELETE_NOTES = KeyCodes::BACKSPACE;

    // ノート移動用のキー設定
    static const int KEY_MOVE_UP = KeyCodes::ARROW_UP;
    static const int KEY_MOVE_DOWN = KeyCodes::ARROW_DOWN;
    static const int KEY_MOVE_LEFT = KeyCodes::ARROW_LEFT;
    static const int KEY_MOVE_RIGHT = KeyCodes::ARROW_RIGHT;

    // コピー・ペースト用のキー設定
    static constexpr char KEY_COPY = 'C';      // Ctrl+C (大文字のキーコードが返される)
    static constexpr char KEY_PASTE = 'V';     // Ctrl+V (大文字のキーコードが返される)

    // 楽譜改行設定用のキー設定
    static constexpr char KEY_SET_LINE_BREAK = 'a';  // aキーを押しながらクリックで改行設定

    // ワイド表示設定用のキー設定
    static constexpr char KEY_SET_WIDE_DISPLAY = 't';  // tキーを押しながらクリックでワイド表示設定

    // メロディノート設定用のキー設定
    static constexpr char KEY_SET_MELODY = 'g';  // gキーを押すことで選択されたノートをメロディとして設定
}
