#include <cstdio>
#include "label_icon.h"
#include "layouts.h"

static int failures;
#define CHECK(condition) \
    do { if (!(condition)) { ++failures; std::printf("FAILED line %d: %s\n", __LINE__, #condition); } } while (0)

static HKL Handle(LONG_PTR value) { return reinterpret_cast<HKL>(value); }

int main()
{
    CHECK(Label(Handle(0x04090409)) == L"ENG");
    CHECK(Label(Handle(0x04270427)) == L"LIT");
    CHECK(Label(Handle(0x04190419)) == L"RUS");
    CHECK(Label(Handle(static_cast<int>(0xF0000409))) == L"ENG"); // sign-extended handle

    const std::vector<HKL> layouts{Handle(1), Handle(2), Handle(3)};
    CHECK(NextLayout(layouts, Handle(1)) == Handle(2));
    CHECK(NextLayout(layouts, Handle(3)) == Handle(1));
    CHECK(NextLayout(layouts, Handle(9)) == Handle(1));

    for (int size : {16, 20, 24, 32})
    {
        HICON icon = CreateLabelIcon(L"ENG", size, RGB(255, 255, 255));
        CHECK(icon != nullptr);
        DestroyIcon(icon);
    }

    std::puts(failures ? "Tests failed" : "All tests passed");
    return failures;
}
