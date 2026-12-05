#include "CalculatorViews.h"
#include "EditorColours.h"

#include <array>
#include <cmath>
#include <initializer_list>
#include <vector>

namespace studiocalc
{
namespace
{
using juce::Colour;
using juce::ComboBox;
using juce::Graphics;
using juce::Label;
using juce::Rectangle;
using juce::Slider;
using juce::String;
using juce::TextButton;
using juce::dontSendNotification;

const auto unavailable = String::fromUTF8("—");
constexpr int headingHeight = 26;
constexpr int gap = 12;

String decimal(double value)
{
    return String(value, 3);
}

void setupLabel(Label& label, const String& title, float size = 13.0f, Colour colour = colours::secondary)
{
    label.setText(title, dontSendNotification);
    label.setFont(juce::FontOptions(size));
    label.setColour(Label::textColourId, colour);
    label.setBorderSize({});
}

void setupNumber(Slider& slider, const String& name, double min, double max, double step)
{
    slider.setName(name);
    slider.setTitle(name);
    slider.setSliderStyle(Slider::IncDecButtons);
    slider.setTextBoxStyle(Slider::TextBoxLeft, false, 76, 30);
    slider.setRange(min, max, step);
    slider.setScrollWheelEnabled(false);
}

class ResultCell final : public TextButton
{
public:
    explicit ResultCell(const CopyValue& copyHandler)
    {
        onClick = [this, copyHandler] { copyHandler(copyText); };
    }

    void setResult(const String& display, const String& copy)
    {
        setButtonText(display);
        copyText = copy;
        setEnabled(copy.isNotEmpty());
        setTooltip(copy.isNotEmpty() ? "Copy " + copy : String());
    }

    void paintButton(Graphics& g, bool highlighted, bool down) override
    {
        const auto active = isEnabled() && (highlighted || down || hasKeyboardFocus(false));
        if (active)
        {
            g.setColour(colours::accent.withAlpha(down ? 0.24f : 0.12f));
            g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 4.0f);
        }

        g.setColour(isEnabled() ? colours::accent : colours::secondary);
        g.setFont(juce::FontOptions(14.0f, isEnabled() ? juce::Font::bold : juce::Font::plain));
        g.drawFittedText(getButtonText(), getLocalBounds().reduced(7, 0),
                         juce::Justification::centredLeft, 1);
    }

private:
    String copyText;
};

struct Column
{
    String label;
    int width;
};

class DataTable final : public juce::Component
{
public:
    DataTable(std::initializer_list<Column> columnList, int rows, const CopyValue& copy)
        : columns(columnList), rowCount(rows)
    {
        for (std::size_t i = 0; i < columns.size() * static_cast<std::size_t>(rowCount); ++i)
        {
            auto cell = std::make_unique<ResultCell>(copy);
            cell->setClickingTogglesState(false);
            addAndMakeVisible(*cell);
            cells.push_back(std::move(cell));
        }
    }

    void set(int row, int column, const String& display, bool copyable = false)
    {
        const auto index = static_cast<std::size_t>(column);
        auto& cell = *cells[static_cast<std::size_t>(row) * columns.size() + index];
        cell.setTitle(columns[index].label + " " + display);
        cell.setResult(display, copyable ? display : String());
    }

    void setNumber(int row, int column, double number)
    {
        const auto valid = std::isfinite(number) && number > 0.0;
        set(row, column, valid ? decimal(number) : unavailable, valid);
    }

    void resized() override
    {
        for (int row = 0; row < rowCount; ++row)
        {
            const auto area = getRowBounds(row);
            for (std::size_t col = 0; col < columns.size(); ++col)
                cells[static_cast<std::size_t>(row) * columns.size() + col]->setBounds(getColumnBounds(area, col));
        }
    }

    void paint(Graphics& g) override
    {
        g.setColour(colours::panel);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
        g.setColour(colours::alternate);
        for (int row = 1; row < rowCount; row += 2)
            g.fillRect(getRowBounds(row).reduced(1, 0));

        g.setColour(colours::outline);
        g.drawHorizontalLine(headingHeight - 1, 1.0f, static_cast<float>(getWidth() - 1));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 8.0f, 1.0f);

