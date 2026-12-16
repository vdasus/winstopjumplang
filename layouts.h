#pragma once
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>

// Label as Windows shows it, for example ENG, or its two-letter form, EN. A language without a two-letter code keeps
// three letters.
inline std::wstring Label(HKL layout, bool isTwoLetter)
{
    wchar_t text[9] = L"";
    // The low word of a layout handle is the language identifier.
    const LCID locale = MAKELCID(LOWORD(reinterpret_cast<ULONG_PTR>(layout)), SORT_DEFAULT);
    const LCTYPE type = isTwoLetter ? LOCALE_SISO639LANGNAME : LOCALE_SISO639LANGNAME2;
    if (!GetLocaleInfoW(locale, type, text, ARRAYSIZE(text))) return L"???";
    CharUpperW(text);
    return text;
}

// Layout after the current one; the first layout when the current one is last or unknown.
inline HKL NextLayout(const std::vector<HKL>& layouts, HKL current)
{
    const auto found = std::find(layouts.begin(), layouts.end(), current);
    return found == layouts.end() || found + 1 == layouts.end() ? layouts.front() : *(found + 1);
}
