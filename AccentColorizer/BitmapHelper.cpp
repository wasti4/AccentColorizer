#include "BitmapHelper.h"

#include <algorithm>
#include <utility>

namespace
{
    constexpr size_t maxBitmapBytes = 16 * 1024 * 1024;

    LONG WriteBitmapPixels(HBITMAP bitmap, const BitmapPixels& pixels)
    {
        return SetBitmapBits(bitmap, static_cast<DWORD>(pixels.size()), pixels.data());
    }

    bool ShouldTint(const hsv_t& source, PixelTint tint)
    {
        const bool isBlue = source.h >= 175 && source.h <= 255;
        const bool isGreen = source.h >= 85 && source.h <= 165;
        return source.s > 0 && (isBlue || (tint == PixelTint::ProgressAccent && isGreen));
    }

    rgb_t TintPixel(hsv_t source, const hsv_t& accent, PixelTint tint, BYTE alpha)
    {
        if (tint == PixelTint::ProgressAccent)
            return ApplyAccent(source, accent);

        // The stock Windows 11 fills are #0078D4 in light mode and #60CDFF in dark mode.
        const bool dark = tint == PixelTint::DarkThemeAccent;
        const double baseValue = dark ? 255.0 : 212.0;
        const double baseSaturation = dark ? (255.0 - 96.0) / 255.0 : 1.0;
        const double opacity = source.v <= alpha ? alpha / 255.0 : 1.0;
        const double value = (std::min)(source.v / opacity, 255.0);
        const double mapped = value <= baseValue ? value * accent.v / baseValue
            : accent.v + (value - baseValue) * (255.0 - accent.v) / (255.0 - baseValue);

        source.h = accent.h;
        source.s = (std::min)(source.s / baseSaturation * accent.s, 1.0);
        source.v = mapped * opacity;
        return hsv2rgb(source);
    }

    enum class BitmapRead { Missing, Unreadable, Ready };

    BitmapRead ReadPixels(HBITMAP bitmap, BitmapPixels& pixels)
    {
        BITMAP info{};
        if (!bitmap || GetObjectW(bitmap, sizeof(info), &info) != sizeof(info))
            return BitmapRead::Missing;
        if (info.bmBitsPixel != 32 || info.bmPlanes != 1 || info.bmWidth <= 0 ||
            info.bmHeight <= 0 || info.bmWidthBytes <= 0)
            return BitmapRead::Unreadable;

        const auto rowBytes = static_cast<size_t>(info.bmWidthBytes);
        const auto rows = static_cast<size_t>(info.bmHeight);
        if (rowBytes % 4 != 0 || rowBytes / 4 != static_cast<size_t>(info.bmWidth) ||
            rows > maxBitmapBytes / rowBytes)
            return BitmapRead::Unreadable;

        BitmapPixels buffer(rowBytes * rows);
        const auto bytes = static_cast<LONG>(buffer.size());
        if (GetBitmapBits(bitmap, bytes, buffer.data()) != bytes)
            return BitmapRead::Unreadable;

        pixels = std::move(buffer);
        return BitmapRead::Ready;
    }
}

bool ReadBitmapPixels(HBITMAP bitmap, BitmapPixels& pixels)
{
    return ReadPixels(bitmap, pixels) == BitmapRead::Ready;
}

TintResult TintBitmapPixels(BitmapPixels& pixels, const hsv_t& accent, PixelTint tint)
{
    // Keep normal progress distinct from the red error and amber pause states.
    if (tint == PixelTint::ProgressAccent && accent.s >= 0.25 && (accent.h <= 65 || accent.h >= 345))
        return TintResult::WarningAccent;

    bool eligible = false;
    bool changed = false;
    for (size_t i = 0; i + 3 < pixels.size(); i += 4)
    {
        if (pixels[i + 3] == 0)
            continue;
        const auto source = ColorToHsv(RGB(pixels[i + 2], pixels[i + 1], pixels[i]));
        if (!ShouldTint(source, tint))
            continue;

        eligible = true;
        const auto color = TintPixel(source, accent, tint, pixels[i + 3]);
        const auto b = ToColorByte(color.b);
        const auto g = ToColorByte(color.g);
        const auto r = ToColorByte(color.r);
        if (pixels[i] != b || pixels[i + 1] != g || pixels[i + 2] != r)
        {
            changed = true;
            pixels[i] = b;
            pixels[i + 1] = g;
            pixels[i + 2] = r;
        }
    }
    if (changed)
        return TintResult::Changed;
    return eligible ? TintResult::AlreadyMatching : TintResult::NoAccentPixels;
}

bool BitmapEdits::Apply(HBITMAP bitmap, const hsv_t& accent, PixelTint tint)
{
    BitmapPixels current;
    if (!ReadBitmapPixels(bitmap, current))
        return true;

    auto edit = edits_.find(bitmap);
    if (edit != edits_.end() && current != edit->second.applied)
    {
        edits_.erase(edit);
        edit = edits_.end();
    }

    auto replacement = edit == edits_.end() ? current : edit->second.original;
    TintBitmapPixels(replacement, accent, tint);
    if (replacement == current)
        return true;

    if (edit == edits_.end())
        edit = edits_.emplace(bitmap, Edit{current, current}).first;
    return Replace(edit, current, std::move(replacement));
}

bool BitmapEdits::RestoreAll(const std::unordered_set<HBITMAP>& verified)
{
    bool success = true;
    for (auto pending = edits_.begin(); pending != edits_.end();)
    {
        const auto edit = pending++;
        const auto bitmap = edit->first;
        BitmapPixels current;
        const auto read = ReadPixels(bitmap, current);
        if (read == BitmapRead::Missing || (read == BitmapRead::Ready && current != edit->second.applied))
        {
            edits_.erase(edit);
        }
        else if (read == BitmapRead::Unreadable || verified.count(bitmap) == 0 ||
            !Replace(edit, current, edit->second.original))
        {
            success = false;
        }
    }
    return success;
}

void BitmapEdits::DiscardExpired(const std::unordered_set<HBITMAP>& available)
{
    for (auto edit = edits_.begin(); edit != edits_.end();)
    {
        if (available.count(edit->first) == 0)
        {
            BitmapPixels current;
            const auto read = ReadPixels(edit->first, current);
            const bool expired = read == BitmapRead::Missing ||
                (read == BitmapRead::Ready && current != edit->second.applied);
            if (expired)
            {
                edit = edits_.erase(edit);
                continue;
            }
        }
        ++edit;
    }
}

bool BitmapEdits::Replace(Edits::iterator edit, const BitmapPixels& current, BitmapPixels replacement)
{
    const auto bitmap = edit->first;
    const auto bytes = static_cast<LONG>(replacement.size());
    const auto written = WriteBitmapPixels(bitmap, replacement);
    if (written > 0)
        ++writeCount_;
    if (written == bytes)
        edit->second.applied = std::move(replacement);
    else if (written > 0 && WriteBitmapPixels(bitmap, current) != bytes)
    {
        BitmapPixels remaining;
        if (ReadBitmapPixels(bitmap, remaining) && remaining.size() == current.size())
            edit->second.applied = std::move(remaining);
    }

    if (edit->second.applied == edit->second.original)
        edits_.erase(edit);
    return written == bytes;
}
