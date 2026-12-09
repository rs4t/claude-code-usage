#Requires -Version 7
<#
Adds (or with -Uninstall removes) the Claude Code hooks that feed the
"Claude Code Usage" Windhawk mod. Existing hooks are kept. A backup of
settings.json is written next to it first.

Each hook is one Git Bash line using only bash builtins: it keeps the first
2000 bytes of the hook's JSON and writes them to %LOCALAPPDATA%\windhawk-claude-code-usage\.
The mod creates that folder while it runs and deletes it when it stops; the
hooks never create it, so they write nothing while the mod is off.

  pwsh -File install-hooks.ps1                 # install / update
  pwsh -File install-hooks.ps1 -Uninstall      # remove
  pwsh -File install-hooks.ps1 -SettingsPath x # another settings file
#>
param(
    [switch]$Uninstall,
    [string]$SettingsPath = (Join-Path ($env:CLAUDE_CONFIG_DIR ?? (Join-Path $HOME '.claude')) 'settings.json')
)
$ErrorActionPreference = 'Stop'

# Matches this script's hooks, including ones from versions that used the
# old claude-tray folder, so re-running replaces them.
$marker = '/claude-tray/|/windhawk-claude-code-usage/'
$command = 'IFS= read -rN 2000 j; printf %s "$j" > "$LOCALAPPDATA/windhawk-claude-code-usage/${EPOCHREALTIME/./}-$$.json" 2>/dev/null; exit 0'

# Event -> matcher ('' = all).
$events = [ordered]@{
    SessionStart      = ''
    UserPromptSubmit  = ''
    PreToolUse        = 'AskUserQuestion|ExitPlanMode'
    PermissionRequest = ''
    PostToolUse       = ''
    Notification      = 'permission_prompt|elicitation_dialog|elicitation_url_dialog|agent_needs_input'
    Stop              = ''
    StopFailure       = ''
    SessionEnd        = ''
}

$settings = [ordered]@{}
if (Test-Path $SettingsPath) {
    $raw = Get-Content $SettingsPath -Raw
    if ($raw.Trim()) {
        $settings = $raw | ConvertFrom-Json -AsHashtable
    }
    Copy-Item $SettingsPath "$SettingsPath.bak-claude-code-usage" -Force
}
if (-not $settings.Contains('hooks')) {
    $settings['hooks'] = [ordered]@{}
}
$hooks = $settings['hooks']

# Drop our own entries from every event, so re-running updates them.
foreach ($name in @($hooks.Keys)) {
    $kept = @(
        foreach ($group in $hooks[$name]) {
            $group['hooks'] = @($group['hooks'] | Where-Object { "$($_['command'])" -notmatch $marker })
            if ($group['hooks'].Count -gt 0) { $group }
        }
    )
    if ($kept.Count -gt 0) { $hooks[$name] = $kept } else { $hooks.Remove($name) }
}

if (-not $Uninstall) {
    foreach ($name in $events.Keys) {
        $group = [ordered]@{}
        if ($events[$name]) { $group['matcher'] = $events[$name] }
        $group['hooks'] = @([ordered]@{ type = 'command'; command = $command; shell = 'bash'; timeout = 5 })
        $hooks[$name] = @(@($hooks[$name]) + @($group) | Where-Object { $_ })
    }
}
if ($hooks.Count -eq 0) { $settings.Remove('hooks') }

$settings | ConvertTo-Json -Depth 64 | Set-Content $SettingsPath -Encoding utf8NoBOM
if ($Uninstall) { "Removed Claude Code Usage hooks from $SettingsPath" }
else { "Added Claude Code Usage hooks to $SettingsPath (backup: $SettingsPath.bak-claude-code-usage)" }
