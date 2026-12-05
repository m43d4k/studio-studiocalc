#include "Calculations.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
void expect(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void near(double actual, double expected, const char* message)
{
    expect(std::abs(actual - expected) < 0.000001, message);
}
}

int main()
{
    using namespace studiocalc;

    near(durationMs(120.0, 1.0), 500.0, "A quarter note at 120 BPM is 500 ms");
    near(durationMs(120.0, 0.5 * dottedFactor), 375.0, "A dotted eighth is 375 ms");
    near(durationMs(120.0, tripletFactor), 1000.0 / 3.0, "A quarter triplet is 333.333 ms");
    near(frequencyHz(500.0), 2.0, "A 500 ms cycle is 2 Hz");
    near(durationMs(120.0, quartersPerBar({ 6, 8 })), 1500.0, "6/8 has three quarter notes");
    near(durationMs(120.0, quartersPerBar({ 4, 4 })), 2000.0, "4/4 has four quarter notes");

    expect(noteName(0) == "C-2", "MIDI 0 is C-2");
    expect(noteName(60) == "C3", "Yamaha middle C is C3");
    expect(noteName(69) == "A3", "MIDI 69 is A3");
    expect(noteName(127) == "G8", "MIDI 127 is G8");
    expect(noteName(128).empty(), "Notes past the MIDI range have no name");
    near(pitchHz(69, 442.0), 442.0, "The reference pitch is adjustable");
    near(pitchHz(81, 440.0), 880.0, "An octave above A3 doubles the frequency");
    near(pitchHz(60, 440.0), 261.625565, "MIDI 60 at A3 = 440 Hz is 261.626 Hz");
    near(periodMs(pitchHz(69, 440.0)), 1000.0 / 440.0, "A3 has a 2.273 ms period");

    const auto cToG = intervalsBetween(0, 7);
    expect(cToG.up.semitones == 7 && cToG.up.name == "Perfect 5th",
           "C to G up is seven semitones and a perfect fifth");
    expect(cToG.down.semitones == -5 && cToG.down.name == "Perfect 4th",
           "C to G down is five semitones and a perfect fourth");

    const auto bToC = intervalsBetween(11, 0);
    expect(bToC.up.semitones == 1 && bToC.up.name == "Minor 2nd",
           "B to C up wraps by one semitone");
    expect(bToC.down.semitones == -11 && bToC.down.name == "Major 7th",
           "B to C down is eleven semitones");

    const auto same = intervalsBetween(7, 7);
    expect(same.up.semitones == 0 && same.down.semitones == 0
               && same.up.name == "Unison" && same.down.name == "Unison",
           "Matching notes have zero distance in both directions");

    const auto tritone = intervalsBetween(0, 6);
    expect(tritone.up.semitones == 6 && tritone.down.semitones == -6
               && tritone.up.name == tritone.down.name,
           "A tritone has the same size and name in both directions");
}
