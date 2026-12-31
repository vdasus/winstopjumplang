# WinStopJumpLang

Keeps the keyboard language label (`ENG`, `LIT`, ...) in a fixed place in the Windows 11 system tray.

![Before and after](demo.gif)

*The animation is an illustration, not a screen recording.*

## The problem

When a VDI or remote desktop window gets focus, the built-in Windows 11 language indicator can disappear. It comes
back when the window loses focus. Each time, the tray icons to its left shift sideways and clicks miss their target.

## The solution

Hide the built-in indicator and run this utility instead. It shows the same three-letter label as an ordinary tray
icon of constant width. When the focused window reports no keyboard layout, the last known label stays.

- Left click: switch to the next keyboard layout.
- Right click: menu with the version, **Two-letter label**, **Start with Windows** and **Exit**.
- **Two-letter label** shows `EN` instead of `ENG`, in letters about 1.25 times taller. Use it when three letters are
  too small to read.
- Follows the light and dark taskbar themes.
- No window, no settings file, no network access. One executable of about 150 KB. In one 60-second measurement it
  used about 3.4 MB of private memory and 0.08% of one CPU core.

## Setup

1. Download `WinStopJumpLang.exe` from [Releases](https://github.com/vdasus/winstopjumplang/releases/latest) or
   [build it](#build), and put it in a permanent folder.
2. [Hide the built-in indicator](#hide-the-built-in-eng-indicator).
3. Run `WinStopJumpLang.exe`. If the icon is in the overflow menu, drag it to the taskbar.
4. To start it at sign-in, right-click the icon and select **Start with Windows**.

### Hide the built-in ENG indicator

Use one of the two ways. Neither needs administrator rights.

**Settings:** open **Time & language > Typing > Advanced keyboard settings** and select
**Use the desktop language bar when it's available**.

**PowerShell:**

```powershell
Get-WinLanguageBarOption                        # note the current values
Set-WinLanguageBarOption -UseLegacyLanguageBar
```

If the indicator is still visible, sign out and sign in again. If a floating language bar appears, run the command
below and select **Hidden** on the **Language Bar** tab:

```powershell
rundll32.exe Shell32.dll,Control_RunDLL input.dll,,{C07337D3-DB2C-4D0B-9A93-B722A6C106E2}
```

To show the built-in indicator again, clear the same check box or see [Uninstall](#uninstall).

### Uninstall

Clear **Start with Windows**, exit the utility and delete the executable. Then delete the saved label setting, if any,
and restore the built-in indicator:

```powershell
Remove-Item HKCU:\Software\WinStopJumpLang -ErrorAction Ignore
Set-WinLanguageBarOption
```

Add `-UseLegacySwitchMode` if `IsLegacySwitchMode` was `True` before the setup.

## An extra layout appears in the remote session

A remote desktop session can contain a keyboard layout that is not in the language list of the remote computer, for
example `ENG RUM` (English with the Russian - Mnemonic layout). It can even be the default layout of that session, so
every new window starts with it. This default is separate from the one on the host: English can be first on the host
and in the language list of the remote computer at the same time.

The utility does not change this. Check the Windows settings:

1. **Order of languages**, on the host and on the remote computer: open **Settings > Time & language >
   Language & region**. Under **Preferred languages**, open the **...** menu next to English and select **Move up**
   until it is first.
2. **Default input method**, on both computers: open **Settings > Time & language > Typing > Advanced keyboard
   settings** and select English under **Override for default input method**.
3. **Remote session:** save your work, sign out and connect again. Closing the remote desktop window is not enough: the
   session keeps the layouts that it has already loaded.
4. If the layout comes back, tell the remote computer to ignore the layout of the host. Run this command on the remote
   computer as administrator, then restart it:

   ```bat
   reg add "HKLM\SYSTEM\CurrentControlSet\Control\Keyboard Layout" /v IgnoreRemoteKeyboardLayout /t REG_DWORD /d 1 /f
   ```

## Build

Requires Visual Studio with the C++ desktop workload. In the **x64 Native Tools Command Prompt**:

```bat
mkdir build
set FLAGS=/nologo /std:c++20 /utf-8 /W4 /WX /O1 /GL /MT /EHsc /DUNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Fobuild\
cl %FLAGS% main.cpp /Fe:build\WinStopJumpLang.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib imm32.lib advapi32.lib
cl %FLAGS% tests.cpp /Fe:build\tests.exe /link user32.lib gdi32.lib advapi32.lib
build\tests.exe
```

## Known limits

- A language without a two-letter ISO 639 code keeps its three-letter label.
- A left click cannot switch the layout of a window that runs as administrator. `Win+Space` still works there.
- If Windows raises no event for a layout change, the label updates within about 0.13 seconds.
- **Start with Windows** does not show whether Task Manager has disabled the startup entry.

## License

Public domain, [Unlicense](LICENSE). The software is provided "as is", without warranty of any kind. The authors are
not liable for any claim or damage that results from its use.
