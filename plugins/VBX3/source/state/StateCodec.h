#pragma once

// Plugin state format (R-STATE-1, R-STATE-2, N-9): the template's versioned APVTS tree (root type
// "VBX3", attribute stateVersion = 1) plus one child element VBX3Memory that holds Memory, Panel
// state and the editor scale compactly (one base64 attribute per Pattern, per Track, and for the
// Panel state). Message thread / non-audio threads only.

#include "../seq/Memory.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace vbx3::state
{

inline constexpr int currentVersion = 1;
inline const juce::Identifier memoryElement { "VBX3Memory" };

inline constexpr double minEditorScale = 50.0;
inline constexpr double maxEditorScale = 200.0;
inline constexpr double defaultEditorScale = 100.0;

struct MemoryData
{
    Memory memory;
    PanelState panel;
    double editorScale = defaultEditorScale; ///< percent
};

juce::ValueTree encodeMemory(const MemoryData& data);

/** Strict decoding: false if any attribute is missing, cannot be decoded completely, or holds a
    value outside the ranges and constraints of 4.1 to 4.4 (including the editor scale). */
bool decodeMemory(const juce::ValueTree& tree, MemoryData& out);

/** Writes the complete state: apvts.copyState() + stateVersion + VBX3Memory child. */
void writeState(juce::AudioProcessorValueTreeState& apvts, const MemoryData& data, juce::MemoryBlock& destination);

enum class ReadResult
{
    rejected,       ///< not parseable, wrong root type, newer version, or invalid VBX3Memory
    parametersOnly, ///< valid state without VBX3Memory
    complete        ///< parameters and Memory
};

/** Parses a state blob. On success `parameterTree` is the tree for apvts.replaceState() (without
    VBX3Memory, migrated to the current version) and, for `complete`, `memoryOut` holds the Memory. */
ReadResult readState(const void* data, int sizeInBytes, const juce::Identifier& stateType,
                     juce::ValueTree& parameterTree, MemoryData& memoryOut);

} // namespace vbx3::state
