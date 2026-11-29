#include "ScaleEngine.h"

ScaleEngine::ScaleEngine()
{
    // Index 0: None / All keys
    scales.push_back ({ "None (All Keys)", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } });

    // Western standard scales
    scales.push_back ({ "Major (Ionian)",     { 0, 2, 4, 5, 7, 9, 11 } });
    scales.push_back ({ "Natural Minor",      { 0, 2, 3, 5, 7, 8, 10 } });
    scales.push_back ({ "Harmonic Minor",     { 0, 2, 3, 5, 7, 8, 11 } });
    scales.push_back ({ "Melodic Minor",      { 0, 2, 3, 5, 7, 9, 11 } });

    // Modes
    scales.push_back ({ "Dorian",             { 0, 2, 3, 5, 7, 9, 10 } });
    scales.push_back ({ "Phrygian",           { 0, 1, 3, 5, 7, 8, 10 } });
    scales.push_back ({ "Lydian",             { 0, 2, 4, 6, 7, 9, 11 } });
    scales.push_back ({ "Mixolydian",         { 0, 2, 4, 5, 7, 9, 10 } });
    scales.push_back ({ "Locrian",            { 0, 1, 3, 5, 6, 8, 10 } });

    // Contemporary & Blues
    scales.push_back ({ "Pentatonic Major",   { 0, 2, 4, 7, 9 } });
    scales.push_back ({ "Pentatonic Minor",   { 0, 3, 5, 7, 10 } });
    scales.push_back ({ "Blues",              { 0, 3, 5, 6, 7, 10 } });
}

const juce::StringArray& ScaleEngine::getRootNoteNames()
{
    static const juce::StringArray names {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    return names;
}

const juce::StringArray& ScaleEngine::getScaleNames()
{
    static const juce::StringArray names {
        "None (Chromatic)",
        "Major",
        "Natural Minor",
        "Harmonic Minor",
        "Melodic Minor",
        "Dorian",
        "Phrygian",
        "Lydian",
        "Mixolydian",
        "Locrian",
        "Pentatonic Major",
        "Pentatonic Minor",
        "Blues"
    };
    return names;
}

bool ScaleEngine::isNoteInScale (int midiNoteNumber, int rootNoteIndex, int scaleIndex) const
{
    if (scaleIndex <= 0 || scaleIndex >= (int) scales.size())
        return true; // No filter or chromatic

    const int pitchClass = (midiNoteNumber % 12 + 12) % 12;
    const int root = (rootNoteIndex % 12 + 12) % 12;
    const int interval = (pitchClass - root + 12) % 12;

    const auto& intervals = scales[(size_t) scaleIndex].intervals;
    for (int iv : intervals)
    {
        if (iv == interval)
            return true;
    }
    return false;
}

bool ScaleEngine::isRootNote (int midiNoteNumber, int rootNoteIndex) const
{
    const int pitchClass = (midiNoteNumber % 12 + 12) % 12;
    const int root = (rootNoteIndex % 12 + 12) % 12;
    return pitchClass == root;
}

juce::String ScaleEngine::getNoteNameWithoutOctave (int midiNoteNumber)
{
    const auto& names = getRootNoteNames();
    const int pitchClass = (midiNoteNumber % 12 + 12) % 12;
    return names[pitchClass];
}

int ScaleEngine::getOctaveNumber (int midiNoteNumber)
{
    // FL Studio / Yamaha standard convention: MIDI 60 = C5 (Middle C, 261.63 Hz), MIDI 69 = A5 (Concert A, 440 Hz)
    return (midiNoteNumber / 12);
}

juce::String ScaleEngine::getNoteNameWithOctave (int midiNoteNumber)
{
    return getNoteNameWithoutOctave (midiNoteNumber) + juce::String (getOctaveNumber (midiNoteNumber));
}

bool ScaleEngine::isBlackKey (int midiNoteNumber)
{
    const int semitone = (midiNoteNumber % 12 + 12) % 12;
    return (semitone == 1 || semitone == 3 || semitone == 6 || semitone == 8 || semitone == 10);
}
