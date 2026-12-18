#pragma once

// Pattern notation of spec 13 ("pitches / time") and the fixtures of Appendix D.
//
//   parsePattern("C D E F / N N R N")              Sixteenth, Step Count 16, Steps not listed Rest
//   parsePattern("Cs G / N N")                       suffixes: - Down, + Up, a Accent, s Slide
//   parsePattern("C C' C#s / N T x 8")               "x k" repeats all time tokens since the
//                                                     previous "x" (or the start) k times in total
//   parsePattern("C C E E G G A / N T N N T N N T N N T T", StepMode::triplet, 12)
//
// Pitches fill slots from slot 1; other slots keep {C, no flags}. "..." is ignored (padding).

#include "../../source/seq/Memory.h"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace vtb3::test
{

inline PitchEntry parsePitch(const std::string& token)
{
    static const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    std::size_t pos = 0;
    if (token.empty() || token[0] < 'A' || token[0] > 'G')
        throw std::invalid_argument("bad pitch: " + token);

    std::string name(1, token[pos++]);
    if (pos < token.size() && token[pos] == '#')
        name += token[pos++];

    PitchEntry entry;
    int key = -1;
    for (int i = 0; i < 12; ++i)
        if (name == names[i])
            key = i;
    if (key < 0)
        throw std::invalid_argument("bad pitch: " + token);

    if (pos < token.size() && token[pos] == '\'')
    {
        if (key != 0)
            throw std::invalid_argument("only C' exists: " + token);
        key = 12;
        ++pos;
    }
    entry.key = static_cast<std::uint8_t>(key);

    for (; pos < token.size(); ++pos)
    {
        switch (token[pos])
        {
            case '-': entry.down = true; break;
            case '+': entry.up = true; break;
            case 'a': entry.accent = true; break;
            case 's': entry.slide = true; break;
            default: throw std::invalid_argument("bad pitch suffix: " + token);
        }
    }
    return entry;
}

inline Pattern parsePattern(const std::string& notation, StepMode mode = StepMode::sixteenth, int stepCount = -1)
{
    const auto slash = notation.find('/');
    if (slash == std::string::npos)
        throw std::invalid_argument("pattern notation needs '/': " + notation);

    Pattern pattern;
    pattern.stepMode = mode;
    pattern.stepCount = static_cast<std::uint8_t>(stepCount > 0 ? stepCount : Pattern::maxStepCount(mode));

    std::istringstream pitches(notation.substr(0, slash));
    std::string token;
    std::size_t slot = 0;
    while (pitches >> token)
    {
        if (token == "...")
            continue;
        if (slot >= pattern.pitch.size())
            throw std::invalid_argument("more than 16 pitches: " + notation);
        pattern.pitch[slot++] = parsePitch(token);
    }

    std::istringstream times(notation.substr(slash + 1));
    std::vector<TimeEntry> entries;
    std::size_t groupStart = 0;
    while (times >> token)
    {
        if (token == "...")
            continue;
        if (token == "x")
        {
            int count = 0;
            if (!(times >> count) || count < 1)
                throw std::invalid_argument("bad repetition: " + notation);
            const std::vector<TimeEntry> group(entries.begin() + static_cast<std::ptrdiff_t>(groupStart), entries.end());
            for (int k = 1; k < count; ++k)
                entries.insert(entries.end(), group.begin(), group.end());
            groupStart = entries.size();
            continue;
        }
        if (token == "N")
            entries.push_back(TimeEntry::note);
        else if (token == "T")
            entries.push_back(TimeEntry::tie);
        else if (token == "R")
            entries.push_back(TimeEntry::rest);
        else
            throw std::invalid_argument("bad time entry: " + token);
    }
    if (entries.size() > pattern.time.size())
        throw std::invalid_argument("more than 16 time entries: " + notation);
    for (std::size_t i = 0; i < entries.size(); ++i)
        pattern.time[i] = entries[i];
    return pattern;
}

/** Appendix D fixtures. */
namespace fixtures
{
inline Pattern d1() { return parsePattern("C E G / N T T T T T N T T T T T N T T T"); }
inline Pattern d2() { return parsePattern("A- C E / N T T T T T N T T T T T N T T T"); }
inline Pattern d3() { return parsePattern("C E G A G / N T T T T T N T T T N T N T N T"); }
inline Pattern d4() { return parsePattern("C C D#a Es G G A G# G / N T N T N T N T N T N T N N N T"); }
inline Pattern d5() { return parsePattern("C C' C#s D D# D#+ E E+ / N T x 8"); }
inline Pattern d6() { return parsePattern("C' C' C C C A#- A# A- A / N N N T R R N N N T N T N T N T"); }
inline Pattern d7() { return parsePattern("G G-a G-a G- A#- B- / N T N T T T N T T T N T N T N T"); }
inline Pattern d8() { return parsePattern("C C E E G G A / N T N N T N N T N N T T", StepMode::triplet, 12); }
inline Pattern d9First() { return parsePattern("E- E- G- A- B- B- A- G- E-s / N T N T N T N T N T N T N N N T"); }
inline Pattern d9Second() { return parsePattern("A- A- C D E E D# D C A- / N T N T N T N T N T N N N N N T"); }

/** D-11: tuning tone frequencies for Shift 0..12 with TUNING centred. */
inline constexpr double d11[13] = { 130.81, 138.59, 146.83, 155.56, 164.81, 174.61, 185.00,
                                    196.00, 207.65, 220.00, 233.08, 246.94, 261.63 };
} // namespace fixtures

/** "Test Memory" of spec 13: Fresh plus I-A-2 = D-2, I-A-3 = D-7, I-B-1 = D-6, II-A-1 = D-9 first. */
inline void writeTestMemory(Memory& memory)
{
    memory.pattern(0, Section::A, 2) = fixtures::d2();
    memory.pattern(0, Section::A, 3) = fixtures::d7();
    memory.pattern(0, Section::B, 1) = fixtures::d6();
    memory.pattern(1, Section::A, 1) = fixtures::d9First();
}

} // namespace vtb3::test

namespace vtb3::test
{
/** Wall-clock limits are asserted only in optimised builds without sanitizers (spec 13). */
constexpr bool wallClockLimitsApply()
{
#if defined(__SANITIZE_ADDRESS__)
    return false;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
    return false;
#endif
#endif
#ifdef NDEBUG
    return true;
#else
    return false;
#endif
}
} // namespace vtb3::test
