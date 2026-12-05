#pragma once

#include "Calculations.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace studiocalc
{
struct Settings
{
    int tab = 0;
    bool followHost = true;
    double manualBpm = 120.0;
    Meter manualMeter;
    double referenceHz = defaultReferenceHz;
    int pitchTopNote = middleC;
    int firstNote = middleC;
    int secondNote = middleC + 7;
    int transposeFrom = middleC;
    int interval = 7;
    int semitones = 7;
    bool transposeByInterval = true;
    bool ascending = true;

    bool operator==(const Settings& other) const noexcept;
};

constexpr double minManualBpm = 1.0;
constexpr double maxManualBpm = 999.999;
constexpr double minReferenceHz = 1.0;
constexpr double maxReferenceHz = 9999.999;
constexpr int maxManualNumerator = 32;
constexpr int maxManualDenominator = 32;
constexpr int maxNamedInterval = 24;

struct Transport
{
    double bpm = 0.0;
    std::optional<Meter> meter;

    bool operator==(const Transport& other) const noexcept
    {
        return juce::exactlyEqual(bpm, other.bpm) && meter == other.meter;
    }
};

class StudioCalcProcessor final : public juce::AudioProcessor
{
public:
    StudioCalcProcessor();

    const juce::String getName() const override { return "StudioCalc"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsDoublePrecisionProcessing() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    void prepareToPlay(double, int) override { reset(); }
    void releaseResources() override { reset(); }
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    Settings getSettings() const;
    Transport getTransport() const noexcept;

    template <typename Change>
    void changeSettings(Change change)
    {
        {
            const juce::ScopedLock lock(settingsLock);
            const auto previous = settings;
            change(settings);
            if (settings == previous)
                return;
        }
        updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
    }

private:
    void readTransport() noexcept;

    mutable juce::CriticalSection settingsLock;
    Settings settings;
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<std::uint32_t> hostMeter { 0 };
};
}