        g.setColour(colours::secondary);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        auto heading = getLocalBounds().removeFromTop(headingHeight);
        for (std::size_t col = 0; col < columns.size(); ++col)
            g.drawFittedText(columns[col].label, getColumnBounds(heading, col).reduced(7, 0),
                             juce::Justification::centredLeft, 1);
    }

private:
    Rectangle<int> getRowBounds(int row) const
    {
        auto available = getLocalBounds().withTrimmedTop(headingHeight).withTrimmedBottom(1);
        const auto start = row * available.getHeight() / rowCount;
        const auto end = (row + 1) * available.getHeight() / rowCount;
        return { available.getX(), available.getY() + start, available.getWidth(), end - start };
    }

    Rectangle<int> getColumnBounds(Rectangle<int> area, std::size_t col) const
    {
        area.reduce(7, 0);
        int total = 0;
        int before = 0;
        for (std::size_t index = 0; index < columns.size(); ++index)
        {
            total += columns[index].width;
            if (index < col)
                before += columns[index].width;
        }
        const auto start = before * area.getWidth() / total;
        const auto end = (before + columns[col].width) * area.getWidth() / total;
        return { area.getX() + start, area.getY(), end - start, area.getHeight() };
    }

    const std::vector<Column> columns;
    const int rowCount;
    std::vector<std::unique_ptr<ResultCell>> cells;
};

class LabeledControl final : public juce::Component
{
public:
    LabeledControl(const String& name, juce::Component& control) : field(control)
    {
        setupLabel(label, name);
        field.setTitle(name);
        addAndMakeVisible(label);
        addAndMakeVisible(field);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        label.setBounds(area.removeFromTop(20));
        field.setBounds(area.removeFromTop(30));
    }

private:
    Label label;
    juce::Component& field;
};

struct DurationValue
{
    const char* name;
    double length;
    bool inBars = false;
};

