# Claude Code Usage

A small widget on the taskbar, just left of the tray icons.

- **Ring and number**: how much of your 5-hour limit is used. The ring turns
  amber at 75% and red at 90%.
- **Badge**: blue dot = working, amber `!` = waiting for your answer or
  permission, green check = done. No badge = idle.
- **Click**: opens a panel with the 5-hour and weekly usage, when they reset,
  and your active sessions. Clicking also clears the "done" check.
- **Right click**: refresh usage now, or clear finished sessions.

A session leaves the panel's list 5 minutes after it finishes. The widget
follows the taskbar's light/dark setting, your accent color and display
scaling, and hides while a fullscreen app is in front.

## Settings

- **Taskbar widget style**:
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
- **Usage refresh interval**: minutes between usage checks (default 5).

## Install

Until the mod is in the Windhawk catalog, install it by hand:

1. In Windhawk, click **Create a New Mod**.
2. Replace the template with the contents of
   [claude-code-usage.wh.cpp](claude-code-usage.wh.cpp).
3. Click **Compile Mod**, then **Exit Editing Mode**.

## Setup

1. Enable this mod. The usage ring works right away.
2. For the working / waiting / done status, add the Claude Code hooks:
   download
   [install-hooks.ps1](install-hooks.ps1)
   and run `pwsh -File install-hooks.ps1` (PowerShell 7). It keeps your other
   hooks and backs up `~/.claude/settings.json` first; `-Uninstall` removes
   them again. The hooks need Git Bash, which Claude Code on Windows already
   uses.

Hooks work in the Claude Code CLI, the desktop app's Code tab, and the VS Code
and JetBrains extensions.

## How usage is read

Every few minutes (and shortly after a session finishes) the mod asks
Anthropic's server for the same numbers `/usage` shows, using the login token
in `~/.claude/.credentials.json`. The mod only reads that file. This server
address is not officially documented and may change.

The Claude Code CLI keeps that token fresh while it runs. If you only use the
desktop app, the token can expire; the panel then says so and keeps the last
known numbers until you run `claude` once.

## Resource use

One thread that sleeps until a hook writes a file, the taskbar moves, or the
poll timer fires. One small HTTPS request per poll. The panel exists only while
it is open. Animations run a frame timer only while they play, a quarter of a
second at a time.

## License

MIT
