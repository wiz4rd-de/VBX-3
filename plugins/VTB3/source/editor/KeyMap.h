#pragma once

// Computer-key map of spec 5.2. Key codes are the JUCE key codes that
// juce::KeyPress::isKeyCurrentlyDown() takes: upper-case letters, digits, space and tab.

#include "../core/Types.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace vtb3::editor
{

struct KeyBinding
{
    int keyCode = 0;
    Control control = Control::tap;
};

inline constexpr int numKeyBindings = numControls;

inline const std::array<KeyBinding, numKeyBindings>& keyMap()
{
    static const std::array<KeyBinding, numKeyBindings> map { {
        { 'A', Control::noteC },     { 'W', Control::noteCs },   { 'S', Control::noteD },
        { 'E', Control::noteDs },    { 'D', Control::noteE },    { 'F', Control::noteF },
        { 'T', Control::noteFs },    { 'G', Control::noteG },    { 'Y', Control::noteGs },
        { 'H', Control::noteA },     { 'U', Control::noteAs },   { 'J', Control::noteB },
        { 'K', Control::noteCHigh }, { '9', Control::k9 },       { '0', Control::k0 },
        { 'O', Control::k100 },      { 'P', Control::k200 },     { juce::KeyPress::spaceKey, Control::runStop },
        { juce::KeyPress::tabKey, Control::tap },                { 'Z', Control::clear },
        { 'X', Control::pitchMode }, { 'C', Control::function }, { 'V', Control::timeMode },
        { 'B', Control::back },
    } };
    return map;
}

/** The binding a KeyPress matches by character, case-insensitive (Shift is ignored), or nullptr. */
inline const KeyBinding* findBinding(const juce::KeyPress& key)
{
    int code = key.getKeyCode();
    if (code >= 'a' && code <= 'z')
        code = code - 'a' + 'A';
    for (const auto& binding : keyMap())
        if (binding.keyCode == code)
            return &binding;
    // Shift+9 may arrive as '(' on some layouts: match by the text character's key as well.
    const auto c = key.getTextCharacter();
    if (c >= 'a' && c <= 'z')
        code = static_cast<int>(c) - 'a' + 'A';
    else
        code = static_cast<int>(c);
    for (const auto& binding : keyMap())
        if (binding.keyCode == code && code != 0)
            return &binding;
    return nullptr;
}

/** Ctrl, Cmd or Alt down: mapped keys do not match (spec 5.2). */
inline bool blocksKeyMatch(const juce::ModifierKeys& mods)
{
    return mods.isCtrlDown() || mods.isCommandDown() || mods.isAltDown();
}

} // namespace vtb3::editor
