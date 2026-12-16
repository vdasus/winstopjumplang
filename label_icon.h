#pragma once
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>

// Draws the label stretched to the full icon width, so three letters stay readable at 16 px.
inline HICON CreateLabelIcon(const std::wstring& label, int size, COLORREF color)
{
    constexpr int CANVAS_WIDTH = 512, CANVAS_HEIGHT = 160, FONT_HEIGHT = 128;

    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), CANVAS_WIDTH, -CANVAS_HEIGHT, 1, 32, BI_RGB};
    DWORD* canvas = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP canvasBitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&canvas), nullptr, 0);
    info.bmiHeader.biWidth = size;
    info.bmiHeader.biHeight = -size;
    DWORD* pixels = nullptr;
    HBITMAP iconBitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&pixels), nullptr, 0);
    HFONT font = CreateFontW(-FONT_HEIGHT, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    // A 1 bpp mask needs word-aligned rows; alpha in the color bitmap does the real masking.
    const std::vector<BYTE> maskBits((size + 15) / 16 * 2 * size);
    HBITMAP mask = CreateBitmap(size, size, 1, 1, maskBits.data());

    HICON icon = nullptr;
    if (canvas && pixels && font && mask)
    {
        HGDIOBJ oldBitmap = SelectObject(dc, canvasBitmap);
        HGDIOBJ oldFont = SelectObject(dc, font);
        SetTextColor(dc, RGB(255, 255, 255));
        SetBkMode(dc, TRANSPARENT);
        TextOutW(dc, 8, 0, label.c_str(), static_cast<int>(label.size()));
        GdiFlush();
        SelectObject(dc, oldFont);
        SelectObject(dc, oldBitmap);

        int left = CANVAS_WIDTH, top = CANVAS_HEIGHT, right = 0, bottom = 0;
        for (int y = 0; y < CANVAS_HEIGHT; ++y)
            for (int x = 0; x < CANVAS_WIDTH; ++x)
                if (canvas[y * CANVAS_WIDTH + x])
                {
                    left = std::min(left, x), right = std::max(right, x + 1);
                    top = std::min(top, y), bottom = std::max(bottom, y + 1);
                }

        const DWORD rgb = GetRValue(color) << 16 | GetGValue(color) << 8 | GetBValue(color);
        const int height = size * 5 / 8, offset = (size - height) / 2;
        for (int y = 0; right > left && y < height; ++y)
            for (int x = 0; x < size; ++x)
            {
                const int x0 = left + (right - left) * x / size, x1 = left + (right - left) * (x + 1) / size;
                const int y0 = top + (bottom - top) * y / height, y1 = top + (bottom - top) * (y + 1) / height;
                int covered = 0;
                for (int sy = y0; sy < y1; ++sy)
                    for (int sx = x0; sx < x1; ++sx) covered += canvas[sy * CANVAS_WIDTH + sx] != 0;
                const int area = std::max(1, (x1 - x0) * (y1 - y0));
                pixels[(y + offset) * size + x] = static_cast<DWORD>(covered * 255 / area) << 24 | rgb;
            }

        ICONINFO iconInfo{TRUE, 0, 0, mask, iconBitmap};
        icon = CreateIconIndirect(&iconInfo);
    }

    DeleteObject(mask);
    DeleteObject(font);
    DeleteObject(iconBitmap);
    DeleteObject(canvasBitmap);
    DeleteDC(dc);
    return icon;
}
