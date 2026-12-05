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

String formatReverbMs(double milliseconds)
{
    double wholeMs = 0.0;
    const auto fractionalMs = std::modf(milliseconds, &wholeMs);
    const auto hundredths = std::floor(fractionalMs * 100.0);
    // Match the reference by rounding exact halfway values up.
    const auto roundUp = std::fma(fractionalMs, 100.0, -(hundredths + 0.5)) >= 0.0;
    return String(wholeMs + (hundredths + (roundUp ? 1.0 : 0.0)) / 100.0, 2);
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

    void setNumber(int row, int column, double number, String (*format)(double) = decimal)
    {
        const auto valid = std::isfinite(number) && number > 0.0;
        set(row, column, valid ? format(number) : unavailable, valid);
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
};

struct ReverbPreset
{
    const char* label;
    double quarterNotes;
    double preDelayFraction;
};

class TimeView final : public CalculatorView
{
public:
    TimeView(StudioCalcProcessor& owner, const CopyValue& copy)
        : processor(owner),
          noteLengths({ { "Note", 110 }, { "Straight (ms)", 150 }, { "Dotted (ms)", 150 }, { "Triplet (ms)", 150 } },
                      static_cast<int>(noteValues.size()), copy),
          lfoRates({ { "Note", 110 }, { "Straight (Hz)", 150 }, { "Dotted (Hz)", 150 }, { "Triplet (Hz)", 150 } },
                   static_cast<int>(noteValues.size()), copy),
          reverb({ { "Size", 180 }, { "Pre-delay (ms)", 125 }, { "Decay (ms)", 125 }, { "Total (ms)", 125 } },
                 static_cast<int>(reverbPresets.size()), copy)
    {
        for (auto* tab : { &noteLengthsTab, &lfoRatesTab })
        {
            tab->setTitle(tab->getButtonText() + " tab");
            tab->setToggleable(true);
        }
        noteLengthsTab.onClick = [this] { selectNoteTable(false); };
        lfoRatesTab.onClick = [this] { selectNoteTable(true); };

        setupLabel(status, {}, 14.0f, colours::text);
        setupLabel(reverbTitle, "Reverb timing", 16.0f, colours::text);

        for (auto* component : std::initializer_list<juce::Component*> {
                 &status, &noteLengthsTab, &lfoRatesTab, &noteLengths, &reverbTitle, &reverb })
            addAndMakeVisible(*component);
        addChildComponent(lfoRates);

        for (std::size_t row = 0; row < noteValues.size(); ++row)
        {
            noteLengths.set(static_cast<int>(row), 0, noteValues[row].name);
            lfoRates.set(static_cast<int>(row), 0, noteValues[row].name);
        }
        for (std::size_t row = 0; row < reverbPresets.size(); ++row)
            reverb.set(static_cast<int>(row), 0, reverbPresets[row].label);
    }

    void refresh(const Settings& options, const Transport& transport) override
    {
        const auto bpm = transport.bpm;
        const auto& meter = transport.meter;
        const auto tempoText = bpm > 0.0 ? "Host BPM " + decimal(bpm) : String("Waiting for host BPM");
        const auto meterText = meter ? "Time signature " + String(meter->numerator) + "/" + String(meter->denominator)
                                     : String("Time signature unavailable");
        status.setText(tempoText + "   |   " + meterText, dontSendNotification);

        noteLengthsTab.setToggleState(!options.showLfoRates, dontSendNotification);
        lfoRatesTab.setToggleState(options.showLfoRates, dontSendNotification);
        noteLengths.setVisible(!options.showLfoRates);
        lfoRates.setVisible(options.showLfoRates);
        auto& noteTable = options.showLfoRates ? lfoRates : noteLengths;
        const auto length = [bpm](double quarters)
        {
            return bpm > 0.0 ? durationMs(bpm, quarters) : 0.0;
        };
        for (std::size_t row = 0; row < noteValues.size(); ++row)
        {
            const auto quarters = noteValues[row].length;
            const std::array factors { 1.0, dottedFactor, tripletFactor };
            for (std::size_t type = 0; type < factors.size(); ++type)
            {
                const auto ms = length(quarters * factors[type]);
                const auto value = options.showLfoRates && ms > 0.0 ? frequencyHz(ms) : ms;
                noteTable.setNumber(static_cast<int>(row), static_cast<int>(type) + 1, value);
            }
        }

        for (std::size_t row = 0; row < reverbPresets.size(); ++row)
        {
            const auto& preset = reverbPresets[row];
            const auto times = reverbTimes(length(preset.quarterNotes), preset.preDelayFraction);
            reverb.setNumber(static_cast<int>(row), 1, times.preDelayMs, formatReverbMs);
            reverb.setNumber(static_cast<int>(row), 2, times.decayMs, formatReverbMs);
            reverb.setNumber(static_cast<int>(row), 3, times.totalMs, formatReverbMs);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        status.setBounds(area.removeFromTop(30));
        area.removeFromTop(10);

        auto tableTabs = area.removeFromTop(30);
        noteLengthsTab.setBounds(tableTabs.removeFromLeft(128));
        tableTabs.removeFromLeft(6);
        lfoRatesTab.setBounds(tableTabs.removeFromLeft(128));
        area.removeFromTop(7);
        constexpr int rowHeight = 24;
        constexpr int notesHeight = headingHeight + static_cast<int>(noteValues.size()) * rowHeight + 1;
        const auto tableBounds = area.removeFromTop(notesHeight);
        noteLengths.setBounds(tableBounds);
        lfoRates.setBounds(tableBounds);
        area.removeFromTop(gap);

        constexpr int reverbHeight = headingHeight + static_cast<int>(reverbPresets.size()) * rowHeight + 1;
        reverbTitle.setBounds(area.removeFromTop(24));
        reverb.setBounds(area.removeFromTop(reverbHeight));
    }

private:
    void selectNoteTable(bool showLfoRates)
    {
        processor.changeSettings([showLfoRates](auto& value) { value.showLfoRates = showLfoRates; });
        refresh(processor.getSettings(), processor.getTransport());
    }

    static constexpr std::array<DurationValue, 10> noteValues {{
        { "1/1", 4.0 }, { "1/2", 2.0 }, { "1/4", 1.0 }, { "1/8", 0.5 },
        { "1/16", 0.25 }, { "1/32", 0.125 }, { "1/64", 0.0625 },
        { "1/128", 4.0 / 128.0 }, { "1/256", 4.0 / 256.0 }, { "1/512", 4.0 / 512.0 }
    }};
    static constexpr std::array<ReverbPreset, 4> reverbPresets {{
        { "Hall (2 bars in 4/4)", 8.0, 1.0 / 64.0 },
        { "Large Room (1 bar in 4/4)", 4.0, 1.0 / 64.0 },
        { "Small Room (1/2 note)", 2.0, 1.0 / 64.0 },
        { "Tight (1/4 note)", 1.0, 1.0 / 128.0 }
    }};

    StudioCalcProcessor& processor;
    TextButton noteLengthsTab { "Note lengths" }, lfoRatesTab { "LFO rates" };
    Label status, reverbTitle;
    DataTable noteLengths, lfoRates, reverb;
};

class PitchView final : public CalculatorView, private juce::TableListBoxModel, private juce::KeyListener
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
        notes.addMouseListener(this, true);
        notes.addKeyListener(this);
        // Focused cells route key presses through the viewport before reaching the table.
        notes.getViewport()->addKeyListener(this);

        for (auto* component : std::initializer_list<juce::Component*> { &referenceField, &convention, &notes })
            addAndMakeVisible(*component);
    }

    ~PitchView() override
    {
        notes.getViewport()->removeKeyListener(this);
        notes.removeKeyListener(this);
        notes.removeMouseListener(this);
        notes.setModel(nullptr);
    }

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
        const auto columnWidth = tableWidth / 3;
        auto& header = notes.getHeader();
        header.setColumnWidth(1, columnWidth);
        header.setColumnWidth(2, columnWidth);
        header.setColumnWidth(3, tableWidth - 2 * columnWidth);
    }

