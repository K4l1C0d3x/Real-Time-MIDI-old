#include "ChordDetector.h"
#include "ScaleEngine.h"
#include <algorithm>
#include <set>

uint32_t ChordDetector::buildBitmask (const std::vector<int>& intervals)
{
    uint32_t mask = 0;
    for (int interval : intervals)
        mask |= (1u << (interval % 12));
    return mask;
}

const std::vector<ChordDetector::ChordPattern>& ChordDetector::getChordDatabase()
{
    static const std::vector<ChordPattern> db = []() {
        std::vector<ChordPattern> list;

        // Triads (Priority 100)
        list.push_back ({ buildBitmask ({0, 4, 7}),       "Maj",    "Major Triad",         100 });
        list.push_back ({ buildBitmask ({0, 3, 7}),       "m",      "Minor Triad",         100 });
        list.push_back ({ buildBitmask ({0, 3, 6}),       "dim",    "Diminished",           95 });
        list.push_back ({ buildBitmask ({0, 4, 8}),       "aug",    "Augmented",            95 });
        list.push_back ({ buildBitmask ({0, 2, 7}),       "sus2",   "Suspended 2nd",        90 });
        list.push_back ({ buildBitmask ({0, 5, 7}),       "sus4",   "Suspended 4th",        90 });

        // 7th Chords (Priority 85)
        list.push_back ({ buildBitmask ({0, 4, 7, 10}),   "7",      "Dominant 7th",         85 });
        list.push_back ({ buildBitmask ({0, 4, 7, 11}),   "Maj7",   "Major 7th",            85 });
        list.push_back ({ buildBitmask ({0, 3, 7, 10}),   "m7",     "Minor 7th",            85 });
        list.push_back ({ buildBitmask ({0, 3, 7, 11}),   "m(Maj7)","Minor Major 7th",      80 });
        list.push_back ({ buildBitmask ({0, 3, 6, 10}),   "m7b5",   "Half-Diminished 7th",  80 });
        list.push_back ({ buildBitmask ({0, 3, 6, 9}),    "dim7",   "Diminished 7th",       80 });
        list.push_back ({ buildBitmask ({0, 4, 8, 10}),   "aug7",   "Augmented 7th",        75 });

        // 6th Chords
        list.push_back ({ buildBitmask ({0, 4, 7, 9}),    "6",      "Major 6th",            78 });
        list.push_back ({ buildBitmask ({0, 3, 7, 9}),    "m6",     "Minor 6th",            78 });

        // Extended & Suspended 7ths
        list.push_back ({ buildBitmask ({0, 5, 7, 10}),   "7sus4",  "7th Suspended 4th",    75 });
        list.push_back ({ buildBitmask ({0, 2, 5, 7}),    "sus24",  "Suspended 2nd & 4th",  72 });
        list.push_back ({ buildBitmask ({0, 2, 4, 7}),    "add9",   "Added 9th",            75 });
        list.push_back ({ buildBitmask ({0, 2, 3, 7}),    "m(add9)","Minor Added 9th",      75 });
        list.push_back ({ buildBitmask ({0, 2, 4, 7, 9}), "6/9",    "Six-Nine",             72 });
        list.push_back ({ buildBitmask ({0, 2, 4, 7, 10}),"9",      "Dominant 9th",         70 });
        list.push_back ({ buildBitmask ({0, 2, 4, 7, 11}),"Maj9",   "Major 9th",            70 });
        list.push_back ({ buildBitmask ({0, 2, 3, 7, 10}),"m9",     "Minor 9th",            70 });
        list.push_back ({ buildBitmask ({0, 1, 4, 7, 10}),"7b9",    "Dominant 7th (b9)",    70 });
        list.push_back ({ buildBitmask ({0, 3, 4, 7, 10}),"7#9",    "Dominant 7th (#9)",    70 });

        return list;
    }();
    return db;
}