class TimeView final : public CalculatorView
{
public:
    TimeView(StudioCalcProcessor& owner, const CopyValue& copy)
        : processor(owner),
          sourceField("Tempo source", source), bpmField("Manual BPM", bpm),
          numeratorField("Manual beats", numerator), denominatorField("Beat unit", denominator),
          notes({ { "Note", 70 }, { "Straight ms", 105 }, { "Dotted ms", 105 },
                  { "Triplet ms", 105 }, { "Straight Hz", 105 }, { "Dotted Hz", 105 }, { "Triplet Hz", 105 } },
                static_cast<int>(noteValues.size()), copy),
          reverb({ { "Pre-delay", 85 }, { "ms", 105 }, { "Decay", 85 }, { "ms", 105 } }, 4, copy),
          bars({ { "Bars", 72 }, { "ms", 136 } }, 4, copy)
    {
        source.addItem("Host", 1);
        source.addItem("Manual", 2);
        setupNumber(bpm, "Manual BPM", minManualBpm, maxManualBpm, 0.001);
        for (int count = 1; count <= maxManualNumerator; ++count)
            numerator.addItem(String(count), count);
        for (int unit = 1; unit <= maxManualDenominator; unit *= 2)
            denominator.addItem("1/" + String(unit), unit);

        source.onChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.followHost = source.getSelectedId() == 1; });
        };
        bpm.onValueChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.manualBpm = bpm.getValue(); });
        };
        numerator.onChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.manualMeter.numerator = numerator.getSelectedId(); });
        };
        denominator.onChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.manualMeter.denominator = denominator.getSelectedId(); });
        };

        setupLabel(status, {}, 13.0f, colours::text);
        setupLabel(noteTitle, "Note lengths and LFO rates", 16.0f, colours::text);
        setupLabel(reverbTitle, "Reverb timing", 16.0f, colours::text);
        setupLabel(barsTitle, "Bar lengths", 16.0f, colours::text);

        for (auto* component : std::initializer_list<juce::Component*> {
                 &sourceField, &bpmField, &numeratorField, &denominatorField, &status,
                 &noteTitle, &notes, &reverbTitle, &reverb, &barsTitle, &bars })
            addAndMakeVisible(*component);

        for (std::size_t row = 0; row < noteValues.size(); ++row)
            notes.set(static_cast<int>(row), 0, noteValues[row].name);
        for (std::size_t row = 0; row < preDelays.size(); ++row)
        {
            reverb.set(static_cast<int>(row), 0, preDelays[row].name);
            reverb.set(static_cast<int>(row), 2, decays[row].name);
            bars.set(static_cast<int>(row), 0, barValues[row].name);
        }
    }

    void refresh(const Settings& options, const Transport& transport) override
    {
        const bool usingHostMeter = options.followHost && transport.meter.has_value();
        const Meter meter = usingHostMeter ? *transport.meter : options.manualMeter;
        const double activeBpm = options.followHost ? transport.bpm : options.manualBpm;
        source.setSelectedId(options.followHost ? 1 : 2, dontSendNotification);
        bpm.setValue(options.manualBpm, dontSendNotification);
        bpm.setEnabled(!options.followHost);
        numerator.setSelectedId(options.manualMeter.numerator, dontSendNotification);
        denominator.setSelectedId(options.manualMeter.denominator, dontSendNotification);
        numerator.setEnabled(!usingHostMeter);
        denominator.setEnabled(!usingHostMeter);

        const auto tempoText = activeBpm > 0.0 ? decimal(activeBpm) + " BPM" : String("Waiting for host tempo");
        const auto meterText = String(meter.numerator) + "/" + String(meter.denominator)
                               + (usingHostMeter ? " host meter" : " manual meter");
        status.setText(tempoText + "   /   " + meterText, dontSendNotification);

        const auto length = [activeBpm](double quarters)
        {
            return activeBpm > 0.0 ? durationMs(activeBpm, quarters) : 0.0;
        };
        for (std::size_t row = 0; row < noteValues.size(); ++row)
        {
            const auto quarters = noteValues[row].length;
            const std::array factors { 1.0, dottedFactor, tripletFactor };
            for (std::size_t type = 0; type < factors.size(); ++type)
            {
                const auto ms = length(quarters * factors[type]);
                notes.setNumber(static_cast<int>(row), static_cast<int>(type) + 1, ms);
                notes.setNumber(static_cast<int>(row), static_cast<int>(type) + 4, ms > 0.0 ? frequencyHz(ms) : 0.0);
            }
        }

        const auto bar = quartersPerBar(meter);
        for (std::size_t row = 0; row < preDelays.size(); ++row)
        {
            reverb.setNumber(static_cast<int>(row), 1, length(preDelays[row].length));
            const auto& decay = decays[row];
            reverb.setNumber(static_cast<int>(row), 3, length(decay.inBars ? decay.length * bar : decay.length));
            bars.setNumber(static_cast<int>(row), 1, length(barValues[row].length * bar));
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        auto controls = area.removeFromTop(52);
        sourceField.setBounds(controls.removeFromLeft(118));
        controls.removeFromLeft(gap);
        bpmField.setBounds(controls.removeFromLeft(128));
        controls.removeFromLeft(gap);
        numeratorField.setBounds(controls.removeFromLeft(74));
        controls.removeFromLeft(6);
        denominatorField.setBounds(controls.removeFromLeft(82));
        status.setBounds(area.removeFromTop(25));
        area.removeFromTop(5);
        noteTitle.setBounds(area.removeFromTop(24));
        notes.setBounds(area.removeFromTop(235));
        area.removeFromTop(gap);

        auto left = area.removeFromLeft((area.getWidth() - gap) * 5 / 8);
        area.removeFromLeft(gap);
        reverbTitle.setBounds(left.removeFromTop(24));
        reverb.setBounds(left);
        barsTitle.setBounds(area.removeFromTop(24));
        bars.setBounds(area);
    }

private:
    static constexpr std::array<DurationValue, 7> noteValues {{
        { "1/1", 4.0 }, { "1/2", 2.0 }, { "1/4", 1.0 }, { "1/8", 0.5 },
        { "1/16", 0.25 }, { "1/32", 0.125 }, { "1/64", 0.0625 }
    }};
    static constexpr std::array<DurationValue, 4> preDelays {{
        { "1/128", 0.03125 }, { "1/64", 0.0625 }, { "1/32", 0.125 }, { "1/16", 0.25 }
    }};
    static constexpr std::array<DurationValue, 4> decays {{
        { "1/4", 1.0 }, { "1/2", 2.0 }, { "1/1", 4.0 }, { "2 bars", 2.0, true }
    }};
    static constexpr std::array<DurationValue, 4> barValues {{
        { "1/2", 0.5 }, { "1", 1.0 }, { "2", 2.0 }, { "4", 4.0 }
    }};

    StudioCalcProcessor& processor;
    ComboBox source, numerator, denominator;
    Slider bpm;
    LabeledControl sourceField, bpmField, numeratorField, denominatorField;
    Label status, noteTitle, reverbTitle, barsTitle;
    DataTable notes, reverb, bars;
};