private:
    using CalculatorView::keyPressed;

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (!event.mods.isLeftButtonDown() || dynamic_cast<ResultCell*>(event.originalComponent) == nullptr)
            return;

        const auto position = event.getEventRelativeTo(&notes).getPosition();
        const auto row = notes.getRowContainingPosition(position.x, position.y);
        if (row >= 0)
            notes.selectRow(row, true);
    }

    bool keyPressed(const juce::KeyPress& key, juce::Component*) override
    {
        const auto raiseOctave = key.isKeyCode(juce::KeyPress::downKey);
        if (key.getModifiers().withoutMouseButtons() != juce::ModifierKeys::shiftModifier
            || (!raiseOctave && !key.isKeyCode(juce::KeyPress::upKey)))
            return false;

        const auto selected = notes.getSelectedRow();
        if (selected < 0)
            return false;

        if (const auto target = shiftOctave(firstMidiNote + selected, raiseOctave))
        {
            notes.grabKeyboardFocus();
            notes.selectRow(*target - firstMidiNote);
        }
        return true;
    }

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
        const std::array values { String(noteName(midi)), String(midi), decimal(hz) };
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

    static constexpr std::array columnNames { "Note", "MIDI", "Frequency (Hz)" };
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

class IntervalView final : public CalculatorView
{
public:
    IntervalView(StudioCalcProcessor& owner, const CopyValue& copy)
        : processor(owner),
          results({ { "Direction", 110 }, { "Semitones", 110 }, { "Interval", 250 } }, 2, copy)
    {
        static constexpr std::array pitchNames {
            "C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"
        };
        const auto bindRow = [this](auto& buttons, Label& label, const String& title, int Settings::* field)
        {
            setupLabel(label, title, 14.0f);
            addAndMakeVisible(label);
            for (std::size_t index = 0; index < pitchNames.size(); ++index)
            {
                auto& button = buttons[index];
                const auto note = String::fromUTF8(pitchNames[index]);
                button.setButtonText(note);
                button.setTitle(title + " " + note);
                button.setToggleable(true);
                button.onClick = [this, field, pitchClass = static_cast<int>(index)]
                {
                    processor.changeSettings([pitchClass, field](auto& value) { value.*field = pitchClass; });
                    showIntervals(processor.getSettings());
                };
                addAndMakeVisible(button);
            }
        };
        bindRow(fromButtons, fromLabel, "From", &Settings::intervalFrom);
        bindRow(toButtons, toLabel, "To", &Settings::intervalTo);

        results.set(0, 0, "Up");
        results.set(1, 0, "Down");
        addAndMakeVisible(results);
    }

