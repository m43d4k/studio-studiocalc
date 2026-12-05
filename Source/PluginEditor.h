#pragma once

#include "CalculatorViews.h"

#include <array>

namespace studiocalc
{
class StudioCalcEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StudioCalcEditor(StudioCalcProcessor&);
    ~StudioCalcEditor() override;

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    void timerCallback() override;
    void refresh();
    void copyResult(const juce::String&);

    StudioCalcProcessor& calculator;
    juce::LookAndFeel_V4 theme;
    std::array<juce::TextButton, 3> tabs;
    std::array<std::unique_ptr<CalculatorView>, 3> views;
    juce::Label copyStatus;
    juce::TooltipWindow tooltips;
    std::optional<Settings> lastSettings;
    Transport lastTransport;
    int copyStatusTicks = 0;
};
}
