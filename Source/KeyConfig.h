#pragma once

namespace KeyConfig
{
    namespace KeyCodes
    {
        static constexpr int SPACE = 32;
        static constexpr int BACKSPACE = 8;
    }

    // 再生/停止のキー設定
    static constexpr int KEY_PLAYBACK_TOGGLE = KeyCodes::SPACE;

    // 再生位置設定のキー設定
    static constexpr char KEY_SET_PLAYHEAD = 's';

    // 連続16分音符入力のキー設定
    static constexpr char KEY_CONTINUOUS_INPUT = 'c';

    // 選択したノートの削除
    static constexpr int KEY_DELETE_NOTES = KeyCodes::BACKSPACE;
} 