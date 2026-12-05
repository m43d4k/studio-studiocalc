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

ReverbTimes reverbTimes(double totalMs, double preDelayFraction) noexcept
{
    const auto preDelayMs = totalMs * preDelayFraction;
    return { preDelayMs, totalMs - preDelayMs, totalMs };
}

bool isMidiNote(int midi) noexcept
{
    return midi >= firstMidiNote && midi <= lastMidiNote;
}

std::optional<int> shiftOctave(int midi, bool up) noexcept
{
    if (!isMidiNote(midi))
        return std::nullopt;

    const auto shifted = midi + (up ? notesPerOctave : -notesPerOctave);
    return isMidiNote(shifted) ? std::optional<int>(shifted) : std::nullopt;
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

DirectedIntervals intervalsBetween(int from, int to) noexcept
{
    static constexpr std::array<std::string_view, notesPerOctave> names {
        "Unison", "Minor 2nd", "Major 2nd", "Minor 3rd", "Major 3rd", "Perfect 4th",
        "Tritone (aug. 4th / dim. 5th)", "Perfect 5th", "Minor 6th", "Major 6th", "Minor 7th", "Major 7th"
    };

    const auto up = (to - from + notesPerOctave) % notesPerOctave;
    const auto down = (from - to + notesPerOctave) % notesPerOctave;
    return { { up, names[static_cast<std::size_t>(up)] },
             { -down, names[static_cast<std::size_t>(down)] } };
}
}
