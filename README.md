# Claude Code Usage

Shows what your Claude Code sessions are doing, and how much of your 5-hour
limit is left, in a small widget on the taskbar just left of the tray icons.

![The panel open above the taskbar widget](https://raw.githubusercontent.com/rs4t/claude-code-usage/main/docs/images/panel.png)

- **Badge**: blue dot = working, amber `!` = waiting for your answer or
  permission, green check = done. No badge = idle.
- **Ring and number**: how much of your 5-hour limit is used. The ring turns
  amber at 75% and red at 90%.
- **Click**: opens a panel with the 5-hour and weekly usage, when they reset,
  and your active sessions. Clicking also clears the "done" check.
- **Right click**: refresh usage now, or clear finished sessions.

A session leaves the panel's list 5 minutes after it finishes. The widget
follows the taskbar's light/dark setting, your accent color and display
scaling, and hides while a fullscreen app is in front of the taskbar.

## How it differs from other usage mods

[Taskbar AI Usage](https://windhawk.net/mods/taskbar-ai-usage) and
[Taskbar AI Usage Quota](https://windhawk.net/mods/taskbar-ai-quota) show usage
limits for several AI services. This mod is for Claude Code only, and its main
job is the live session status above: it tells you when a session needs your
answer or has finished. With **Show usage** off, it does only that, with no
network access. It runs in its own process instead of inside Explorer.

## Install

Until the mod is in the Windhawk catalog, install it by hand:

1. In Windhawk, click **Create a New Mod**.
2. Replace the template with the contents of
   [claude-code-usage.wh.cpp](claude-code-usage.wh.cpp).
3. Click **Compile Mod**, then **Exit Editing Mode**.

## Setup

1. Enable this mod. The usage ring works right away.
2. For the session status, add the Claude Code hooks: download
   [install-hooks.ps1](install-hooks.ps1)
   and run `pwsh -File install-hooks.ps1` (PowerShell 7). It keeps your other
   hooks and backs up `~/.claude/settings.json` first. The hooks need Git
   Bash, which Claude Code on Windows already uses.

Hooks work in the Claude Code CLI, the desktop app's Code tab, and the VS Code
and JetBrains extensions.

Each hook writes the first 2000 bytes of its event to
`%LOCALAPPDATA%\windhawk-claude-code-usage`. The mod creates that folder when it starts,
reads and deletes the events, and deletes the folder when it stops. The hooks
never create the folder, so they write nothing while the mod is off.

**To remove everything**, run `pwsh -File install-hooks.ps1 -Uninstall`, then
remove the mod.

## Settings

- **Show usage** (on by default): read your Claude Code sign-in and ask
  Anthropic for your usage (see below). Turn it off for the session status
  only: the widget then shows just the status, and the mod sends nothing over
  the network.
- **Taskbar widget style**:

  | Ring and percentage | Number inside the ring | Percentage only |
  | --- | --- | --- |
  | ![Ring and percentage](https://raw.githubusercontent.com/rs4t/claude-code-usage/main/docs/images/style-ring-and-percent.png) | ![Number inside the ring](https://raw.githubusercontent.com/rs4t/claude-code-usage/main/docs/images/style-number-in-ring.png) | ![Percentage only](https://raw.githubusercontent.com/rs4t/claude-code-usage/main/docs/images/style-percent-only.png) |

  - *Ring and percentage side by side* (default): `◔ 42%`
  - *Number inside the ring*: the number sits in a larger ring, without the
    `%` sign.
  - *Percentage only*: just `42%`, with a small status dot in front. With no
    ring to change color, the number itself turns amber at 75% and red at 90%.
- **Status badge**: turn off the working / waiting / done badge on the widget.
- **Animations**: turn off the panel slide and fade, the bar fill and the ring
  and hover transitions. If Windows' own "Animation effects" setting is off,
  the mod keeps only short fades.
- **Reset times, Weekly usage, Sessions list**: hide those parts of the panel.
- **Usage refresh interval**: minutes between usage checks, 2 to 1440
  (default 5).

## How usage is read

With **Show usage** on, the mod sends `GET
https://api.anthropic.com/api/oauth/usage`, the same request Claude Code's
`/usage` makes, with your Claude Code sign-in token from
`~/.claude/.credentials.json` (or `%CLAUDE_CONFIG_DIR%`). The mod only reads
that file and never writes or refreshes the token. The endpoint is not
officially documented and may change.

Requests go out when the mod starts, every refresh interval, a minute after a
Claude Code turn ends, after the PC wakes from sleep, and when you pick
**Refresh usage**. Nothing is sent when there is no sign-in file or the token
has expired. If the server answers "too many requests", the mod waits at least
15 minutes before asking again.

The Claude Code CLI keeps the token fresh while it runs. If you only use the
desktop app, the token can expire; the panel then says so and keeps the last
known numbers until you run `claude` once.

## Supported setups

Windows 11 with the taskbar at the bottom or top of the screen. The widget
appears on the main taskbar only, and hides when the taskbar is on the left or
right side.

## Resource use

One thread that sleeps until a hook writes a file, the taskbar moves, or the
poll timer fires. One small HTTPS request per poll. The panel exists only while
it is open. Animations run a frame timer only while they play, a quarter of a
second at a time.

## Tests

`tests/selftest.cpp` checks the event parser, the session rules, the usage
parser and the event folder path. Build it with the compiler that ships with
Windhawk; the command is at the top of the file.

## License

MIT
