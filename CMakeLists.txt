cmake_minimum_required(VERSION 3.20)
project(KeyScope VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++" CACHE STRING "" FORCE)
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static -static-libgcc -static-libstdc++" CACHE STRING "" FORCE)
set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++" CACHE STRING "" FORCE)

add_subdirectory(juce)

juce_add_binary_data(KeyScopePianoSamples
    SOURCES
        Resources/icon_256.png
        Source/Audio/Samples/A1.wav
        Source/Audio/Samples/C2.wav
        Source/Audio/Samples/Fs2.wav
        Source/Audio/Samples/C3.wav
        Source/Audio/Samples/Fs3.wav
        Source/Audio/Samples/C4.wav
        Source/Audio/Samples/Fs4.wav
        Source/Audio/Samples/C5.wav
        Source/Audio/Samples/Fs5.wav
        Source/Audio/Samples/C6.wav
        Source/Audio/Samples/Fs6.wav
        Source/Audio/Samples/C7.wav
        Source/Audio/Samples/C8.wav
)

juce_add_plugin(KeyScope
    COMPANY_NAME "KeyScopeAudio"
    BUNDLE_ID "com.keyscope.keyboardmonitor"
    PLUGIN_NAME "Keyboard Monitor"
    PRODUCT_NAME "KeyboardMonitor"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    FORMATS VST3 Standalone
    COPY_PLUGIN_AFTER_BUILD FALSE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon_512.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon_small.png"
)

target_sources(KeyScope PRIVATE
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp

    Source/Common/ColorTheme.h
    Source/Common/Parameters.h

    Source/MIDI/MidiTypes.h
    Source/MIDI/MidiNoteTracker.h
    Source/MIDI/MidiNoteTracker.cpp

    Source/Audio/PianoEngine.h
    Source/Audio/PianoEngine.cpp
    Source/Audio/PianoSampler.h
    Source/Audio/PianoSampler.cpp

    Source/Theory/ScaleEngine.h
    Source/Theory/ScaleEngine.cpp
    Source/Theory/ChordDetector.h
    Source/Theory/ChordDetector.cpp

    Source/UI/CustomLookAndFeel.h
    Source/UI/CustomLookAndFeel.cpp
    Source/UI/PitchModComponent.h
    Source/UI/PitchModComponent.cpp
    Source/UI/KeyboardComponent.h
    Source/UI/KeyboardComponent.cpp
    Source/UI/TopBarComponent.h
    Source/UI/TopBarComponent.cpp
    Source/UI/ControlPanelComponent.h
    Source/UI/ControlPanelComponent.cpp
)

target_compile_definitions(KeyScope PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KeyScope PRIVATE
    KeyScopePianoSamples
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_formats
    juce::juce_gui_basics
    juce::juce_gui_extra
)
