#pragma once

#include <juce_core/juce_core.h>
#include <vector>

struct ScaleDefinition
{
    juce::String name;
    std::vector<int> intervals; // Semitone offsets relative to root (0..11)
};

class ScaleEngine
{
public:
    ScaleEngine();

    static const juce::StringArray& getRootNoteNames();
    static const juce::StringArray& getScaleNames();

    bool isNoteInScale (int midiNoteNumber, int rootNoteIndex, int scaleIndex) const;
    bool isRootNote (int midiNoteNumber, int rootNoteIndex) const;

    static juce::String getNoteNameWithoutOctave (int midiNoteNumber);
    static juce::String getNoteNameWithOctave (int midiNoteNumber);
    static int getOctaveNumber (int midiNoteNumber); // FL Studio / Yamaha convention: C5 = 60 (Middle C)

    static bool isBlackKey (int midiNoteNumber);

private:
    std::vector<ScaleDefinition> scales;
};
