#include "Parameters.h"

#include <charconv>
#include <cmath>
#include <string>

namespace vtb3::params
{

namespace
{
/** Float parameter whose text follows 4.5 and whose unparseable text leaves the value unchanged. */
class FloatParameter final : public juce::AudioParameterFloat
{
public:
    using TextFunction = juce::String (*)(float);

    FloatParameter(const juce::ParameterID& parameterId, const juce::String& parameterName,
                   juce::NormalisableRange<float> valueRange, float defaultValue, TextFunction toText,
                   juce::String unitToParse, double parseScale)
        : AudioParameterFloat(parameterId, parameterName, valueRange, defaultValue),
          textFunction(toText),
          unit(std::move(unitToParse)),
          scale(parseScale)
    {
    }

    juce::String getText(float normalised, int maximumLength) const override
    {
        auto text = textFunction(convertFrom0to1(normalised));
        return maximumLength > 0 ? text.substring(0, maximumLength) : text;
    }

    float getValueForText(const juce::String& text) const override
    {
        const auto number = parseNumber(text, unit);
        if (!number)
            return static_cast<const juce::AudioProcessorParameter&>(*this).getValue(); // unchanged
        return convertTo0to1(static_cast<float>(*number / scale));
    }

private:
    TextFunction textFunction;
    juce::String unit;
    double scale;
};

class ChoiceParameter final : public juce::AudioParameterChoice
{
public:
    ChoiceParameter(const juce::ParameterID& parameterId, const juce::String& parameterName,
                    const juce::StringArray& choiceNames, int defaultIndex)
        : AudioParameterChoice(parameterId, parameterName, choiceNames, defaultIndex)
    {
    }

    juce::String getText(float normalised, int maximumLength) const override
    {
        const auto text = choices[juce::roundToInt(convertFrom0to1(normalised))];
        return maximumLength > 0 ? text.substring(0, maximumLength) : text;
    }

    float getValueForText(const juce::String& text) const override
    {
        const auto choice = parseChoice(text, choices);
        if (!choice)
            return static_cast<const juce::AudioProcessorParameter&>(*this).getValue();
        return convertTo0to1(static_cast<float>(*choice));
    }
};

class IntParameter final : public juce::AudioParameterInt
{
public:
    IntParameter(const juce::ParameterID& parameterId, const juce::String& parameterName, int minimum, int maximum,
                 int initialValue)
        : AudioParameterInt(parameterId, parameterName, minimum, maximum, initialValue)
    {
    }

    juce::String getText(float normalised, int maximumLength) const override
    {
        const auto text = juce::String(juce::roundToInt(convertFrom0to1(normalised)));
        return maximumLength > 0 ? text.substring(0, maximumLength) : text;
    }

    float getValueForText(const juce::String& text) const override
    {
        const auto number = parseNumber(text, {});
        if (!number)
            return static_cast<const juce::AudioProcessorParameter&>(*this).getValue();
        return convertTo0to1(static_cast<float>(std::round(*number)));
    }
};

juce::NormalisableRange<float> unitRange() { return { 0.0f, 1.0f }; }
} // namespace

const juce::StringArray& waveformChoices()
{
    static const juce::StringArray choices { "Saw", "Square" };
    return choices;
}

const juce::StringArray& syncChoices()
{
    static const juce::StringArray choices { "Internal", "Host" };
    return choices;
}

const juce::StringArray& modeChoices()
{
    static const juce::StringArray choices { "Pattern Write", "Pattern Play", "Track Play", "Track Write" };
    return choices;
}

juce::String percentText(float value) { return juce::String(juce::roundToInt(value * 100.0f)) + " %"; }

juce::String centsText(float value)
{
    const int cents = juce::roundToInt(value * 700.0f);
    return (cents >= 0 ? "+" : "") + juce::String(cents) + " ct";
}

juce::String tempoText(float value) { return juce::String(value, 1) + " BPM"; }

std::optional<double> parseNumber(const juce::String& text, const juce::String& unit)
{
    auto trimmed = text.trim();
    if (unit.isNotEmpty() && trimmed.endsWithIgnoreCase(unit))
        trimmed = trimmed.dropLastCharacters(unit.length()).trimEnd();
    if (trimmed.startsWithChar('+'))
        trimmed = trimmed.substring(1);
    if (trimmed.isEmpty())
        return std::nullopt;

    const std::string s = trimmed.toStdString();
    double value = 0.0;
    const auto* const begin = s.data();
    const auto* const end = s.data() + s.size();
    const auto [ptr, error] = std::from_chars(begin, end, value);
    if (error != std::errc {} || ptr != end || !std::isfinite(value))
        return std::nullopt;
    return value;
}

std::optional<int> parseChoice(const juce::String& text, const juce::StringArray& choices)
{
    const auto trimmed = text.trim();
    for (int i = 0; i < choices.size(); ++i)
        if (choices[i].equalsIgnoreCase(trimmed))
            return i;
    return std::nullopt;
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::NormalisableRange<float> tempoRange(40.0f, 300.0f);
    tempoRange.setSkewForCentre(120.0f);

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<FloatParameter>(tuning, "Tuning", juce::NormalisableRange<float>(-1.0f, 1.0f), 0.0f,
                                                &centsText, "ct", 700.0));
    layout.add(std::make_unique<FloatParameter>(cutoff, "Cutoff Freq", unitRange(), 0.5f, &percentText, "%", 100.0));
    layout.add(std::make_unique<FloatParameter>(resonance, "Resonance", unitRange(), 0.5f, &percentText, "%", 100.0));
    layout.add(std::make_unique<FloatParameter>(envmod, "Env Mod", unitRange(), 0.5f, &percentText, "%", 100.0));
    layout.add(std::make_unique<FloatParameter>(decay, "Decay", unitRange(), 0.5f, &percentText, "%", 100.0));
    layout.add(std::make_unique<FloatParameter>(accent, "Accent", unitRange(), 0.5f, &percentText, "%", 100.0));
    layout.add(std::make_unique<FloatParameter>(volume, "Volume", unitRange(), 0.8f, &percentText, "%", 100.0));
    layout.add(std::make_unique<ChoiceParameter>(waveform, "Waveform", waveformChoices(), 0));
    layout.add(std::make_unique<FloatParameter>(tempo, "Tempo", tempoRange, 120.0f, &tempoText, "BPM", 1.0));
    layout.add(std::make_unique<ChoiceParameter>(sync, "Sync", syncChoices(), 0));
    layout.add(std::make_unique<ChoiceParameter>(mode, "Mode", modeChoices(), 1));
    layout.add(std::make_unique<IntParameter>(trackgroup, "Track/Group", 1, 7, 1));
    return layout;
}

} // namespace vtb3::params
