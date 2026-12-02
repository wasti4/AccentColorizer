#pragma once
#include "framework.h"

#include <memory>
#include <unordered_set>
#include <vector>

struct CloseTheme
{
    void operator()(HTHEME theme) const noexcept
    {
        CloseThemeData(theme);
    }
};

struct StyleBitmaps
{
    StyleBitmaps() = default;
    StyleBitmaps(const StyleBitmaps&) = delete;
    StyleBitmaps& operator=(const StyleBitmaps&) = delete;
    StyleBitmaps(StyleBitmaps&&) = default;
    StyleBitmaps& operator=(StyleBitmaps&&) = default;

    // Keep Windows-owned bitmaps valid through the current read or write pass.
    std::vector<std::unique_ptr<void, CloseTheme>> themes;
    std::unordered_set<HBITMAP> classic;
    std::unordered_set<HBITMAP> dark;
    std::unordered_set<HBITMAP> progress;

    std::unordered_set<HBITMAP> All() const;
};

StyleBitmaps FindStyleBitmaps(bool includeMenus, bool includeProgress, UINT dpi = 0);
