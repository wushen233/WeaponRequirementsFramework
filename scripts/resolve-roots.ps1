# Bootstrap the shared FO4 module; isolated publication closures carry a sibling copy.
$fo4ModulePath = Join-Path $PSScriptRoot 'WorkspaceRoots.psm1'
if (-not (Test-Path -LiteralPath $fo4ModulePath -PathType Leaf)) {
    $fo4SearchRoots = @($PSScriptRoot)
    $fo4Common = & git.exe -C $PSScriptRoot rev-parse --path-format=absolute --git-common-dir 2>$null
    if ($LASTEXITCODE -eq 0 -and $fo4Common) {
        $fo4SearchRoots += Split-Path -Parent ([string]($fo4Common | Select-Object -First 1))
    }
    $fo4ModulePath = $null
    foreach ($fo4Start in $fo4SearchRoots) {
        $fo4Cursor = Get-Item -LiteralPath $fo4Start
        while ($null -ne $fo4Cursor) {
            $fo4Marker = Join-Path $fo4Cursor.FullName 'game.workspace.json'
            if (Test-Path -LiteralPath $fo4Marker -PathType Leaf) {
                $fo4Identity = Get-Content -LiteralPath $fo4Marker -Raw | ConvertFrom-Json
                if ($fo4Identity.game -ne 'FO4') { throw "Expected FO4 game.workspace.json: $fo4Marker" }
                $fo4ModulePath = Join-Path $fo4Cursor.FullName 'tools/lib/WorkspaceRoots.psm1'
                break
            }
            $fo4Cursor = $fo4Cursor.Parent
        }
        if ($fo4ModulePath) { break }
    }
}
if (-not $fo4ModulePath -or -not (Test-Path -LiteralPath $fo4ModulePath -PathType Leaf)) {
    throw 'FO4 shared WorkspaceRoots.psm1 not found; use a marked FO4 workspace or a publication closure with its module snapshot.'
}
Import-Module -Name $fo4ModulePath -Force -ErrorAction Stop
