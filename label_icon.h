#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

// Returns size * size opacity values. Every letter starts and ends on a whole pixel: at 16 px, letters that
// straddle pixels turn gray.
inline std::vector<BYTE> RenderLabel(const std::wstring& label, int size)
{
    constexpr int CANVAS = 256, FONT_HEIGHT = 128, MARGIN = 40;
    constexpr double CONTRAST = 0.7; // below 1 brightens partly covered pixels

    struct Glyph { std::vector<DWORD> pixels; int left = CANVAS, right = 0, width = 0; };
    std::vector<Glyph> glyphs;
    std::vector<BYTE> result(size * size);
    int top = CANVAS, bottom = 0, ink = 0;

    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), CANVAS, -CANVAS, 1, 32, BI_RGB};
    DWORD* canvas = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&canvas), nullptr, 0);
    HFONT font = CreateFontW(-FONT_HEIGHT, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI Semibold");
    if (canvas && font)
    {
        HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
        HGDIOBJ oldFont = SelectObject(dc, font);
        SetTextColor(dc, RGB(255, 255, 255));
        SetBkMode(dc, TRANSPARENT);
        for (const wchar_t letter : label)
        {
            PatBlt(dc, 0, 0, CANVAS, CANVAS, BLACKNESS);
            TextOutW(dc, MARGIN, 0, &letter, 1);
            GdiFlush();
            Glyph glyph;
            glyph.pixels.assign(canvas, canvas + CANVAS * CANVAS);
            for (int y = 0; y < CANVAS; ++y)
                for (int x = 0; x < CANVAS; ++x)
                    if (glyph.pixels[y * CANVAS + x])
                    {
                        glyph.left = std::min(glyph.left, x), glyph.right = std::max(glyph.right, x + 1);
                        top = std::min(top, y), bottom = std::max(bottom, y + 1);
                    }
            if (glyph.right <= glyph.left) continue;
            ink += glyph.right - glyph.left;
            glyphs.push_back(std::move(glyph));
        }
        SelectObject(dc, oldFont);
        SelectObject(dc, oldBitmap);
    }
    DeleteObject(font);
    DeleteObject(bitmap);
    DeleteDC(dc);
    if (glyphs.empty()) return result;

    // Two letters leave room for taller ones; above 5/8 they must be squeezed to fit and look stretched.
    const int height = glyphs.size() > 2 ? size / 2 : size * 5 / 8, gap = std::max(1, size / 16);
    const int gaps = gap * (static_cast<int>(glyphs.size()) - 1);
    const double natural = static_cast<double>(height) / (bottom - top);
    const double scale = std::min(natural, static_cast<double>(size - gaps) / ink);
    int total = gaps;
    for (Glyph& glyph : glyphs)
        total += glyph.width = std::max(1, static_cast<int>((glyph.right - glyph.left) * scale));
    // Rounding down leaves spare pixels: give each to the letter that lost most.
    const auto loss = [scale](const Glyph& glyph) { return (glyph.right - glyph.left) * scale - glyph.width; };
    for (; scale < natural && total < size; ++total)
        ++std::max_element(glyphs.begin(), glyphs.end(),
            [&](const Glyph& a, const Glyph& b) { return loss(a) < loss(b); })->width;

    int start = std::max(0, (size - total) / 2);
    const int offset = (size - height) / 2;
    for (const Glyph& glyph : glyphs)
    {
        const int width = glyph.right - glyph.left;
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < glyph.width && start + x < size; ++x)
            {
                const int x0 = glyph.left + width * x / glyph.width;
                const int x1 = glyph.left + width * (x + 1) / glyph.width;
                const int y0 = top + (bottom - top) * y / height, y1 = top + (bottom - top) * (y + 1) / height;
                int covered = 0;
                for (int sy = y0; sy < y1; ++sy)
                    for (int sx = x0; sx < x1; ++sx) covered += glyph.pixels[sy * CANVAS + sx] != 0;
                const double coverage = static_cast<double>(covered) / std::max(1, (x1 - x0) * (y1 - y0));
                result[(y + offset) * size + start + x] = static_cast<BYTE>(std::lround(255 * std::pow(coverage, CONTRAST)));
            }
        start += glyph.width + gap;
    }
    return result;
}

inline HICON CreateLabelIcon(const std::wstring& label, int size, COLORREF color)
{
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB};
    DWORD* pixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&pixels), nullptr, 0);
    // A 1 bpp mask needs word-aligned rows; alpha in the color bitmap does the real masking.
    const std::vector<BYTE> maskBits((size + 15) / 16 * 2 * size);
    HBITMAP mask = CreateBitmap(size, size, 1, 1, maskBits.data());

    HICON icon = nullptr;
    if (pixels && mask)
    {
        const DWORD rgb = GetRValue(color) << 16 | GetGValue(color) << 8 | GetBValue(color);
        const std::vector<BYTE> opacity = RenderLabel(label, size);
        for (size_t i = 0; i < opacity.size(); ++i) pixels[i] = static_cast<DWORD>(opacity[i]) << 24 | rgb;
        ICONINFO iconInfo{TRUE, 0, 0, mask, bitmap};
        icon = CreateIconIndirect(&iconInfo);
    }
    DeleteObject(mask);
    DeleteObject(bitmap);
    return icon;
}
