#pragma once

#include <cstdint>
#include <atomic>

struct NoteVisualState
{
    bool isDown { false };
    bool isSustainHeld { false };
    float velocity { 0.0f };
    float visualIntensity { 0.0f }; // 0.0 to 1.0 smooth decay
    uint32_t channelMask { 0 };     // Bitmask of channels pressing this note
};

struct MidiMonitorSnapshot
{
    NoteVisualState notes[128];
    bool sustainPedalActive { false };
    float pitchBend { 0.0f };       // -1.0 to +1.0
    float modWheel { 0.0f };        // 0.0 to 1.0 (CC1)
    bool midiActivityPulse { false };
    bool isMpeDetected { false };
    int activeNoteCount { 0 };
    int lowestActiveNote { -1 };
    int highestActiveNote { -1 };
};
