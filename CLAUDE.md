# WinStopJumpLang

A Windows 11 tray utility that shows the keyboard language label (`ENG`, `LIT`, ...) as an icon of constant width.
It is for people whose tray icons shift when a VDI or remote desktop window gets focus and the built-in indicator
disappears.

## Build, test, run

In the **x64 Native Tools Command Prompt** (source: [README, Build](README.md#build)):

```bat
mkdir build
set FLAGS=/nologo /std:c++20 /utf-8 /W4 /WX /O1 /GL /MT /EHsc /DUNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Fobuild\
cl %FLAGS% main.cpp /Fe:build\WinStopJumpLang.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib imm32.lib advapi32.lib
cl %FLAGS% tests.cpp /Fe:build\tests.exe /link user32.lib gdi32.lib advapi32.lib
build\tests.exe
```

`tests.exe` returns the number of failed checks. Run the utility with `build\WinStopJumpLang.exe`; exit a running
instance first, because a second one closes at once.

## Release

Every change to the utility that is pushed gets a new version and a GitHub release with a zip. Documentation-only
changes do not.

1. Choose the version by [SemVer](https://semver.org): fix = patch, new feature = minor, incompatible change = major.
   Set it in `APP_TITLE` in `main.cpp`.
2. Build, and run `build\tests.exe`. When the icon changes, update `demo.gif`.
3. Create `build/WinStopJumpLang-<version>.zip` with `WinStopJumpLang.exe` and `LICENSE` (as `LICENSE.txt`).
4. Commit, tag the commit `v<version>`, push `main` and the tag.
5. `gh release create v<version> build/WinStopJumpLang-<version>.zip build/WinStopJumpLang.exe --verify-tag --title v<version> --notes "<changes>"`

## Environment

- **Runtime / SDK**: Windows 11 x64; C++20, Win32 API only, static C runtime (`/MT`)
- **Tools**: Visual Studio with the C++ desktop workload (`cl`); no project file, package manager or CI
- **Services**: none; the utility has no network access
- **Configuration**: no settings file and no secrets. **Two-letter label** writes the DWORD `TwoLetterLabel`
  under `HKCU\Software\WinStopJumpLang`. **Start with Windows** writes the value `WinStopJumpLang` under
  `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. The version is in `APP_TITLE` in `main.cpp`
- **Deploy target**: [GitHub Releases](https://github.com/vdasus/winstopjumplang/releases/latest); setup steps are in
  [README, Setup](README.md#setup), release steps in [Release](#release)

## Project wiki

This repo keeps its own small wiki so that a fresh session can continue without the old chat.
Read this section first; follow it without being asked.

| File | Holds |
|------|-------|
| `CLAUDE.md` (this file) | What the project is, how to build, test and run it, environment, this section |
| `docs/DECISIONS.md` | Decisions that shape the code: what, why, date. Newest last |
| `docs/GOTCHAS.md` | Traps already hit: symptom, cause, fix. One entry per trap |
| `docs/<yyyy-mm-dd>-handoff-<slug>.md` | State for the next session. Only the newest one is current |
| `temp/` (repo root, always git-ignored) | Unresolved sensitive matters: open security holes, exploitable bugs, incident details. Never committed |

At the start of a session: if a `docs/*-handoff-*.md` exists, read the newest one before anything else,
then every file in `temp/`.

### Commands

Each command also works as a phrase. The slash commands are in `.claude/commands/`.

| Command | Also said as | Do |
|---------|--------------|----|
| `/stash` | `/dev-wiki stash`, `/vhandoff`, "подготовься к запуску с пустым контекстом", "prepare for a fresh session" | First do `/decisions` and `/gotcha` for this session, and `/env` if build files, services or settings changed. Then write `docs/<yyyy-mm-dd>-handoff-<slug>.md`: **Goal**, **State** (done, file paths, branch, last commit), **Decisions** (agreed in this session, with why; link to `docs/DECISIONS.md`), **Dead ends** (tried, failed, why), **Next steps** (numbered; the first one concrete enough to start at once). Delete older handoff files. Anything unresolved and sensitive goes to `temp/<yyyy-mm-dd>-<slug>.md` with the same headings, not to the handoff; the handoff does not mention it. Reply with the path and the line `Read <path> and continue from Next steps.` |
| `/decisions` | "запиши важные решения", "record the decisions" | Add every decision of this session that is not in `docs/DECISIONS.md` yet |
| `/gotcha [what]` | "сохрани gotcha", "запомни грабли", "save this gotcha" | Add the trap to `docs/GOTCHAS.md`; no argument: the last trap hit in this session |
| `/env` | "обнови окружение", "update the environment" | Update **Environment** in this file from the repo (SDKs, tools, services, config) |
| "продолжай" | `/vresume`, "continue", "дальше" — in a session that has not done any work yet | Read the newest handoff and the files it points to; compare its **State** with `git status` and `git log -1` and say in one line what differs. Then start on **Next steps** from the first one not done. No handoff: say so and ask what to do |

Without being asked, at the end of a task: a non-obvious fix after debugging → add a gotcha;
a design choice the user made or confirmed → add a decision. Say so in one line.

### Entry formats

```markdown
## <yyyy-mm-dd> <Decision in a few words>

<What was decided.> **Why:** <reason, constraint, rejected alternative.>
```

```markdown
## <Symptom as seen: error text, wrong behaviour>

**Cause:** <why it happens.> **Fix:** <what to do; command or code verbatim.>
```

### Rules

- Generated files in English, neutral register; chat in the user's language.
- No secrets in any file: name the setting and where it lives, never its value.
- `docs/` holds only what is safe to publish. An open security hole, an exploitable bug or an
  incident in progress goes to `temp/`, never to `docs/`, a commit message or `CLAUDE.md`, not even
  as "security issue, being fixed". Before writing to `temp/`, check `git check-ignore -q temp/`;
  not ignored: add `/temp/` to `.gitignore` first. Once fixed, move to `docs/` only what is safe to
  publish (for example a gotcha without the exploit), then delete the `temp/` file.
- Link, don't copy: the README, `docs/DECISIONS.md` and the code are the sources; a handoff points to them.
- Keep `CLAUDE.md` short: details belong in `docs/`.
