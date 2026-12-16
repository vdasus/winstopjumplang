# Gotchas

## Console windows report the wrong keyboard layout

**Cause:** they report the real layout only through their IME window. **Fix:** query the thread of
`ImmGetDefaultIMEWnd(target)` when it returns a window (`Poll` in `main.cpp`).

## A message-only window does not receive `TaskbarCreated`

**Cause:** message-only windows do not receive broadcasts. **Fix:** use a hidden top-level window (`WS_POPUP` with
`WS_EX_TOOLWINDOW`) and add the icon again on `TaskbarCreated`.

## The tray menu stays open when the user clicks elsewhere

**Cause:** the window that owns the menu is not in the foreground. **Fix:** call `SetForegroundWindow(window)` before
`TrackPopupMenu`.

## Letters in the icon look gray at 16 px

**Cause:** letter edges fall between pixels. **Fix:** start and end each letter on a whole pixel (`RenderLabel` in
`label_icon.h`).

## A left click does not switch the layout of a window that runs as administrator

**Cause:** Windows blocks messages from a normal process to an elevated window. **Fix:** none in the utility; use
`Win+Space` in that window.

## The label does not follow a layout change while the taskbar has focus

**Cause:** `Poll` skipped the taskbar windows, so the label stayed old until another window got focus. **Fix:** read the
layout of the taskbar too, but update the label only when that layout changes while the taskbar keeps focus. Taskbar
focus alone must not change the label, because the layout of the taskbar can differ from that of the last window.
