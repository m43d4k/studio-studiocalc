#include "Calculations.h"

#include <array>
#include <cmath>

namespace studiocalc
{
double durationMs(double bpm, double quarterNotes) noexcept
{
    return 60000.0 * quarterNotes / bpm;
}

double frequencyHz(double milliseconds) noexcept
{
    return 1000.0 / milliseconds;
}

double periodMs(double hertz) noexcept
{
    return 1000.0 / hertz;
}

double quartersPerBar(Meter meter) noexcept
{
    return 4.0 * meter.numerator / meter.denominator;
}

bool isMidiNote(int midi) noexcept
{
    return midi >= firstMidiNote && midi <= lastMidiNote;
}

std::string noteName(int midi)
{
    static constexpr std::array names { "C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B" };
    if (!isMidiNote(midi))
        return {};

    return names[static_cast<std::size_t>(midi % notesPerOctave)] + std::to_string(midi / notesPerOctave - 2);
}

double pitchHz(int midi, double referenceHz) noexcept
{
    return referenceHz * std::exp2((midi - referenceMidiNote) / static_cast<double>(notesPerOctave));
}

std::string intervalName(int semitones)
{
    static constexpr std::array names {
        "Unison", "Minor 2nd", "Major 2nd", "Minor 3rd", "Major 3rd", "Perfect 4th",
        "Tritone", "Perfect 5th", "Minor 6th", "Major 6th", "Minor 7th", "Major 7th",
        "Octave", "Minor 9th", "Major 9th", "Minor 10th", "Major 10th", "Perfect 11th",
        "Octave + Tritone", "Perfect 12th", "Minor 13th", "Major 13th",
        "Minor 14th", "Major 14th", "Double octave"
    };

    const auto distance = std::abs(static_cast<long long>(semitones));
    if (distance < static_cast<long long>(names.size()))
        return names[static_cast<std::size_t>(distance)];

    auto result = std::to_string(distance / notesPerOctave) + " octaves";
    const auto remainder = static_cast<std::size_t>(distance % notesPerOctave);
    if (remainder != 0)
        result += std::string(" + ") + names[remainder];

    return result;
}

std::optional<int> transpose(int midi, int semitones) noexcept
{
    const auto result = static_cast<long long>(midi) + semitones;
    if (!isMidiNote(midi) || result < firstMidiNote || result > lastMidiNote)
        return std::nullopt;

    return static_cast<int>(result);
}
}
