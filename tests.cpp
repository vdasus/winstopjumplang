#include <cstdio>
#include "autostart.h"
#include "label_icon.h"
#include "layouts.h"

static int failures;
#define CHECK(condition) \
    do { if (!(condition)) { ++failures; std::printf("FAILED line %d: %s\n", __LINE__, #condition); } } while (0)

static HKL Handle(LONG_PTR value) { return reinterpret_cast<HKL>(value); }

int main()
{
    CHECK(Label(Handle(0x04090409), false) == L"ENG");
    CHECK(Label(Handle(0x04270427), false) == L"LIT");
    CHECK(Label(Handle(0x04190419), false) == L"RUS");
    CHECK(Label(Handle(static_cast<int>(0xF0000409)), false) == L"ENG"); // sign-extended handle
    CHECK(Label(Handle(0x04090409), true) == L"EN");
    CHECK(Label(Handle(0x04270427), true) == L"LT");
    CHECK(Label(Handle(0x04190419), true) == L"RU");

    const std::vector<HKL> layouts{Handle(1), Handle(2), Handle(3)};
    CHECK(NextLayout(layouts, Handle(1)) == Handle(2));
    CHECK(NextLayout(layouts, Handle(3)) == Handle(1));
    CHECK(NextLayout(layouts, Handle(9)) == Handle(1));

    constexpr wchar_t TEST_KEY[] = L"Software\\WinStopJumpLangTests";
    CHECK(!IsAutostartEnabled(TEST_KEY, L"App", L"\"C:\\a b.exe\""));
    CHECK(SetAutostart(TEST_KEY, L"App", L"\"C:\\a b.exe\"", true));
    CHECK(IsAutostartEnabled(TEST_KEY, L"App", L"\"C:\\a b.exe\""));
    CHECK(!IsAutostartEnabled(TEST_KEY, L"App", L"\"C:\\moved.exe\""));
    CHECK(SetAutostart(TEST_KEY, L"App", L"", false));
    CHECK(!IsAutostartEnabled(TEST_KEY, L"App", L"\"C:\\a b.exe\""));
    RegDeleteKeyW(HKEY_CURRENT_USER, TEST_KEY);

    for (int size : {16, 20, 24, 32})
    {
        HICON icon = CreateLabelIcon(L"ENG", size, RGB(255, 255, 255));
        CHECK(icon != nullptr);
        DestroyIcon(icon);
    }

    for (const wchar_t* label : {L"ENG", L"LIT", L"RUS", L"EN", L"LT", L"RU"})
    {
        const std::vector<BYTE> opacity = RenderLabel(label, 16);
        int letters = 0, rows = 0;
        bool wasInk = false;
        for (int x = 0; x < 16; ++x)
        {
            int peak = 0;
            for (int y = 0; y < 16; ++y) peak = std::max<int>(peak, opacity[y * 16 + x]);
            letters += peak && !wasInk;
            wasInk = peak != 0;
        }
        for (int y = 0; y < 16; ++y)
            rows += std::any_of(&opacity[y * 16], &opacity[y * 16] + 16, [](BYTE value) { return value != 0; });
        CHECK(letters == lstrlenW(label)); // an empty pixel column separates the letters
        CHECK(rows == (letters == 2 ? 12 : 8)); // two letters are taller
        CHECK(std::count(opacity.begin(), opacity.end(), BYTE{255}) >= 10); // some strokes fill whole pixels
    }

    std::puts(failures ? "Tests failed" : "All tests passed");
    return failures;
}
