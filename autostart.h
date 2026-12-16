#pragma once
#include <windows.h>
#include <string>

constexpr wchar_t RUN_KEY[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

// True only when the entry starts exactly this command, so a moved executable shows as not registered.
inline bool IsAutostartEnabled(const wchar_t* key, const wchar_t* name, const std::wstring& command)
{
    wchar_t value[MAX_PATH + 3] = L"";
    DWORD size = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_SZ, nullptr, value, &size) == ERROR_SUCCESS
        && command == value;
}

inline bool SetAutostart(const wchar_t* key, const wchar_t* name, const std::wstring& command, bool enable)
{
    if (!enable) return RegDeleteKeyValueW(HKEY_CURRENT_USER, key, name) == ERROR_SUCCESS;
    return RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, command.c_str(),
        static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}
