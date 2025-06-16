cmake_minimum_required(VERSION 3.22)

project(KaimeiHu VERSION 0.0.1)

# UTF-8エンコーディングを設定
if(MSVC)
    # MSVCの場合 - /utf-8オプションのみを使用（これが推奨）
    add_compile_options(/utf-8)
    add_compile_definitions(_UNICODE UNICODE)
else()
    # GCC/Clangの場合
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -finput-charset=UTF-8 -fexec-charset=UTF-8")
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

# 全体的なUTF-8サポート
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DUNICODE -D_UNICODE")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DUNICODE -D_UNICODE")

# ソースファイルのエンコーディングを明示的に設定
set_property(GLOBAL PROPERTY CXX_STANDARD 17)
set_property(GLOBAL PROPERTY CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

juce_add_gui_app(KaimeiHu
    VERSION ${PROJECT_VERSION}
    PRODUCT_NAME "KaimeiHu"
    COMPANY_NAME "nemunemu"
)

target_compile_features(KaimeiHu PRIVATE cxx_std_17)

target_sources(KaimeiHu
    PRIVATE
        Source/Main.cpp
        Source/MainComponent.h
        Source/MainComponent.cpp
        Source/SequencerGrid.h
        Source/SequencerGrid.cpp
        Source/GridVisualConfig.h
        Source/BarProperties.h
        Source/KeyConfig.h
        Source/KaimeiUtils.h
        Source/BarSettingsComponent.h
        Source/BarSettingsComponent.cpp
        Source/ChordRegistrationComponent.h
        Source/ChordRegistrationComponent.cpp
        Source/PitchUtils.h
        Source/PitchIndicator.h
        Source/ChannelProperties.h
        Source/ChannelSettingsComponent.h
        Source/ChannelSettingsComponent.cpp
        Source/SheetMusicWindow.h
        Source/SheetMusicWindow.cpp
)

target_compile_definitions(KaimeiHu
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:KaimeiHu,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:KaimeiHu,JUCE_VERSION>"
)

target_link_libraries(KaimeiHu
    PRIVATE
        juce::juce_gui_extra
        juce::juce_audio_utils
)