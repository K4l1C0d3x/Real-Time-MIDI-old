#pragma once

#include <juce_core/juce_core.h>
#include <vector>

struct ChordInfo
{
    juce::String fullName;        // e.g. "C Maj7 / G"
    juce::String shortName;       // e.g. "C Maj7"
    juce::String chordType;       // e.g. "Major 7th"
    juce::String rootName;        // e.g. "C"
    juce::String bassName;        // e.g. "G"
    bool isInversion { false };
    juce::String notesDescription;// e.g. "C4  E4  G4  B4"
    int noteCount { 0 };
};

class ChordDetector
{
public:
    ChordDetector() = default;

    static ChordInfo detectChord (const std::vector<int>& activeMidiNotes);

private:
    struct ChordPattern
    {
        uint32_t bitmask;
        const char* shortName;
        const char* longName;
        int priority; // Higher priority preferred on ties
    };

    static uint32_t buildBitmask (const std::vector<int>& intervals);
    static const std::vector<ChordPattern>& getChordDatabase();
};
