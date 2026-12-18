# calendar-win

A small, fast calendar widget for Windows 11, built in plain C++ with Win32, Direct2D, DirectWrite and the DWM acrylic backdrop.

It's a single native `.exe` of a few hundred KB, with no .NET, Electron, web view or installer, and nothing extra to ship.

## Features

- **Native Windows 11 look:** acrylic (frosted-glass) background, rounded corners, system shadow, Segoe UI Variable, your Windows accent color, and automatic light/dark mode.
- **Widget-style window:** no title bar, no resize, no maximize. Drag it by any empty area. It opens centered on the monitor your mouse is on.
- **Behaves like a flyout:** it has no taskbar or Alt+Tab entry and closes as soon as you click anywhere else. Launch it again to bring it back. If it's already open, launching it recenters it on today.
- **Week numbers** on the left: ISO 8601 when weeks start on Monday, otherwise the week containing January 1 is week 1.
- **Fiscal weeks** on the right, plus a fiscal year / quarter / period label in the header (see [Fiscal calendar](#fiscal-calendar)).
- **Go to any date** by typing it.
- **Copy a date** to the clipboard with one key.
- **Follows your Windows region settings** for month and day names, date order and (optionally) the first day of the week.
- **Sharp at any scale:** per-monitor DPI aware.

## Keyboard and mouse

| Key | Action |
|---|---|
| `Page Down` / `Page Up` | Next / previous month |
| `←` `→` `↑` `↓` | Move the selected day (one day / one week) |
| `Home` or `T` | Back to today |
| `G` | Go to a date |
| `Enter` | Copy the selected day (or today), without the year, and close |
| `S` | Settings |
| `Esc` | Close the go-to box or settings, otherwise close the widget |

- The mouse wheel and the header chevrons change months.
- Clicking a day selects it.
- The footer hints and today's date are clickable.

When you change months with `Page Up`/`Page Down`, the selected day carries over to the new month. If that month is shorter, it uses the last day instead.

### Go to date (`G`)

| Input | Goes to |
|---|---|
| `5/28` | May 28 of the year currently shown |
| `5/28/2027`, `5/28/27` | May 28, 2027 |
| `5/2027` | May 2027 |
| `2027` | The same month in 2027 |
| `may`, `may 28`, `dec 2027`, `28 may 2027` | Month names work too |
| `today` | Today |
| `FW12` | Fiscal week 12 of the fiscal year currently shown (selects that week's Monday) |
| `FW12 2027`, `FW12/27` | Fiscal week 12 of FY2027 |

The order of numeric dates (M/D, D/M or Y/M/D) follows your Windows short-date setting.

## Settings

Press `S` or click **Settings** in the footer. Changes apply immediately and are saved to `%APPDATA%\CalendarWin\settings.ini`. You can also edit that file by hand:

```ini
[Calendar]
WeekStart=monday          ; auto | sunday | monday  (auto = Windows region setting)
ShowWeekNumbers=true
ShowFiscalWeeks=true
ShowFiscalPeriod=true
```

## Fiscal calendar

The fiscal column uses a common retail **52/53-week calendar**:

- The fiscal year ends on the **Sunday nearest January 31**, and the next one starts the following Monday.
- Fiscal weeks run **Monday to Sunday**. For fiscal week numbers to line up with the rows, keep the week start set to Monday.
- A fiscal year is named after the calendar year it starts in. For example, FY2026 runs from Feb 2, 2026 to Jan 31, 2027.
- Periods follow a **4-4-5** pattern per quarter. In 53-week years, the extra week joins period 12.

The header label (e.g. `FY26 · Q4 · P10`) describes the fiscal period the middle of the displayed month falls in.

## Download

Each release on the [Releases page](https://github.com/carlitorendon/calendar-win/releases) has a ready-to-run `Calendar.exe`. Nothing needs to be installed to run it. With the [GitHub CLI](https://cli.github.com/), download the latest one with:

```powershell
gh release download -R carlitorendon/calendar-win -p Calendar.exe
```

In a clone of this repo, `tools\update.ps1` downloads the latest release into `build\`, the same place `build.cmd` puts it, so computers that build and computers that only download use the same path. It does nothing if you already have that version (or a newer local build, unless you pass `-Force`), closes a running copy before replacing it, and doesn't need `gh`:

```powershell
powershell -File tools\update.ps1
```

The exe isn't code-signed. A copy downloaded with a browser gets the Windows "downloaded from the internet" mark, so SmartScreen may warn the first time you run it: choose **More info** > **Run anyway**, or run `Unblock-File .\Calendar.exe`. Copies downloaded with `gh` don't get the mark.

The version is shown in the settings panel (`S`) and in the exe's **Properties** > **Details**.

## Requirements

- Windows 11 (the acrylic backdrop needs Windows 11 22H2 or later).
- To build: Visual Studio 2022 or later with the **Desktop development with C++** workload. The free **Build Tools for Visual Studio** is enough, for example:

  ```powershell
  winget install Microsoft.VisualStudio.BuildTools --override "--passive --wait --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
  ```

## Building

```bat
build.cmd
```

The script finds Visual Studio with `vswhere`, compiles the icon resource and `src\calendar.cpp`, and produces `build\Calendar.exe`. The C runtime is linked statically, so the exe has no runtime dependencies.

The version comes from `git describe`: `1.2.3` on a tagged commit, `1.2.3-4-gabc1234` four commits later, with `-dirty` if there are uncommitted changes, and `0.0.0-dev` when there's no tag. Set `APP_VERSION` (e.g. `v1.2.3`) to override it.

To run the unit tests for the date math, fiscal calendar, week numbers and go-to parsing:

```bat
test.cmd
```

It builds `build\tests.exe` from `tests\tests.cpp`, which includes `src\calendar.cpp` directly, and runs it. The exit code is non-zero if any check fails.

The app icon (`assets\calendar.ico`) is generated by `tools\make-icon.ps1`. Rerun it with PowerShell 7 (`pwsh -File tools\make-icon.ps1`) after changing the design.

## Releasing

Releases use [semantic versioning](https://semver.org/) and are made by pushing a version tag:

```powershell
git tag v1.2.3
git push origin v1.2.3
```

The [Release workflow](.github/workflows/release.yml) then runs the unit tests, builds `Calendar.exe` with that version, and publishes a GitHub Release with the exe attached and release notes listing the commit messages since the previous release. If the tests fail, nothing is published. To rebuild an existing tag's release, run the workflow by hand from the **Actions** tab and give it the tag.

## Tips

- Pin `Calendar.exe` to the Start menu (or the taskbar as a launcher), or start it from your favorite launcher. Running it while it's already open just re-summons it.
- To assign a global hotkey, create a shortcut to `Calendar.exe` and set **Shortcut key** in its properties.

## License

[MIT](LICENSE)
