#include "MidiNoteTracker.h"
#include <algorithm>
#include <cmath>

MidiNoteTracker::MidiNoteTracker()
{
    resetAllNotes();
}

void MidiNoteTracker::resetAllNotes()
{
    for (auto& n : notes)
    {
        n.isDown.store (false, std::memory_order_relaxed);
        n.isSustainHeld.store (false, std::memory_order_relaxed);
        n.velocity.store (0.0f, std::memory_order_relaxed);
        n.visualIntensity = 0.0f;
        n.channelMask.store (0, std::memory_order_relaxed);
    }
    sustainPedalActive.store (false, std::memory_order_relaxed);
    currentPitchBend.store (0.0f, std::memory_order_relaxed);
    currentModWheel.store (0.0f, std::memory_order_relaxed);
    activeChannelsMask.store (0, std::memory_order_relaxed);
    mpeDetected.store (false, std::memory_order_relaxed);
}

void MidiNoteTracker::processMidi (const juce::MidiBuffer& midiMessages, int filterChannel)
{
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        const int channel = msg.getChannel();

        // Channel filter: 0 = Omni (all channels), 1-16 = specific channel
        if (filterChannel > 0 && channel != filterChannel)
            continue;

        midiActivityCounter.fetch_add (1, std::memory_order_relaxed);

        if (msg.isNoteOn())
        {
            const int noteNumber = msg.getNoteNumber();
            const float vel = msg.getFloatVelocity();
            if (noteNumber >= 0 && noteNumber < 128)
            {
                if (vel > 0.0f)
                    handleNoteOn (noteNumber, vel, channel);
                else
                    handleNoteOff (noteNumber, channel);
            }
        }
        else if (msg.isNoteOff())
        {
            const int noteNumber = msg.getNoteNumber();
            if (noteNumber >= 0 && noteNumber < 128)
                handleNoteOff (noteNumber, channel);
        }
        else if (msg.isController())
        {
            const int ctrlNum = msg.getControllerNumber();
            if (ctrlNum == 1) // Modulation Wheel (CC1)
                handleModulationWheel (msg.getControllerValue());
            else if (ctrlNum == 64) // Sustain Pedal (CC64)
                handleSustainPedal (msg.getControllerValue());
            else if (ctrlNum == 120 || ctrlNum == 123) // All Sound/Notes Off
                handleAllNotesOff();
        }
        else if (msg.isPitchWheel())
        {
            handlePitchWheel (msg.getPitchWheelValue());
        }
        else if (msg.isAllNotesOff())
        {
            handleAllNotesOff();
        }
    }
}

void MidiNoteTracker::handleNoteOn (int noteNumber, float velocity, int channel)
{
    auto& n = notes[(size_t) noteNumber];
    const uint32_t chBit = 1u << (channel - 1);

    uint32_t currentMask = n.channelMask.load (std::memory_order_relaxed);
    n.channelMask.store (currentMask | chBit, std::memory_order_relaxed);

    n.velocity.store (velocity, std::memory_order_relaxed);
    n.isDown.store (true, std::memory_order_release);
    n.isSustainHeld.store (false, std::memory_order_relaxed);

    // Track MPE active channels
    uint32_t globalMask = activeChannelsMask.load (std::memory_order_relaxed) | chBit;
    activeChannelsMask.store (globalMask, std::memory_order_relaxed);

    int activeCount = 0;
    for (int i = 1; i < 16; ++i) // channels 2-16 in MPE
    {
        if (globalMask & (1u << i))
            ++activeCount;
    }
    if (activeCount >= mpeChannelCountThreshold)
        mpeDetected.store (true, std::memory_order_relaxed);
}

void MidiNoteTracker::handleNoteOff (int noteNumber, int channel)
{
    auto& n = notes[(size_t) noteNumber];
    const uint32_t chBit = 1u << (channel - 1);

    uint32_t currentMask = n.channelMask.load (std::memory_order_relaxed);
    currentMask &= ~chBit;
    n.channelMask.store (currentMask, std::memory_order_relaxed);

    if (currentMask == 0) // No other channel holding this note
    {
        n.isDown.store (false, std::memory_order_release);

        // If sustain pedal is currently pressed, keep note sustained visually
        if (sustainPedalActive.load (std::memory_order_acquire))
            n.isSustainHeld.store (true, std::memory_order_relaxed);
        else
            n.isSustainHeld.store (false, std::memory_order_relaxed);
    }
}

