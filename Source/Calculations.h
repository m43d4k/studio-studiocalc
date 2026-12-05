#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace studiocalc
{
constexpr int firstMidiNote = 0;
constexpr int lastMidiNote = 127;
constexpr int middleC = 60;
constexpr int referenceMidiNote = 69;
constexpr int notesPerOctave = 12;
constexpr double defaultReferenceHz = 440.0;
constexpr double dottedFactor = 1.5;
constexpr double tripletFactor = 2.0 / 3.0;

struct Meter
{
    int numerator = 4;
    int denominator = 4;

    bool operator==(const Meter& other) const noexcept
    {
        return numerator == other.numerator && denominator == other.denominator;
    }
};

double durationMs(double bpm, double quarterNotes) noexcept;
double frequencyHz(double milliseconds) noexcept;

struct ReverbTimes
{
    double preDelayMs;
    double decayMs;
    double totalMs;
};

ReverbTimes reverbTimes(double totalMs, double preDelayFraction) noexcept;

bool isMidiNote(int midi) noexcept;
std::optional<int> shiftOctave(int midi, bool up) noexcept;
std::string noteName(int midi);
double pitchHz(int midi, double referenceHz) noexcept;

struct IntervalResult
{
    int semitones;
    std::string_view name;
};

struct DirectedIntervals
{
    IntervalResult up;
    IntervalResult down;
};

DirectedIntervals intervalsBetween(int from, int to) noexcept;
}
