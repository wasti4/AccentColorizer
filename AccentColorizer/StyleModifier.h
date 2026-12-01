#pragma once
#include "framework.h"

#include <unordered_set>

struct StyleBitmaps
{
    std::unordered_set<HBITMAP> classic;
    std::unordered_set<HBITMAP> dark;
    std::unordered_set<HBITMAP> progress;
};

StyleBitmaps FindStyleBitmaps(bool includeMenus, bool includeProgress);
