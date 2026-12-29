#include <windows.h>
#include <shellapi.h>
#include <imm.h>
#include "autostart.h"
#include "label_icon.h"
#include "layouts.h"

namespace
{
constexpr wchar_t APP_NAME[] = L"WinStopJumpLang";
constexpr wchar_t APP_TITLE[] = L"WinStopJumpLang 1.4.1";
constexpr wchar_t SETTINGS_KEY[] = L"Software\\WinStopJumpLang";
constexpr wchar_t TWO_LETTER_VALUE[] = L"TwoLetterLabel";
constexpr UINT WM_TRAY = WM_APP + 1;
// Shell hook events update the label at once; the timer covers windows that raise no event.
constexpr UINT POLL_INTERVAL_MS = 100;
constexpr UINT POLL_TOLERANCE_MS = 30;
constexpr UINT MENU_EXIT = 1;
constexpr UINT MENU_AUTOSTART = 2;
constexpr UINT MENU_TWO_LETTER = 3;

UINT taskbarCreated;
UINT shellHook;
NOTIFYICONDATAW tray{sizeof(tray)};
HWND lastWindow;
HWND polledWindow;
HKL polledLayout;
HKL layout;
bool isTwoLetter;
bool isIconShown;

bool ReadFlag(const wchar_t* key, const wchar_t* name)
{
    DWORD value = 0, size = sizeof(value);
    RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_DWORD, nullptr, &value, &size);
    return value != 0;
}

void UpdateIcon()
{
    const bool light = ReadFlag(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"SystemUsesLightTheme");

    HICON previous = tray.hIcon;
    tray.hIcon = CreateLabelIcon(Label(layout, isTwoLetter), GetSystemMetrics(SM_CXSMICON),
        light ? RGB(0, 0, 0) : RGB(255, 255, 255));
    const LCID locale = MAKELCID(LOWORD(reinterpret_cast<ULONG_PTR>(layout)), SORT_DEFAULT);
    if (!GetLocaleInfoW(locale, LOCALE_SLOCALIZEDDISPLAYNAME, tray.szTip, ARRAYSIZE(tray.szTip)))
        lstrcpyW(tray.szTip, L"Unknown language");
    // Either call can time out while Explorer is busy; the timer then tries again.
    isIconShown = Shell_NotifyIconW(NIM_MODIFY, &tray) || Shell_NotifyIconW(NIM_ADD, &tray);
    if (previous) DestroyIcon(previous);
}

bool IsTaskbar(HWND window)
{
    wchar_t name[64] = L"";
    GetClassNameW(window, name, ARRAYSIZE(name));
    for (const wchar_t* shell : {L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"NotifyIconOverflowWindow",
             L"TopLevelWindowForOverflowXamlIsland"})
        if (!lstrcmpW(name, shell)) return true;
    return false;
}

// Keeps the last known layout when the focused window reports none.
void Poll()
{
    HWND window = GetForegroundWindow();
    if (!window || window == tray.hWnd) return;
    const bool isTaskbar = IsTaskbar(window);
    if (!isTaskbar) lastWindow = window;

    GUITHREADINFO info{sizeof(info)};
    HWND target = GetGUIThreadInfo(0, &info) && info.hwndFocus ? info.hwndFocus : window;
    // Console windows report the real layout only through their IME window.
    if (HWND ime = ImmGetDefaultIMEWnd(target)) target = ime;
    const DWORD thread = GetWindowThreadProcessId(target, nullptr);
    HKL current = thread ? GetKeyboardLayout(thread) : nullptr;
    if (!current) return;
    // Focus on the taskbar alone must not change the label: its layout can differ from that of the last window.
    const bool isIgnored = isTaskbar && (window != polledWindow || current == polledLayout);
    polledWindow = window;
    polledLayout = current;
    if (isIgnored || current == layout) return;
    layout = current;
    UpdateIcon();
}