ChordInfo ChordDetector::detectChord (const std::vector<int>& activeMidiNotes)
{
    ChordInfo info;
    info.noteCount = (int) activeMidiNotes.size();

    if (activeMidiNotes.empty())
    {
        info.fullName = "--";
        info.shortName = "--";
        info.chordType = "Waiting for MIDI...";
        return info;
    }

    // Build sorted copy of unique notes
    std::vector<int> sortedNotes = activeMidiNotes;
    std::sort (sortedNotes.begin(), sortedNotes.end());

    // Build notes description
    juce::String desc;
    for (size_t i = 0; i < sortedNotes.size(); ++i)
    {
        if (i > 0) desc += "  ";
        desc += ScaleEngine::getNoteNameWithOctave (sortedNotes[i]);
    }
    info.notesDescription = desc;

    const int lowestNote = sortedNotes.front();
    const int bassPitchClass = (lowestNote % 12 + 12) % 12;
    info.bassName = ScaleEngine::getRootNoteNames()[bassPitchClass];

    // Single note
    if (sortedNotes.size() == 1)
    {
        info.rootName = ScaleEngine::getRootNoteNames()[bassPitchClass];
        info.shortName = ScaleEngine::getNoteNameWithOctave (lowestNote);
        info.fullName = info.shortName;
        info.chordType = "Single Note";
        return info;
    }

    // Distinct pitch classes
    std::set<int> uniquePitchClasses;
    for (int n : sortedNotes)
        uniquePitchClasses.insert ((n % 12 + 12) % 12);

    // If all notes are octave duplicates of a single pitch class
    if (uniquePitchClasses.size() == 1)
    {
        info.rootName = info.bassName;
        info.shortName = info.rootName + " (Octaves)";
        info.fullName = info.shortName;
        info.chordType = "Unison / Octave";
        return info;
    }

    // Two distinct pitch classes (Dyad / Interval)
    if (uniquePitchClasses.size() == 2)
    {
        // Bass pitch class is the lowest played note
        int otherPitchClass = -1;
        for (int pc : uniquePitchClasses)
        {
            if (pc != bassPitchClass)
            {
                otherPitchClass = pc;
                break;
            }
        }
        if (otherPitchClass == -1)
            otherPitchClass = bassPitchClass;

        // Interval from bass up to higher pitch class (0..11)
        const int interval = (otherPitchClass - bassPitchClass + 12) % 12;

        int root = bassPitchClass;
        juce::String intervalName = "Interval";
        juce::String shortSuffix = "";
        bool isInversion = false;

        if (interval == 7) // Root in bass + 5th above = Power chord (5th)
        {
            root = bassPitchClass;
            shortSuffix = "5";
            intervalName = "Power Chord (5th)";
        }
        else if (interval == 5) // 5th in bass + 4th above = Inverted power chord (4th)
        {
            root = otherPitchClass;
            shortSuffix = "5";
            intervalName = "Power Chord (4th Inv)";
            isInversion = true;
        }
        else if (interval == 4) // Root in bass + Major 3rd
        {
            root = bassPitchClass;
            shortSuffix = " (Maj3)";
            intervalName = "Major 3rd";
        }
        else if (interval == 8) // Minor 6th from bass (e.g. E in bass, C above)
        {
            root = bassPitchClass;
            shortSuffix = " (Min6)";
            intervalName = "Minor 6th";
        }
        else if (interval == 3) // Minor 3rd
        {
            root = bassPitchClass;
            shortSuffix = " (Min3)";
            intervalName = "Minor 3rd";
        }
        else if (interval == 9) // Major 6th
        {
            root = bassPitchClass;
            shortSuffix = " (Maj6)";
            intervalName = "Major 6th";
        }
        else if (interval == 10) // Minor 7th
        {
            root = bassPitchClass;
            shortSuffix = " (Min7)";
            intervalName = "Minor 7th";
        }
        else if (interval == 2) // Major 2nd
        {
            root = bassPitchClass;
            shortSuffix = " (Maj2)";
            intervalName = "Major 2nd";
        }
        else if (interval == 11) // Major 7th
        {
            root = bassPitchClass;
            shortSuffix = " (Maj7)";
            intervalName = "Major 7th";
        }
        else if (interval == 1) // Minor 2nd
        {
            root = bassPitchClass;
            shortSuffix = " (Min2)";
            intervalName = "Minor 2nd";
        }
        else if (interval == 6) // Tritone
        {
            root = bassPitchClass;
            shortSuffix = " (Tritone)";
            intervalName = "Tritone (b5)";
        }

        info.rootName = ScaleEngine::getRootNoteNames()[root];
        info.shortName = info.rootName + shortSuffix;
        info.isInversion = isInversion;
        if (isInversion)
            info.fullName = info.shortName + " / " + info.bassName;
        else
            info.fullName = info.shortName;
        info.chordType = intervalName;
        return info;
    }

    // 3 or more distinct pitch classes: Search chord database
    const auto& db = getChordDatabase();

    struct Candidate
    {
        int rootPitchClass;
        const ChordPattern* pattern;
        int score; // exact pitch class count matches, bass is root, etc.
    };

    std::vector<Candidate> candidates;

    // Check every pitch class in the chord as a potential root
    for (int candidateRoot : uniquePitchClasses)
    {
        uint32_t maskRelative = 0;
        for (int pc : uniquePitchClasses)
        {
            int semitone = (pc - candidateRoot + 12) % 12;
            maskRelative |= (1u << semitone);
        }

        for (const auto& pattern : db)
        {
            // Exact match of all pitch classes
            if (maskRelative == pattern.bitmask)
            {
                int score = pattern.priority * 10;
                if (candidateRoot == bassPitchClass)
                    score += 50; // Root in bass bonus
                candidates.push_back ({ candidateRoot, &pattern, score });
            }
        }
    }

    // If no exact match found, test subset matching (e.g. 7th chord with omitted 5th)
    if (candidates.empty())
    {
        for (int candidateRoot : uniquePitchClasses)
        {
            uint32_t maskRelative = 0;
            for (int pc : uniquePitchClasses)
            {
                int semitone = (pc - candidateRoot + 12) % 12;
                maskRelative |= (1u << semitone);
            }

            for (const auto& pattern : db)
            {
                // If played notes are a subset of the pattern (omitted 5th e.g. root + 3rd + 7th)
                if ((maskRelative & ~pattern.bitmask) == 0)
                {
                    int score = pattern.priority * 5;
                    if (candidateRoot == bassPitchClass)
                        score += 30;
                    candidates.push_back ({ candidateRoot, &pattern, score });
                }
            }
        }
    }

    if (!candidates.empty())
    {
        // Pick highest scored candidate
        auto best = std::max_element (candidates.begin(), candidates.end(),
                                     [](const Candidate& a, const Candidate& b) {
                                         return a.score < b.score;
                                     });

        info.rootName = ScaleEngine::getRootNoteNames()[best->rootPitchClass];
        juce::String quality = best->pattern->shortName;
        info.shortName = info.rootName + " " + quality;
        info.chordType = best->pattern->longName;

        // Check if lowest note is different from chord root (Inversion)
        if (best->rootPitchClass != bassPitchClass)
        {
            info.isInversion = true;
            info.fullName = info.shortName + " / " + info.bassName;
        }
        else
        {
            info.isInversion = false;
            info.fullName = info.shortName;
        }
        return info;
    }

    // Fallback: unclassified cluster
    info.rootName = info.bassName;
    info.shortName = info.bassName + " Cluster (" + juce::String ((int) uniquePitchClasses.size()) + ")";
    info.fullName = info.shortName;
    info.chordType = "Complex / Poly-chord";
    return info;
}