    void refresh(const Settings& options, const Transport&) override
    {
        showIntervals(options);
    }

    void resized() override
    {
        constexpr int labelHeight = 24;
        constexpr int labelGap = 8;
        constexpr int buttonHeight = 44;
        constexpr int buttonGap = 7;
        constexpr int noteRowGap = 12;
        constexpr int resultsGap = 38;
        constexpr int resultRowHeight = 52;
        constexpr int resultsHeight = headingHeight + 2 * resultRowHeight + 1;

        auto area = getLocalBounds();
        const auto placeRow = [&area](Label& label, auto& buttons)
        {
            label.setBounds(area.removeFromTop(labelHeight));
            area.removeFromTop(labelGap);
            const auto row = area.removeFromTop(buttonHeight);
            const auto width = row.getWidth() + buttonGap;
            for (int index = 0; index < notesPerOctave; ++index)
            {
                const auto left = index * width / notesPerOctave;
                const auto right = (index + 1) * width / notesPerOctave - buttonGap;
                buttons[static_cast<std::size_t>(index)].setBounds(row.getX() + left, row.getY(),
                                                                  right - left, row.getHeight());
            }
        };
        placeRow(fromLabel, fromButtons);
        area.removeFromTop(noteRowGap);
        placeRow(toLabel, toButtons);
        area.removeFromTop(resultsGap);
        results.setBounds(area.removeFromTop(resultsHeight));
    }

private:
    void showIntervals(const Settings& options)
    {
        for (std::size_t index = 0; index < fromButtons.size(); ++index)
        {
            const auto pitchClass = static_cast<int>(index);
            fromButtons[index].setToggleState(pitchClass == options.intervalFrom, dontSendNotification);
            toButtons[index].setToggleState(pitchClass == options.intervalTo, dontSendNotification);
        }
        const auto intervals = intervalsBetween(options.intervalFrom, options.intervalTo);
        const auto showResult = [this](int row, const IntervalResult& result)
        {
            results.set(row, 1, String(result.semitones), true);
            results.set(row, 2, String::fromUTF8(result.name.data(), static_cast<int>(result.name.size())), true);
        };
        showResult(0, intervals.up);
        showResult(1, intervals.down);
    }

    StudioCalcProcessor& processor;
    std::array<TextButton, notesPerOctave> fromButtons, toButtons;
    Label fromLabel, toLabel;
    DataTable results;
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
