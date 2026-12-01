#pragma once
#include "ColorHelper.h"

#include <array>
#include <optional>

class SystemColorEdits
{
public:
    using ReadColor = COLORREF (WINAPI*)(int);
    using WriteColors = BOOL (WINAPI*)(int, const INT*, const COLORREF*);

    explicit SystemColorEdits(ReadColor read = GetSysColor, WriteColors write = SetSysColors)
        : read_(read), write_(write) {}
    bool Apply(const hsv_t& accent, bool* notified = nullptr);
    bool Restore(bool* notified = nullptr);

private:
    struct ColorEdit
    {
        COLORREF original;
        COLORREF applied;
    };

    ReadColor read_;
    WriteColors write_;
    std::array<std::optional<ColorEdit>, 5> edits_{};
};
