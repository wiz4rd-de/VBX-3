#pragma once

// The 12 host-automatable parameters of spec 4.5: IDs, order, ranges, defaults, version hint 1,
// value text and text parsing. Never rename, reorder or change ranges after release
// (docs/FIXED_DECISIONS.md).

#include "core/Types.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <optional>

namespace vtb3::params
{

inline const juce::ParameterID tuning { "tuning", 1 };
inline const juce::ParameterID cutoff { "cutoff", 1 };
inline const juce::ParameterID resonance { "resonance", 1 };
inline const juce::ParameterID envmod { "envmod", 1 };
inline const juce::ParameterID decay { "decay", 1 };
inline const juce::ParameterID accent { "accent", 1 };
inline const juce::ParameterID volume { "volume", 1 };
inline const juce::ParameterID waveform { "waveform", 1 };
inline const juce::ParameterID tempo { "tempo", 1 };
inline const juce::ParameterID sync { "sync", 1 };
inline const juce::ParameterID mode { "mode", 1 };
inline const juce::ParameterID trackgroup { "trackgroup", 1 };

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

// ---- Value text (4.5) ----------------------------------------------------------------------------

/** "50 %" */
juce::String percentText(float value);
/** "+0 ct", "-700 ct": tuning -1..+1 is -700..+700 cents. */
juce::String centsText(float value);
/** "120.0 BPM" */
juce::String tempoText(float value);

/** Parses `text` as a number, with or without `unit` (case-insensitive) after it. Leading and
    trailing spaces and a leading '+' are accepted. Returns nothing if the text does not parse. */
std::optional<double> parseNumber(const juce::String& text, const juce::String& unit);

/** Parses a choice name, case-insensitive. Returns the index or nothing. */
std::optional<int> parseChoice(const juce::String& text, const juce::StringArray& choices);

const juce::StringArray& waveformChoices();
const juce::StringArray& syncChoices();
const juce::StringArray& modeChoices();

} // namespace vtb3::params