class PitchView final : public CalculatorView, private juce::TableListBoxModel
{
public:
    PitchView(StudioCalcProcessor& owner, const CopyValue& copy)
        : processor(owner), copyResult(copy), referenceField("A3 reference (Hz)", reference),
          notes("MIDI notes")
    {
        setupNumber(reference, "A3 reference frequency in hertz", minReferenceHz, maxReferenceHz, 0.001);
        setupLabel(convention, "Yamaha notation (MIDI 60 = C3)");
        convention.setJustificationType(juce::Justification::centredRight);
        reference.onValueChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.referenceHz = reference.getValue(); });
        };

        auto& header = notes.getHeader();
        for (std::size_t index = 0; index < columnNames.size(); ++index)
            header.addColumn(columnNames[index], static_cast<int>(index) + 1, 100, 30, -1,
                             juce::TableHeaderComponent::visible);
        header.setColour(juce::TableHeaderComponent::backgroundColourId, colours::panel);
        header.setColour(juce::TableHeaderComponent::textColourId, colours::secondary);
        header.setColour(juce::TableHeaderComponent::outlineColourId, colours::outline);
        notes.setHeaderHeight(headingHeight);
        notes.setRowHeight(28);
        notes.setOutlineThickness(1);
        notes.setColour(juce::ListBox::backgroundColourId, colours::panel);
        notes.setColour(juce::ListBox::outlineColourId, colours::outline);
        notes.getViewport()->setScrollBarsShown(true, false, false, false);
        notes.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, colours::secondary);
        notes.setModel(this);

        for (auto* component : std::initializer_list<juce::Component*> { &referenceField, &convention, &notes })
            addAndMakeVisible(*component);
    }

    ~PitchView() override { notes.setModel(nullptr); }

    void refresh(const Settings& options, const Transport&) override
    {
        const juce::ScopedValueSetter<bool> ignoreScroll(adjustingViewport, true);
        reference.setValue(options.referenceHz, dontSendNotification);
        if (!juce::exactlyEqual(displayedReferenceHz, options.referenceHz))
        {
            displayedReferenceHz = options.referenceHz;
            notes.updateContent();
        }
        if (lastTopNote != options.pitchTopNote)
        {
            notes.getViewport()->setViewPosition(0, (options.pitchTopNote - firstMidiNote) * notes.getRowHeight());
            lastTopNote = options.pitchTopNote;
        }
    }

    void resized() override
    {
        const juce::ScopedValueSetter<bool> ignoreScroll(adjustingViewport, true);
        auto area = getLocalBounds();
        auto controls = area.removeFromTop(52);
        referenceField.setBounds(controls.removeFromLeft(145));
        convention.setBounds(controls.withTrimmedTop(20));
        area.removeFromTop(gap);
        notes.setBounds(area);

        const auto tableWidth = notes.getViewport()->getMaximumVisibleWidth();
        auto& header = notes.getHeader();
        header.setColumnWidth(1, tableWidth / 5);
        header.setColumnWidth(2, tableWidth / 5);
        header.setColumnWidth(3, tableWidth * 3 / 10);
        header.setColumnWidth(4, tableWidth - header.getColumnWidth(1)
                                            - header.getColumnWidth(2) - header.getColumnWidth(3));
    }

