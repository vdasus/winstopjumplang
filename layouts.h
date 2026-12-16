#pragma once
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>

// Three-letter label as Windows shows it, for example ENG.
inline std::wstring Label(HKL layout)
{
    wchar_t text[9] = L"";
    // The low word of a layout handle is the language identifier.
    const LCID locale = MAKELCID(LOWORD(reinterpret_cast<ULONG_PTR>(layout)), SORT_DEFAULT);
    if (!GetLocaleInfoW(locale, LOCALE_SISO639LANGNAME2, text, ARRAYSIZE(text))) return L"???";
    CharUpperW(text);
    return text;
}

// Layout after the current one; the first layout when the current one is last or unknown.
inline HKL NextLayout(const std::vector<HKL>& layouts, HKL current)
{
    const auto found = std::find(layouts.begin(), layouts.end(), current);
    return found == layouts.end() || found + 1 == layouts.end() ? layouts.front() : *(found + 1);
}
