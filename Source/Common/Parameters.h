#pragma once

#include <juce_core/juce_core.h>

namespace ParamIDs
{
    static const juce::ParameterID octaveOffset   { "octaveOffset", 1 };
    static const juce::ParameterID keyboardSize   { "keyboardSize", 1 };
    static const juce::ParameterID scaleRoot      { "scaleRoot", 1 };
    static const juce::ParameterID scaleType      { "scaleType", 1 };
    static const juce::ParameterID showNoteNames  { "showNoteNames", 1 };
    static const juce::ParameterID showOctaves    { "showOctaves", 1 };
    static const juce::ParameterID midiChannel    { "midiChannel", 1 };
    static const juce::ParameterID compactMode    { "compactMode", 1 };
    static const juce::ParameterID colorTheme     { "colorTheme", 1 };
    static const juce::ParameterID soundEngine    { "soundEngine", 1 };
    static const juce::ParameterID soundVolume    { "soundVolume", 1 };
    static const juce::ParameterID soundMuted     { "soundMuted", 1 };
}