void MidiNoteTracker::handleSustainPedal (int value)
{
    const bool isPressed = (value >= 64);
    sustainPedalActive.store (isPressed, std::memory_order_release);

    if (!isPressed)
    {
        for (auto& n : notes)
        {
            if (!n.isDown.load (std::memory_order_relaxed))
                n.isSustainHeld.store (false, std::memory_order_relaxed);
        }
    }
}

void MidiNoteTracker::handlePitchWheel (int value)
{
    // MIDI Pitch Wheel is 0..16383, center is 8192
    const float normalized = static_cast<float> (value - 8192) / 8192.0f;
    currentPitchBend.store (std::clamp (normalized, -1.0f, 1.0f), std::memory_order_relaxed);
}

void MidiNoteTracker::handleModulationWheel (int value)
{
    // CC1 is 0..127
    const float normalized = static_cast<float> (value) / 127.0f;
    currentModWheel.store (std::clamp (normalized, 0.0f, 1.0f), std::memory_order_relaxed);
}

void MidiNoteTracker::handleAllNotesOff()
{
    for (auto& n : notes)
    {
        n.isDown.store (false, std::memory_order_relaxed);
        n.isSustainHeld.store (false, std::memory_order_relaxed);
        n.channelMask.store (0, std::memory_order_relaxed);
    }
    activeChannelsMask.store (0, std::memory_order_relaxed);
}

void MidiNoteTracker::setPitchBend (float normalizedValue)
{
    currentPitchBend.store (std::clamp (normalizedValue, -1.0f, 1.0f), std::memory_order_relaxed);
}

void MidiNoteTracker::setModWheel (float normalizedValue)
{
    currentModWheel.store (std::clamp (normalizedValue, 0.0f, 1.0f), std::memory_order_relaxed);
}

void MidiNoteTracker::triggerNoteOn (int noteNumber, float velocity, int channel)
{
    if (noteNumber >= 0 && noteNumber < 128)
        handleNoteOn (noteNumber, velocity, channel);
}

void MidiNoteTracker::triggerNoteOff (int noteNumber, int channel)
{
    if (noteNumber >= 0 && noteNumber < 128)
        handleNoteOff (noteNumber, channel);
}

void MidiNoteTracker::updateVisualDecay (float deltaSeconds)
{
    const float decayRate = 12.0f;
    const float attackRate = 35.0f;

    for (size_t i = 0; i < 128; ++i)
    {
        auto& n = notes[i];
        const bool active = n.isDown.load (std::memory_order_relaxed) ||
                            n.isSustainHeld.load (std::memory_order_relaxed);
        const float target = active ? n.velocity.load (std::memory_order_relaxed) : 0.0f;

        if (target > n.visualIntensity)
            n.visualIntensity += (target - n.visualIntensity) * std::min (1.0f, attackRate * deltaSeconds);
        else
            n.visualIntensity += (target - n.visualIntensity) * std::min (1.0f, decayRate * deltaSeconds);

        if (n.visualIntensity < 0.005f && !active)
            n.visualIntensity = 0.0f;
    }
}

void MidiNoteTracker::getSnapshot (MidiMonitorSnapshot& outSnapshot)
{
    outSnapshot.sustainPedalActive = sustainPedalActive.load (std::memory_order_relaxed);
    outSnapshot.pitchBend = currentPitchBend.load (std::memory_order_relaxed);
    outSnapshot.modWheel = currentModWheel.load (std::memory_order_relaxed);
    outSnapshot.isMpeDetected = mpeDetected.load (std::memory_order_relaxed);

    const uint32_t currentCounter = midiActivityCounter.load (std::memory_order_relaxed);
    outSnapshot.midiActivityPulse = (currentCounter != lastSeenMidiCounter);
    lastSeenMidiCounter = currentCounter;

    int activeCount = 0;
    int lowest = -1;
    int highest = -1;

    for (int i = 0; i < 128; ++i)
    {
        const auto& n = notes[(size_t) i];
        auto& outNote = outSnapshot.notes[i];

        outNote.isDown = n.isDown.load (std::memory_order_relaxed);
        outNote.isSustainHeld = n.isSustainHeld.load (std::memory_order_relaxed);
        outNote.velocity = n.velocity.load (std::memory_order_relaxed);
        outNote.visualIntensity = n.visualIntensity;
        outNote.channelMask = n.channelMask.load (std::memory_order_relaxed);

        if (outNote.isDown || outNote.isSustainHeld)
        {
            ++activeCount;
            if (lowest == -1) lowest = i;
            highest = i;
        }
    }

    outSnapshot.activeNoteCount = activeCount;
    outSnapshot.lowestActiveNote = lowest;
    outSnapshot.highestActiveNote = highest;
}