private:
    int getNumRows() override { return lastMidiNote - firstMidiNote + 1; }

    void paintRowBackground(Graphics& g, int row, int width, int, bool selected) override
    {
        g.fillAll(selected ? colours::outline : row % 2 == 0 ? colours::panel : colours::alternate);
        if (row > 0 && row % notesPerOctave == 0)
        {
            g.setColour(colours::outline);
            g.drawHorizontalLine(0, 0.0f, static_cast<float>(width));
        }
    }

    void paintCell(Graphics&, int, int, int, int, bool) override {}

    juce::Component* refreshComponentForCell(int row, int columnId, bool, juce::Component* existing) override
    {
        auto* cell = static_cast<ResultCell*>(existing);
        if (cell == nullptr)
            cell = new ResultCell(copyResult);

        const auto midi = firstMidiNote + row;
        const auto hz = pitchHz(midi, displayedReferenceHz);
        const auto index = static_cast<std::size_t>(columnId - 1);
        const std::array values { String(noteName(midi)), String(midi), decimal(hz), decimal(periodMs(hz)) };
        cell->setTitle(String(columnNames[index]) + " " + values[index]);
        cell->setResult(values[index], values[index]);
        return cell;
    }

    void listWasScrolled() override
    {
        if (adjustingViewport || !lastTopNote)
            return;

        const auto topNote = firstMidiNote + notes.getViewport()->getViewPositionY() / notes.getRowHeight();
        if (lastTopNote != topNote)
        {
            lastTopNote = topNote;
            processor.changeSettings([topNote](auto& value) { value.pitchTopNote = topNote; });
        }
    }

    static constexpr std::array columnNames { "Note", "MIDI", "Frequency (Hz)", "Period (ms)" };
    StudioCalcProcessor& processor;
    CopyValue copyResult;
    double displayedReferenceHz = defaultReferenceHz;
    std::optional<int> lastTopNote;
    bool adjustingViewport = false;
    Slider reference;
    LabeledControl referenceField;
    Label convention;
    juce::TableListBox notes;
};

void populateNotePicker(ComboBox& notes)
{
    for (int midi = firstMidiNote; midi <= lastMidiNote; ++midi)
    {
        const auto name = String(noteName(midi));
        notes.addItem(name + "  /  " + String(midi), midi + 1);
    }
}

