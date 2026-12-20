#include "StateCodec.h"

#include "../Parameters.h"

#include <tmpl/StateVersioning.h>

#include <array>
#include <cstdint>
#include <vector>

namespace vbx3::state
{

namespace
{
constexpr int patternBytes = 2 + stepsPerPattern + pitchSlotsPerPattern; // 34
constexpr int trackBytes = measuresPerTrack * 3 + 4;                     // 196
constexpr int panelBytes = 6;

const juce::Identifier formatAttribute { "format" };
const juce::Identifier panelAttribute { "panel" };
const juce::Identifier scaleAttribute { "editorScale" };

juce::Identifier patternAttribute(int i) { return juce::Identifier("p" + juce::String(i).paddedLeft('0', 2)); }
juce::Identifier trackAttribute(int track) { return juce::Identifier("t" + juce::String(track)); }

juce::String toBase64(const std::vector<std::uint8_t>& bytes)
{
    return juce::Base64::toBase64(bytes.data(), bytes.size());
}

/** Decodes exactly `expectedSize` bytes, or returns false. */
bool fromBase64(const juce::var& value, int expectedSize, std::vector<std::uint8_t>& bytes)
{
    if (!value.isString())
        return false;
    juce::MemoryOutputStream stream;
    if (!juce::Base64::convertFromBase64(stream, value.toString()))
        return false;
    if (static_cast<int>(stream.getDataSize()) != expectedSize)
        return false;
    const auto* data = static_cast<const std::uint8_t*>(stream.getData());
    bytes.assign(data, data + expectedSize);
    return true;
}

std::uint8_t packPitch(const PitchEntry& entry)
{
    return static_cast<std::uint8_t>(entry.key | (entry.down ? 0x10 : 0) | (entry.up ? 0x20 : 0)
                                     | (entry.accent ? 0x40 : 0) | (entry.slide ? 0x80 : 0));
}

PitchEntry unpackPitch(std::uint8_t byte)
{
    PitchEntry entry;
    entry.key = static_cast<std::uint8_t>(byte & 0x0f);
    entry.down = (byte & 0x10) != 0;
    entry.up = (byte & 0x20) != 0;
    entry.accent = (byte & 0x40) != 0;
    entry.slide = (byte & 0x80) != 0;
    return entry;
}

std::vector<std::uint8_t> encodePattern(const Pattern& pattern)
{
    std::vector<std::uint8_t> bytes;
    bytes.reserve(patternBytes);
    bytes.push_back(static_cast<std::uint8_t>(pattern.stepMode));
    bytes.push_back(pattern.stepCount);
    for (const auto entry : pattern.time)
        bytes.push_back(static_cast<std::uint8_t>(entry));
    for (const auto& entry : pattern.pitch)
        bytes.push_back(packPitch(entry));
    return bytes;
}

bool decodePattern(const std::vector<std::uint8_t>& bytes, Pattern& pattern)
{
    if (bytes[0] > 1)
        return false;
    pattern.stepMode = static_cast<StepMode>(bytes[0]);
    pattern.stepCount = bytes[1];
    for (int i = 0; i < stepsPerPattern; ++i)
    {
        const auto value = bytes[static_cast<std::size_t>(2 + i)];
        if (value > 2)
            return false;
        pattern.time[static_cast<std::size_t>(i)] = static_cast<TimeEntry>(value);
    }
    for (int i = 0; i < pitchSlotsPerPattern; ++i)
        pattern.pitch[static_cast<std::size_t>(i)] = unpackPitch(bytes[static_cast<std::size_t>(2 + stepsPerPattern + i)]);
    return isValid(pattern);
}

std::vector<std::uint8_t> encodeTrack(const Memory& memory, int track)
{
    std::vector<std::uint8_t> bytes;
    bytes.reserve(trackBytes);
    for (int m = 1; m <= measuresPerTrack; ++m)
    {
        const auto& measure = memory.measure(track, m);
        bytes.push_back(static_cast<std::uint8_t>(measure.section));
        bytes.push_back(measure.number);
        bytes.push_back(measure.shift);
    }
    const auto& markers = memory.track(track);
    bytes.push_back(static_cast<std::uint8_t>(markers.dcMeasure & 0xff));
    bytes.push_back(static_cast<std::uint8_t>(markers.dcMeasure >> 8));
    bytes.push_back(static_cast<std::uint8_t>(markers.segnoMeasure & 0xff));
    bytes.push_back(static_cast<std::uint8_t>(markers.segnoMeasure >> 8));
    return bytes;
}

bool decodeTrack(const std::vector<std::uint8_t>& bytes, Memory& memory, int track)
{
    for (int m = 1; m <= measuresPerTrack; ++m)
    {
        const auto at = static_cast<std::size_t>((m - 1) * 3);
        if (bytes[at] > 1)
            return false;
        auto& measure = memory.measure(track, m);
        measure.section = static_cast<Section>(bytes[at]);
        measure.number = bytes[at + 1];
        measure.shift = bytes[at + 2];
    }
    const auto at = static_cast<std::size_t>(measuresPerTrack * 3);
    auto& markers = memory.track(track);
    markers.dcMeasure = static_cast<std::uint16_t>(bytes[at] | (bytes[at + 1] << 8));
    markers.segnoMeasure = static_cast<std::uint16_t>(bytes[at + 2] | (bytes[at + 3] << 8));
    return true;
}

std::vector<std::uint8_t> encodePanel(const PanelState& panel)
{
    return { static_cast<std::uint8_t>(panel.selectedSection),
             panel.selectedPattern,
             panel.chainEnd,
             static_cast<std::uint8_t>(panel.currentMeasure & 0xff),
             static_cast<std::uint8_t>(panel.currentMeasure >> 8),
             panel.patternPlayShift };
}

bool decodePanel(const std::vector<std::uint8_t>& bytes, PanelState& panel)
{
    if (bytes[0] > 1)
        return false;
    panel.selectedSection = static_cast<Section>(bytes[0]);
    panel.selectedPattern = bytes[1];
    panel.chainEnd = bytes[2];
    panel.currentMeasure = static_cast<std::uint16_t>(bytes[3] | (bytes[4] << 8));
    panel.patternPlayShift = bytes[5];
    return isValid(panel);
}
} // namespace

juce::ValueTree encodeMemory(const MemoryData& data)
{
    juce::ValueTree tree(memoryElement);
    tree.setProperty(formatAttribute, 1, nullptr);
    for (int i = 0; i < numPatterns; ++i)
        tree.setProperty(patternAttribute(i), toBase64(encodePattern(data.memory.patterns[static_cast<std::size_t>(i)])),
                         nullptr);
    for (int track = 1; track <= numTracks; ++track)
        tree.setProperty(trackAttribute(track), toBase64(encodeTrack(data.memory, track)), nullptr);
    tree.setProperty(panelAttribute, toBase64(encodePanel(data.panel)), nullptr);
    tree.setProperty(scaleAttribute, juce::String(data.editorScale, 3), nullptr);
    return tree;
}

bool decodeMemory(const juce::ValueTree& tree, MemoryData& out)
{
    if (!tree.hasType(memoryElement) || tree.getProperty(formatAttribute).toString() != "1")
        return false;

    MemoryData decoded;
    std::vector<std::uint8_t> bytes;

    for (int i = 0; i < numPatterns; ++i)
        if (!fromBase64(tree.getProperty(patternAttribute(i)), patternBytes, bytes)
            || !decodePattern(bytes, decoded.memory.patterns[static_cast<std::size_t>(i)]))
            return false;

    for (int track = 1; track <= numTracks; ++track)
        if (!fromBase64(tree.getProperty(trackAttribute(track)), trackBytes, bytes)
            || !decodeTrack(bytes, decoded.memory, track))
            return false;

    if (!isValid(decoded.memory))
        return false;

    if (!fromBase64(tree.getProperty(panelAttribute), panelBytes, bytes) || !decodePanel(bytes, decoded.panel))
        return false;

    const auto scale = params::parseNumber(tree.getProperty(scaleAttribute).toString(), {});
    if (!scale || *scale < minEditorScale || *scale > maxEditorScale)
        return false;
    decoded.editorScale = *scale;

    out = decoded;
    return true;
}

void writeState(juce::AudioProcessorValueTreeState& apvts, const MemoryData& data, juce::MemoryBlock& destination)
{
    auto root = apvts.copyState();
    root.setProperty(tmpl::stateVersionAttribute, currentVersion, nullptr);
    root.removeChild(root.getChildWithName(memoryElement), nullptr);
    root.appendChild(encodeMemory(data), nullptr);

    destination.reset();
    if (const auto xml = root.createXml())
        juce::AudioProcessor::copyXmlToBinary(*xml, destination);
}

ReadResult readState(const void* data, int sizeInBytes, const juce::Identifier& stateType,
                     juce::ValueTree& parameterTree, MemoryData& memoryOut)
{
    const auto xml = juce::AudioProcessor::getXmlFromBinary(data, sizeInBytes);
    if (xml == nullptr)
        return ReadResult::rejected;

    auto tree = juce::ValueTree::fromXml(*xml);
    if (!tree.isValid() || !tree.hasType(stateType))
        return ReadResult::rejected;

    const int storedVersion = tree.getProperty(tmpl::stateVersionAttribute, 0);
    if (storedVersion > currentVersion)
        return ReadResult::rejected; // R-STATE-2: deliberately unlike the template (DECISIONS.md)

    const auto memoryTree = tree.getChildWithName(memoryElement);
    const bool hasMemory = memoryTree.isValid();
    if (hasMemory && !decodeMemory(memoryTree, memoryOut))
        return ReadResult::rejected;

    while (tree.getChildWithName(memoryElement).isValid())
        tree.removeChild(tree.getChildWithName(memoryElement), nullptr);

    // Migration steps for older versions go here (none yet: version 1 is the first format).
    tree.setProperty(tmpl::stateVersionAttribute, currentVersion, nullptr);
    parameterTree = tree;
    return hasMemory ? ReadResult::complete : ReadResult::parametersOnly;
}

} // namespace vbx3::state
