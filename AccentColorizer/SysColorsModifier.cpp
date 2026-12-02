#include "SysColorsModifier.h"

namespace
{
    constexpr std::array elements{
        COLOR_ACTIVECAPTION, COLOR_GRADIENTACTIVECAPTION, COLOR_HIGHLIGHT, COLOR_HOTLIGHT, COLOR_MENUHILIGHT
    };
    constexpr std::array pairedElements{
        COLOR_CAPTIONTEXT, COLOR_CAPTIONTEXT, COLOR_HIGHLIGHTTEXT, COLOR_WINDOW, COLOR_HIGHLIGHTTEXT
    };
}

bool SystemColorEdits::Apply(COLORREF accent, bool* notified)
{
    if (notified)
        *notified = false;
    auto next = edits_;
    std::array<INT, elements.size()> changedElements{};
    std::array<COLORREF, elements.size()> changedColors{};
    const auto tint = ColorToHsv(accent);
    int count = 0;

    for (size_t i = 0; i < elements.size(); ++i)
    {
        const COLORREF current = read_(elements[i]);
        const auto& edit = edits_[i];
        const COLORREF original = edit && current == edit->applied ? edit->original : current;
        const COLORREF paired = read_(pairedElements[i]);
        COLORREF replacement = original;
        if (elements[i] == COLOR_HIGHLIGHT || elements[i] == COLOR_HOTLIGHT)
            replacement = FitSelectionAccent(accent, original, paired);
        else
        {
            const COLORREF candidate = TintSystemColor(original, tint);
            if (PreservesContrast(candidate, original, paired))
                replacement = candidate;
        }

        if (replacement != current)
        {
            changedElements[count] = elements[i];
            changedColors[count++] = replacement;
        }
        if (replacement == original)
            next[i].reset();
        else
            next[i] = ColorEdit{original, replacement};
    }

    if (count && !write_(count, changedElements.data(), changedColors.data()))
        return false;
    if (notified)
        *notified = count != 0;
    edits_ = next;
    return true;
}

bool SystemColorEdits::Restore(bool* notified)
{
    if (notified)
        *notified = false;
    std::array<INT, elements.size()> changedElements{};
    std::array<COLORREF, elements.size()> changedColors{};
    int count = 0;

    for (size_t i = 0; i < elements.size(); ++i)
    {
        const auto& edit = edits_[i];
        if (edit && read_(elements[i]) == edit->applied)
        {
            changedElements[count] = elements[i];
            changedColors[count++] = edit->original;
        }
    }

    if (count && !write_(count, changedElements.data(), changedColors.data()))
        return false;
    if (notified)
        *notified = count != 0;
    edits_ = {};
    return true;
}
