#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <tuple>

namespace studiocalc
{
namespace
{
constexpr auto stateTag = "StudioCalcState";
constexpr int stateVersion = 1;

double readNumber(const juce::XmlElement& xml, const char* attribute, double defaultValue,
                  double minValue, double maxValue)
{
    const auto value = xml.getDoubleAttribute(attribute, defaultValue);
    return std::isfinite(value) && value >= minValue && value <= maxValue ? value : defaultValue;
}

int readInt(const juce::XmlElement& xml, const char* attribute, int defaultValue, int minValue, int maxValue)
{
    const auto value = xml.getIntAttribute(attribute, defaultValue);
    return value >= minValue && value <= maxValue ? value : defaultValue;
}
}

bool Settings::operator==(const Settings& other) const noexcept
{
    const auto fields = [](const Settings& value)
    {
        return std::tie(value.tab, value.followHost, value.manualBpm, value.manualMeter, value.referenceHz,
                        value.pitchTopNote, value.firstNote, value.secondNote, value.transposeFrom,
                        value.interval, value.semitones, value.transposeByInterval, value.ascending);
    };
    return fields(*this) == fields(other);
}

StudioCalcProcessor::StudioCalcProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                     .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    setLatencySamples(0);
}

bool StudioCalcProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return layouts.getMainInputChannelSet() == output
           && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}

void StudioCalcProcessor::reset()
{
    hostMeter.store(0, std::memory_order_relaxed);
    hostBpm.store(0.0, std::memory_order_relaxed);
}

void StudioCalcProcessor::processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&)
{
    readTransport();
}

void StudioCalcProcessor::processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&)
{
    readTransport();
}

void StudioCalcProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    processBlock(buffer, midi);
}

void StudioCalcProcessor::processBlockBypassed(juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midi)
{
    processBlock(buffer, midi);
}

void StudioCalcProcessor::readTransport() noexcept
{
    double bpm = 0.0;
    std::uint32_t meter = 0;

    if (auto* playHead = getPlayHead())
    {
        if (const auto position = playHead->getPosition())
        {
            if (const auto value = position->getBpm(); value && std::isfinite(*value) && *value > 0.0)
                bpm = *value;

            if (const auto value = position->getTimeSignature(); value
                && value->numerator > 0 && value->numerator <= 65535
                && value->denominator > 0 && value->denominator <= 65535)
            {
                meter = (static_cast<std::uint32_t>(value->numerator) << 16)
                        | static_cast<std::uint32_t>(value->denominator);
            }
        }
    }

    hostMeter.store(meter, std::memory_order_relaxed);
    hostBpm.store(bpm, std::memory_order_relaxed);
}

Settings StudioCalcProcessor::getSettings() const
{
    const juce::ScopedLock lock(settingsLock);
    return settings;
}

Transport StudioCalcProcessor::getTransport() const noexcept
{
    const auto meter = hostMeter.load(std::memory_order_relaxed);
    Transport result { hostBpm.load(std::memory_order_relaxed), std::nullopt };
    if (meter != 0)
        result.meter = Meter { static_cast<int>(meter >> 16), static_cast<int>(meter & 0xffff) };

    return result;
}

juce::AudioProcessorEditor* StudioCalcProcessor::createEditor()
{
    return new StudioCalcEditor(*this);
}

void StudioCalcProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    const auto saved = getSettings();
    juce::XmlElement xml(stateTag);
    xml.setAttribute("version", stateVersion);
    xml.setAttribute("tab", saved.tab);
    xml.setAttribute("followHost", saved.followHost);
    xml.setAttribute("bpm", saved.manualBpm);
    xml.setAttribute("meterNumerator", saved.manualMeter.numerator);
    xml.setAttribute("meterDenominator", saved.manualMeter.denominator);
    xml.setAttribute("referenceHz", saved.referenceHz);
    xml.setAttribute("pitchTopNote", saved.pitchTopNote);
    xml.setAttribute("firstNote", saved.firstNote);
    xml.setAttribute("secondNote", saved.secondNote);
    xml.setAttribute("transposeFrom", saved.transposeFrom);
    xml.setAttribute("interval", saved.interval);
    xml.setAttribute("semitones", saved.semitones);
    xml.setAttribute("transposeByInterval", saved.transposeByInterval);
    xml.setAttribute("ascending", saved.ascending);
    copyXmlToBinary(xml, dest);
}

void StudioCalcProcessor::setStateInformation(const void* data, int size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName(stateTag) || xml->getIntAttribute("version") != stateVersion)
        return;

    Settings restored;
    restored.tab = readInt(*xml, "tab", restored.tab, 0, 2);
    restored.followHost = xml->getBoolAttribute("followHost", restored.followHost);
    restored.manualBpm = readNumber(*xml, "bpm", restored.manualBpm, minManualBpm, maxManualBpm);
    restored.manualMeter.numerator = readInt(*xml, "meterNumerator", restored.manualMeter.numerator,
                                            1, maxManualNumerator);
    const auto denominator = readInt(*xml, "meterDenominator", restored.manualMeter.denominator,
                                     1, maxManualDenominator);
    if ((denominator & (denominator - 1)) == 0)
        restored.manualMeter.denominator = denominator;
    restored.referenceHz = readNumber(*xml, "referenceHz", restored.referenceHz, minReferenceHz, maxReferenceHz);

    // Older projects stored a Yamaha octave instead of the first visible MIDI note.
    constexpr int lowestOctave = -2;
    const auto legacyOctave = readInt(*xml, "octave", 3, lowestOctave, 8);
    const auto legacyTopNote = firstMidiNote + (legacyOctave - lowestOctave) * notesPerOctave;
    restored.pitchTopNote = readInt(*xml, "pitchTopNote", legacyTopNote, firstMidiNote, lastMidiNote);
    restored.firstNote = readInt(*xml, "firstNote", restored.firstNote, firstMidiNote, lastMidiNote);
    restored.secondNote = readInt(*xml, "secondNote", restored.secondNote, firstMidiNote, lastMidiNote);
    restored.transposeFrom = readInt(*xml, "transposeFrom", restored.transposeFrom, firstMidiNote, lastMidiNote);
    restored.interval = readInt(*xml, "interval", restored.interval, 0, maxNamedInterval);
    restored.semitones = readInt(*xml, "semitones", restored.semitones, 0, lastMidiNote);
    restored.transposeByInterval = xml->getBoolAttribute("transposeByInterval", restored.transposeByInterval);
    restored.ascending = xml->getBoolAttribute("ascending", restored.ascending);

    const juce::ScopedLock lock(settingsLock);
    settings = restored;
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new studiocalc::StudioCalcProcessor();
}
