#pragma once

#include "PluginProcessor.h"

namespace studiocalc
{
using CopyValue = std::function<void(const juce::String&)>;

class CalculatorView : public juce::Component
{
public:
    virtual void refresh(const Settings&, const Transport&) = 0;
};

std::unique_ptr<CalculatorView> createTimeView(StudioCalcProcessor&, CopyValue);
std::unique_ptr<CalculatorView> createPitchView(StudioCalcProcessor&, CopyValue);
std::unique_ptr<CalculatorView> createIntervalView(StudioCalcProcessor&, CopyValue);
}
