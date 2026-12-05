#include "PluginEditor.h"
#include "EditorColours.h"

namespace studiocalc
{
namespace
{
constexpr int margin = 22;
constexpr int gap = 8;
constexpr auto copyHint = "Click a result to copy it";
constexpr std::array tabNames { "Time", "Pitch", "Interval" };

void configureTheme(juce::LookAndFeel_V4& theme)
{
    theme.setColour(juce::TextButton::buttonColourId, colours::panel);
    theme.setColour(juce::TextButton::buttonOnColourId, colours::accent);
    theme.setColour(juce::TextButton::textColourOffId, colours::text);
    theme.setColour(juce::TextButton::textColourOnId, colours::background);
    theme.setColour(juce::ComboBox::backgroundColourId, colours::panel);
    theme.setColour(juce::ComboBox::textColourId, colours::text);
    theme.setColour(juce::ComboBox::outlineColourId, colours::outline);
    theme.setColour(juce::ComboBox::focusedOutlineColourId, colours::accent);
    theme.setColour(juce::ComboBox::arrowColourId, colours::secondary);
    theme.setColour(juce::PopupMenu::backgroundColourId, colours::panel);
    theme.setColour(juce::PopupMenu::textColourId, colours::text);
    theme.setColour(juce::PopupMenu::highlightedBackgroundColourId, colours::accent);
    theme.setColour(juce::PopupMenu::highlightedTextColourId, colours::background);
    theme.setColour(juce::Slider::textBoxTextColourId, colours::text);
    theme.setColour(juce::Slider::textBoxBackgroundColourId, colours::panel);
    theme.setColour(juce::Slider::textBoxOutlineColourId, colours::outline);
    theme.setColour(juce::Slider::textBoxHighlightColourId, colours::outline);
    theme.setColour(juce::TooltipWindow::backgroundColourId, colours::panel);
    theme.setColour(juce::TooltipWindow::outlineColourId, colours::outline);
    theme.setColour(juce::TooltipWindow::textColourId, colours::text);
}
}

StudioCalcEditor::StudioCalcEditor(StudioCalcProcessor& owner)
    : AudioProcessorEditor(owner), calculator(owner), tooltips(this, 650)
{
    configureTheme(theme);
    setLookAndFeel(&theme);
    setOpaque(true);

    const auto copy = [this](const auto& value) { copyResult(value); };
    views = { createTimeView(calculator, copy), createPitchView(calculator, copy), createIntervalView(calculator, copy) };
    for (std::size_t index = 0; index < tabs.size(); ++index)
    {
        auto& tab = tabs[index];
        tab.setButtonText(tabNames[index]);
        tab.setTitle(juce::String(tabNames[index]) + " tab");
        tab.onClick = [this, index]
        {
            calculator.changeSettings([index](auto& options) { options.tab = static_cast<int>(index); });
            refresh();
        };
        addAndMakeVisible(tab);
        addChildComponent(*views[index]);
    }

    copyStatus.setText(copyHint, juce::dontSendNotification);
    copyStatus.setFont(juce::FontOptions(12.0f));
    copyStatus.setBorderSize({});
    copyStatus.setColour(juce::Label::textColourId, colours::secondary);
    addAndMakeVisible(copyStatus);

    setSize(780, 682);
    refresh();
    startTimerHz(12);
}

StudioCalcEditor::~StudioCalcEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void StudioCalcEditor::paint(juce::Graphics& g)
{
    g.fillAll(colours::background);
    g.setColour(colours::accent);
    g.fillRoundedRectangle(static_cast<float>(margin), 23.0f, 4.0f, 21.0f, 2.0f);
    g.setColour(colours::text);
    g.setFont(juce::FontOptions(27.0f, juce::Font::bold));
    g.drawText("StudioCalc", margin + 14, 12, getWidth() - 2 * margin - 14, 42,
               juce::Justification::centredLeft, false);
    const auto left = static_cast<float>(margin);
    const auto right = static_cast<float>(getWidth() - margin);
    g.setColour(colours::outline);
    g.drawHorizontalLine(105, left, right);
    g.drawHorizontalLine(getHeight() - 35, left, right);
}

void StudioCalcEditor::resized()
{
    auto area = getLocalBounds().reduced(margin, 0);
    area.removeFromTop(60);
    auto tabBar = area.removeFromTop(34);
    const auto tabWidth = (tabBar.getWidth() - 2 * gap) / 3;
    for (std::size_t index = 0; index < tabs.size(); ++index)
    {
        tabs[index].setBounds(index == tabs.size() - 1 ? tabBar : tabBar.removeFromLeft(tabWidth));
        tabBar.removeFromLeft(gap);
    }

    area.removeFromTop(22);
    copyStatus.setBounds(area.removeFromBottom(32));
    area.removeFromBottom(12);
    for (auto& view : views)
        view->setBounds(area);
}

void StudioCalcEditor::timerCallback()
{
    refresh();
    if (copyStatusTicks > 0 && --copyStatusTicks == 0)
    {
        copyStatus.setText(copyHint, juce::dontSendNotification);
        copyStatus.setColour(juce::Label::textColourId, colours::secondary);
    }
}

void StudioCalcEditor::refresh()
{
    const auto options = calculator.getSettings();
    const auto transport = calculator.getTransport();
    const bool settingsChanged = !lastSettings || !(options == *lastSettings);
    if (settingsChanged)
    {
        for (std::size_t index = 0; index < tabs.size(); ++index)
        {
            const bool active = static_cast<int>(index) == options.tab;
            tabs[index].setToggleState(active, juce::dontSendNotification);
            views[index]->setVisible(active);
        }
    }

    if (settingsChanged || (options.tab == 0 && options.followHost && !(transport == lastTransport)))
        views[static_cast<std::size_t>(options.tab)]->refresh(options, transport);

    lastSettings = options;
    lastTransport = transport;
}

void StudioCalcEditor::copyResult(const juce::String& value)
{
    juce::SystemClipboard::copyTextToClipboard(value);
    copyStatus.setText("Copied " + value, juce::dontSendNotification);
    copyStatus.setColour(juce::Label::textColourId, colours::accent);
    copyStatusTicks = 24;
}
}
