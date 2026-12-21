param(
    [ValidateSet('debug', 'releasedbg')]
    [string]$Configuration = 'releasedbg',
    [ValidateSet('dear-main', 'wushen-main')]
    [string]$CommonLibF4Profile
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'resolve-roots.ps1')
$roots = Resolve-FO4Roots -StartPath $PSScriptRoot
$projectRoot = $roots.ProjectRoot
$workspaceRoot = $roots.ToolRoot
$buildScript = Join-Path $workspaceRoot 'tools\build\build-cpp.ps1'

if (-not (Test-Path -LiteralPath $buildScript -PathType Leaf)) {
    throw 'Could not find the workspace tools/build/build-cpp.ps1 entry point.'
}

$arguments = @{
    ProjectRoot = $projectRoot
    Target = 'WeaponRequirementsFramework'
    Configuration = $Configuration
}
if ($CommonLibF4Profile) { $arguments.CommonLibF4Profile = $CommonLibF4Profile }
& $buildScript @arguments
