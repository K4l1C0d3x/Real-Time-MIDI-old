#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "MidiTypes.h"
#include <array>
#include <atomic>
#include <mutex>

class MidiNoteTracker
{
public:
    MidiNoteTracker();
    ~MidiNoteTracker() = default;

    // Called on audio thread inside processBlock
    void processMidi (const juce::MidiBuffer& midiMessages, int filterChannel = 0);

    // Called on UI thread (e.g. 60 FPS timer)
    void updateVisualDecay (float deltaSeconds);
    void getSnapshot (MidiMonitorSnapshot& outSnapshot);

    // Manual triggers (for UI interaction)
    void triggerNoteOn (int noteNumber, float velocity, int channel = 1);
    void triggerNoteOff (int noteNumber, int channel = 1);
    void setPitchBend (float normalizedValue); // -1.0 to +1.0
    void setModWheel (float normalizedValue);  // 0.0 to 1.0
    void resetAllNotes();

private:
    struct InternalNote
    {
        std::atomic<bool> isDown { false };
        std::atomic<bool> isSustainHeld { false };
        std::atomic<float> velocity { 0.0f };
        float visualIntensity { 0.0f };
        std::atomic<uint32_t> channelMask { 0 };
    };

    std::array<InternalNote, 128> notes;
    std::atomic<bool> sustainPedalActive { false };
    std::atomic<float> currentPitchBend { 0.0f };
    std::atomic<float> currentModWheel { 0.0f };
    std::atomic<uint32_t> midiActivityCounter { 0 };
    uint32_t lastSeenMidiCounter { 0 };
    std::atomic<bool> mpeDetected { false };

    // Active channels mask in current window to detect MPE
    std::atomic<uint32_t> activeChannelsMask { 0 };
    int mpeChannelCountThreshold { 3 };

    std::mutex snapshotMutex;

    void handleNoteOn (int noteNumber, float velocity, int channel);
    void handleNoteOff (int noteNumber, int channel);
    void handleSustainPedal (int value);
    void handlePitchWheel (int value);
    void handleModulationWheel (int value);
    void handleAllNotesOff();
};
