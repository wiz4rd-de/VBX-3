#pragma once

// Memory and Panel state data model (spec 4.1 to 4.4) and the demo content (spec 15).
// Plain C++, trivially copyable, so a complete image can travel through lock-free queues (N-14).

#include "../core/Types.h"

#include <array>
#include <cstdint>
#include <type_traits>

namespace vtb3
{

enum class StepMode : std::uint8_t
{
    sixteenth,
    triplet
};

/** Value 0 is Rest, so a value-initialised array is all Rest (4.1 default). */
enum class TimeEntry : std::uint8_t
{
    rest,
    note,
    tie
};

/** 4.2 */
struct PitchEntry
{
    std::uint8_t key = 0; ///< 0..12 (C..C')
    bool down = false;
    bool up = false;
    bool accent = false;
    bool slide = false;

    /** key - 12 with Down (also when Up is set too, A-1), key + 12 with only Up, else key. */
    constexpr int semitone() const noexcept { return down ? key - 12 : (up ? key + 12 : key); }

    friend constexpr bool operator==(const PitchEntry&, const PitchEntry&) = default;
};

inline constexpr int stepsPerPattern = 16;
inline constexpr int pitchSlotsPerPattern = 16;

/** 4.1 */
struct Pattern
{
    StepMode stepMode = StepMode::sixteenth;
    std::uint8_t stepCount = 16;
    std::array<TimeEntry, stepsPerPattern> time {};
    std::array<PitchEntry, pitchSlotsPerPattern> pitch {};

    /** Pattern Clear (R-PW-2): Sixteenth, 16 Steps, all Rest; Pitch Entries stay. */
    void clearTime() noexcept
    {
        stepMode = StepMode::sixteenth;
        stepCount = 16;
        time.fill(TimeEntry::rest);
    }

    static constexpr int maxStepCount(StepMode mode) noexcept { return mode == StepMode::triplet ? 15 : 16; }
    static constexpr int ticksPerStep(StepMode mode) noexcept { return mode == StepMode::triplet ? 8 : 6; }

    friend constexpr bool operator==(const Pattern&, const Pattern&) = default;
};

/** One element of a Track (4.3). */
struct Measure
{
    Section section = Section::A;
    std::uint8_t number = 1; ///< 1..8
    std::uint8_t shift = 0;  ///< 0..12

    friend constexpr bool operator==(const Measure&, const Measure&) = default;
};

/** Per-Track markers (4.3). */
struct TrackMarkers
{
    std::uint16_t dcMeasure = 1;
    std::uint16_t segnoMeasure = 1;

    friend constexpr bool operator==(const TrackMarkers&, const TrackMarkers&) = default;
};

inline constexpr int numGroups = 4;
inline constexpr int numPatterns = 64;
inline constexpr int numTracks = 7;
inline constexpr int measuresPerTrack = 64;
inline constexpr int numMeasures = numTracks * measuresPerTrack; // 448

/** Run-on Limit of Track 1..7: 256 for Tracks 1..4, 192, 128, 64 for Tracks 5, 6, 7. */
constexpr int runOnLimit(int track) noexcept
{
    constexpr std::array<int, numTracks> limits { 256, 256, 256, 256, 192, 128, 64 };
    return limits[static_cast<std::size_t>(track - 1)];
}

/** Group 0..3 (I..IV) of Track/Group position 1..7 (R-SEL-1, 4.3). */
constexpr int groupOfPosition(int position) noexcept { return (position - 1) / 2; }

/** Index into Memory::patterns: group 0..3, Section, number 1..8. */
constexpr int patternIndex(int group, Section section, int number) noexcept
{
    return group * 16 + static_cast<int>(section) * 8 + (number - 1);
}

/** Index into Memory::measures of Measure m (1..Run-on Limit) of Track 1..7. */
constexpr int measureIndex(int track, int measureNumber) noexcept
{
    return (track - 1) * measuresPerTrack + (measureNumber - 1);
}

/** All Patterns and Tracks with their markers (spec 2 "Memory"). */
struct Memory
{
    std::array<Pattern, numPatterns> patterns {};
    std::array<Measure, numMeasures> measures {};
    std::array<TrackMarkers, numTracks> tracks {};

    Pattern& pattern(int group, Section section, int number) noexcept
    {
        return patterns[static_cast<std::size_t>(patternIndex(group, section, number))];
    }
    const Pattern& pattern(int group, Section section, int number) const noexcept
    {
        return patterns[static_cast<std::size_t>(patternIndex(group, section, number))];
    }
    Measure& measure(int track, int measureNumber) noexcept
    {
        return measures[static_cast<std::size_t>(measureIndex(track, measureNumber))];
    }
    const Measure& measure(int track, int measureNumber) const noexcept
    {
        return measures[static_cast<std::size_t>(measureIndex(track, measureNumber))];
    }
    TrackMarkers& track(int trackNumber) noexcept { return tracks[static_cast<std::size_t>(trackNumber - 1)]; }
    const TrackMarkers& track(int trackNumber) const noexcept
    {
        return tracks[static_cast<std::size_t>(trackNumber - 1)];
    }

    friend bool operator==(const Memory&, const Memory&) = default;
};

/** Panel state saved with the plugin state (4.4). The editor scale is kept by the processor beside
    it (see DECISIONS.md D-6), because the audio thread never uses it. */
struct PanelState
{
    Section selectedSection = Section::A;
    std::uint8_t selectedPattern = 1;  ///< 1..8
    std::uint8_t chainEnd = 0;         ///< 0 = no Chain, else 2..8 in the same Block, > selectedPattern
    std::uint16_t currentMeasure = 1;  ///< 1..256
    std::uint8_t patternPlayShift = 0; ///< 0..12

    friend constexpr bool operator==(const PanelState&, const PanelState&) = default;
};

static_assert(std::is_trivially_copyable_v<Memory>);
static_assert(std::is_trivially_copyable_v<PanelState>);

/** Memory with every default of 4.1 and 4.3 (no demo content). */
Memory makeEmptyMemory() noexcept;

/** Writes the demo content of spec 15 (Pattern I-A-1 and Track 1) into `memory`. */
void writeDemoContent(Memory& memory) noexcept;

/** The content after Memory Reset and in a new instance: defaults plus demo content. */
Memory makeDemoMemory() noexcept;

/** Ranges and constraints of 4.1 to 4.4 (R-STATE-2). */
bool isValid(const Pattern& pattern) noexcept;
bool isValid(const Memory& memory) noexcept;
bool isValid(const PanelState& panel) noexcept;

/** Block 1 (Patterns 1..4) or 2 (5..8). */
constexpr int blockOf(int patternNumber) noexcept { return patternNumber <= 4 ? 1 : 2; }

} // namespace vtb3
