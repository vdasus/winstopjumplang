# Decisions

## 2026-12-16 Replace the built-in indicator with an ordinary tray icon

The user hides the Windows indicator, and the utility shows the label as an icon of constant width. When the focused
window reports no layout, the last known label stays. **Why:** the built-in indicator can disappear when a VDI or
remote desktop window gets focus, which shifts the icons to its left.

## 2026-12-16 Combine shell hook events with a 100 ms timer

Shell hook events update the label at once; a coalescable timer (100 ms, 30 ms tolerance) covers windows that raise no
event. **Why:** polling alone delayed the label by up to 0.25 seconds after a layout change.

## 2026-12-16 Align every letter of the label to whole pixels

`RenderLabel` draws each letter large, then scales it so that it starts and ends on a whole pixel. **Why:** letters that
straddled pixels turned gray at 16 px.

## 2026-12-16 Treat autostart as enabled only for the exact current path

`IsAutostartEnabled` compares the whole registered command. **Why:** a moved executable must show as not registered.

## 2026-12-16 Offer the two-letter label as a tray menu item

The check box **Two-letter label** switches between `ENG` and `EN`; the choice is kept in the registry. Three letters
stay the default. **Why:** three letters can be too small to read at 16 px. A settings window for one option would add
code and an extra step, and the menu already holds **Start with Windows**. Two letters are drawn 12 px tall instead of
8 px, because the same height would not make them easier to read.

## 2026-12-16 Release every change of the utility with a SemVer version and a zip

The steps are in `CLAUDE.md`, Release. **Why:** the user wants each deployed version to be numbered and downloadable.

## 2026-12-28 Do not remove foreign layouts in the utility

An option that unloaded layouts missing from the user's language list was written, tested and dropped before release.
**Why:** it had to run inside every remote computer, and the user has many. Windows settings are used instead; see the
README, "An extra layout appears in the remote session".

## 2026-12-31 Draw the two-letter label 10 px tall

At 16 px, two letters are 10 px tall instead of 12 px. **Why:** at 12 px the letters were squeezed to fit the width and
looked stretched next to the other tray icons. The user chose this from six rendered variants; plain Segoe UI text with
9 px capitals was the main alternative. This replaces the 12 px height in the entry about the two-letter label.
