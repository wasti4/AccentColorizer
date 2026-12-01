#pragma once
#include "ColorHelper.h"

#include <unordered_map>
#include <unordered_set>
#include <vector>

using BitmapPixels = std::vector<BYTE>;
enum class PixelTint { ThemeAccent, DarkThemeAccent, ProgressAccent };
enum class TintResult { Changed, AlreadyMatching, NoAccentPixels, WarningAccent };

bool ReadBitmapPixels(HBITMAP bitmap, BitmapPixels& pixels);
TintResult TintBitmapPixels(BitmapPixels& pixels, const hsv_t& accent, PixelTint tint);

class BitmapEdits
{
public:
    bool Apply(HBITMAP bitmap, const hsv_t& accent, PixelTint tint);
    bool RestoreAll(const std::unordered_set<HBITMAP>& verified);
    void DiscardExpired(const std::unordered_set<HBITMAP>& available);
    size_t WriteCount() const { return writeCount_; }

private:
    struct Edit
    {
        BitmapPixels original;
        BitmapPixels applied;
    };
    using Edits = std::unordered_map<HBITMAP, Edit>;

    bool Replace(Edits::iterator edit, const BitmapPixels& current, BitmapPixels replacement);
    Edits edits_;
    size_t writeCount_ = 0;
};