void SwitchLayout()
{
    std::vector<HKL> layouts(GetKeyboardLayoutList(0, nullptr));
    GetKeyboardLayoutList(static_cast<int>(layouts.size()), layouts.data());
    if (!lastWindow || layouts.empty()) return;
    PostMessageW(lastWindow, WM_INPUTLANGCHANGEREQUEST, 0, reinterpret_cast<LPARAM>(NextLayout(layouts, layout)));
    SetForegroundWindow(lastWindow);
}

void ToggleTwoLetter(HWND window)
{
    const DWORD value = !isTwoLetter;
    if (RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, TWO_LETTER_VALUE, REG_DWORD, &value, sizeof(value)))
        MessageBoxW(window, L"Cannot save the label setting.", APP_NAME, MB_ICONERROR);
    isTwoLetter = value != 0;
    UpdateIcon();
}

void ShowMenu(HWND window)
{
    wchar_t path[MAX_PATH] = L"";
    const DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    const bool isPathValid = length && length < ARRAYSIZE(path);
    const std::wstring command = L"\"" + std::wstring(path) + L"\"";
    const bool isAutostart = IsAutostartEnabled(RUN_KEY, APP_NAME, command);

    POINT cursor;
    GetCursorPos(&cursor);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, APP_TITLE);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (isTwoLetter ? MF_CHECKED : 0), MENU_TWO_LETTER, L"Two-letter label");
    AppendMenuW(menu, MF_STRING | (isAutostart ? MF_CHECKED : 0) | (isPathValid ? 0 : MF_GRAYED), MENU_AUTOSTART,
        L"Start with Windows");
    AppendMenuW(menu, MF_STRING, MENU_EXIT, L"Exit");
    // Without this the menu stays open when the user clicks elsewhere.
    SetForegroundWindow(window);
    const UINT selected = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, cursor.x, cursor.y, 0, window, nullptr);
    DestroyMenu(menu);
    if (selected == MENU_TWO_LETTER) ToggleTwoLetter(window);
    if (selected == MENU_AUTOSTART && !SetAutostart(RUN_KEY, APP_NAME, command, !isAutostart))
        MessageBoxW(window, L"Cannot change the startup setting.", APP_NAME, MB_ICONERROR);
    if (selected == MENU_EXIT) DestroyWindow(window);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == taskbarCreated && tray.hWnd)
    {
        UpdateIcon();
        return 0;
    }
    if (message == shellHook && shellHook)
    {
        Poll();
        return 0;
    }
    switch (message)
    {
    case WM_TIMER:
        Poll();
        if (!isIconShown) UpdateIcon();
        return 0;
    case WM_TRAY:
        if (lParam == WM_LBUTTONUP) SwitchLayout();
        if (lParam == WM_RBUTTONUP) ShowMenu(window);
        return 0;
    case WM_SETTINGCHANGE:
        if (lParam && !lstrcmpW(reinterpret_cast<LPCWSTR>(lParam), L"ImmersiveColorSet")) UpdateIcon();
        return 0;
    case WM_DESTROY:
        Shell_NotifyIconW(NIM_DELETE, &tray);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    CreateMutexW(nullptr, TRUE, L"Local\\WinStopJumpLang");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);

    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = APP_NAME;
    RegisterClassW(&windowClass);
    // A hidden top-level window: message-only windows do not receive broadcasts such as TaskbarCreated.
    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW, APP_NAME, APP_NAME, WS_POPUP, 0, 0, 0, 0, nullptr, nullptr,
        instance, nullptr);
    if (!window) return 1;
    // Windows blocks this broadcast from Explorer when the utility runs as administrator.
    ChangeWindowMessageFilterEx(window, taskbarCreated, MSGFLT_ALLOW, nullptr);

    tray.hWnd = window;
    tray.uID = 1;
    tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    tray.uCallbackMessage = WM_TRAY;
    layout = GetKeyboardLayout(0);
    isTwoLetter = ReadFlag(SETTINGS_KEY, TWO_LETTER_VALUE);
    UpdateIcon();
    shellHook = RegisterWindowMessageW(L"SHELLHOOK");
    RegisterShellHookWindow(window);
    SetCoalescableTimer(window, 1, POLL_INTERVAL_MS, nullptr, POLL_TOLERANCE_MS);

    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) DispatchMessageW(&message);
    return 0;
}
