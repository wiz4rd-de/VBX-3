#include "Memory.h"

namespace vbx3
{

Memory makeEmptyMemory() noexcept { return Memory {}; }

void writeDemoContent(Memory& memory) noexcept
{
    // Spec 15: Pattern I-A-1, Sixteenth, Step Count 16.
    auto& pattern = memory.pattern(0, Section::A, 1);
    pattern = Pattern {};

    constexpr auto N = TimeEntry::note;
    constexpr auto T = TimeEntry::tie;
    constexpr auto R = TimeEntry::rest;
    pattern.time = { N, N, N, R, N, N, T, N, N, R, N, N, N, T, N, N };

    constexpr int C = 0, Ds = 3, G = 7, As = 10, Ch = 12;
    auto entry = [](int key, bool down = false, bool up = false, bool accent = false, bool slide = false)
    { return PitchEntry { static_cast<std::uint8_t>(key), down, up, accent, slide }; };

    pattern.pitch[0] = entry(C);
    pattern.pitch[1] = entry(C, true);
    pattern.pitch[2] = entry(C);
    pattern.pitch[3] = entry(Ds);
    pattern.pitch[4] = entry(C, false, false, true);
    pattern.pitch[5] = entry(Ch, false, false, false, true);
    pattern.pitch[6] = entry(As);
    pattern.pitch[7] = entry(C, true, false, true);
    pattern.pitch[8] = entry(G);
    pattern.pitch[9] = entry(C);
    pattern.pitch[10] = entry(Ch, false, false, true, true);
    pattern.pitch[11] = entry(Ds, false, true);
    // Slots 13 to 16 keep {C, no flags}.

    // Track 1: Measure 1 = A-1 Shift 0, Measure 2 = A-1 Shift 5, D.C. 2, Segno 1.
    memory.measure(1, 1) = Measure { Section::A, 1, 0 };
    memory.measure(1, 2) = Measure { Section::A, 1, 5 };
    memory.track(1) = TrackMarkers { 2, 1 };
}

Memory makeDemoMemory() noexcept
{
    Memory memory = makeEmptyMemory();
    writeDemoContent(memory);
    return memory;
}

bool isValid(const Pattern& pattern) noexcept
{
    if (pattern.stepMode != StepMode::sixteenth && pattern.stepMode != StepMode::triplet)
        return false;
    if (pattern.stepCount < 1 || pattern.stepCount > Pattern::maxStepCount(pattern.stepMode))
        return false;
    for (const auto entry : pattern.time)
        if (entry != TimeEntry::rest && entry != TimeEntry::note && entry != TimeEntry::tie)
            return false;
    for (const auto& entry : pattern.pitch)
        if (entry.key > 12)
            return false;
    return true;
}

bool isValid(const Memory& memory) noexcept
{
    for (const auto& pattern : memory.patterns)
        if (!isValid(pattern))
            return false;

    for (const auto& measure : memory.measures)
        if ((measure.section != Section::A && measure.section != Section::B) || measure.number < 1
            || measure.number > 8 || measure.shift > 12)
            return false;

    for (int track = 1; track <= numTracks; ++track)
    {
        const auto& markers = memory.track(track);
        const int limit = runOnLimit(track);
        if (markers.dcMeasure < 1 || markers.dcMeasure > limit || markers.segnoMeasure < 1
            || markers.segnoMeasure > limit)
            return false;
    }
    return true;
}

bool isValid(const PanelState& panel) noexcept
{
    if (panel.selectedSection != Section::A && panel.selectedSection != Section::B)
        return false;
    if (panel.selectedPattern < 1 || panel.selectedPattern > 8)
        return false;
    if (panel.chainEnd != 0
        && (panel.chainEnd < 2 || panel.chainEnd > 8 || panel.chainEnd <= panel.selectedPattern
            || blockOf(panel.chainEnd) != blockOf(panel.selectedPattern)))
        return false;
    if (panel.currentMeasure < 1 || panel.currentMeasure > 256)
        return false;
    return panel.patternPlayShift <= 12;
}

} // namespace vbx3