class IntervalView final : public CalculatorView
{
public:
    IntervalView(StudioCalcProcessor& owner, const CopyValue& copy)
        : processor(owner), firstField("From", first), secondField("To", second),
          baseField("From", base), modeField("Transpose by", mode), directionField("Direction", direction),
          intervalField("Interval", interval), stepsField("Semitones", steps),
          measured({ { "Interval", 152 }, { "Semitones", 78 }, { "Direction", 82 } }, 1, copy),
          transposed({ { "Note", 85 }, { "MIDI", 65 }, { "Interval", 155 }, { "Semitones", 90 } }, 1, copy),
          referenceLow({ { "Interval", 150 }, { "Semitones", 65 } }, 7, copy),
          referenceHigh({ { "Interval", 150 }, { "Semitones", 65 } }, 6, copy)
    {
        for (auto* picker : { &first, &second, &base })
            populateNotePicker(*picker);
        for (int distance = 0; distance <= maxNamedInterval; ++distance)
            interval.addItem(String(intervalName(distance)), distance + 1);

        mode.addItem("Interval", 1);
        mode.addItem("Semitones", 2);
        direction.addItem("Up", 1);
        direction.addItem("Down", 2);
        setupNumber(steps, "Semitones", 0, lastMidiNote, 1);

        const auto bindNote = [this](ComboBox& picker, int Settings::* field)
        {
            auto* control = &picker;
            picker.onChange = [this, control, field]
            {
                processor.changeSettings([control, field](auto& value) { value.*field = control->getSelectedId() - 1; });
            };
        };
        bindNote(first, &Settings::firstNote);
        bindNote(second, &Settings::secondNote);
        bindNote(base, &Settings::transposeFrom);
        bindNote(interval, &Settings::interval);

        mode.onChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.transposeByInterval = mode.getSelectedId() == 1; });
        };
        direction.onChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.ascending = direction.getSelectedId() == 1; });
        };
        steps.onValueChange = [this]
        {
            processor.changeSettings([this](auto& value) { value.semitones = static_cast<int>(steps.getValue()); });
        };

        setupLabel(measureTitle, "Measure an interval", 16.0f, colours::text);
        setupLabel(transposeTitle, "Transpose a note", 16.0f, colours::text);
        setupLabel(referenceTitle, "Interval reference", 16.0f, colours::text);

        for (auto* component : std::initializer_list<juce::Component*> {
                 &measureTitle, &firstField, &secondField, &measured, &transposeTitle, &baseField,
                 &modeField, &directionField, &intervalField, &stepsField, &transposed,
                 &referenceTitle, &referenceLow, &referenceHigh })
            addAndMakeVisible(*component);

        for (int distance = 0; distance <= notesPerOctave; ++distance)
        {
            auto& table = distance <= 6 ? referenceLow : referenceHigh;
            const auto row = distance <= 6 ? distance : distance - 7;
            table.set(row, 0, String(intervalName(distance)), true);
            table.set(row, 1, String(distance), true);
        }
    }

    void refresh(const Settings& options, const Transport&) override
    {
        first.setSelectedId(options.firstNote + 1, dontSendNotification);
        second.setSelectedId(options.secondNote + 1, dontSendNotification);
        base.setSelectedId(options.transposeFrom + 1, dontSendNotification);
        interval.setSelectedId(options.interval + 1, dontSendNotification);
        steps.setValue(options.semitones, dontSendNotification);
        mode.setSelectedId(options.transposeByInterval ? 1 : 2, dontSendNotification);
        direction.setSelectedId(options.ascending ? 1 : 2, dontSendNotification);
        intervalField.setVisible(options.transposeByInterval);
        stepsField.setVisible(!options.transposeByInterval);

        const auto difference = options.secondNote - options.firstNote;
        measured.set(0, 0, intervalName(difference), true);
        measured.set(0, 1, String(difference), true);
        measured.set(0, 2, difference > 0 ? "Up" : difference < 0 ? "Down" : unavailable);

        const auto distance = options.transposeByInterval ? options.interval : options.semitones;
        const auto shift = options.ascending ? distance : -distance;
        const auto midi = transpose(options.transposeFrom, shift);
        transposed.set(0, 0, midi ? String(noteName(*midi)) : String("Out of MIDI range"), midi.has_value());
        transposed.set(0, 1, midi ? String(*midi) : unavailable, midi.has_value());
        transposed.set(0, 2, intervalName(shift), true);
        transposed.set(0, 3, String(shift), true);
    }

    void resized() override
    {
        auto area = getLocalBounds();

        measureTitle.setBounds(area.removeFromTop(24));
        auto measureFields = area.removeFromTop(52);
        firstField.setBounds(measureFields.removeFromLeft(138));
        measureFields.removeFromLeft(gap);
        secondField.setBounds(measureFields.removeFromLeft(138));
        area.removeFromTop(6);
        measured.setBounds(area.removeFromTop(56));
        area.removeFromTop(gap);

        transposeTitle.setBounds(area.removeFromTop(24));
        auto transposeFields = area.removeFromTop(52);
        baseField.setBounds(transposeFields.removeFromLeft(138));
        transposeFields.removeFromLeft(gap);
        modeField.setBounds(transposeFields.removeFromLeft(123));
        transposeFields.removeFromLeft(gap);
        directionField.setBounds(transposeFields.removeFromLeft(92));
        transposeFields.removeFromLeft(gap);
        const auto input = transposeFields.removeFromLeft(177);
        intervalField.setBounds(input);
        stepsField.setBounds(input);
        area.removeFromTop(6);
        transposed.setBounds(area.removeFromTop(56));
        area.removeFromTop(gap);

        referenceTitle.setBounds(area.removeFromTop(24));
        referenceLow.setBounds(area.removeFromLeft((area.getWidth() - gap) / 2));
        area.removeFromLeft(gap);
        referenceHigh.setBounds(area);
    }

private:
    StudioCalcProcessor& processor;
    ComboBox first, second, base, mode, direction, interval;
    Slider steps;
    LabeledControl firstField, secondField, baseField, modeField, directionField, intervalField, stepsField;
    Label measureTitle, transposeTitle, referenceTitle;
    DataTable measured, transposed, referenceLow, referenceHigh;
};
}

std::unique_ptr<CalculatorView> createTimeView(StudioCalcProcessor& processor, CopyValue copy)
{
    return std::make_unique<TimeView>(processor, copy);
}

std::unique_ptr<CalculatorView> createPitchView(StudioCalcProcessor& processor, CopyValue copy)
{
    return std::make_unique<PitchView>(processor, copy);
}

std::unique_ptr<CalculatorView> createIntervalView(StudioCalcProcessor& processor, CopyValue copy)
{
    return std::make_unique<IntervalView>(processor, copy);
}
}
