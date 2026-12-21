$ErrorActionPreference = 'Stop'

$configPath = Join-Path $PSScriptRoot '..\data\F4SE\Plugins\Weapon Requirements Framework\Skills\Classic Skill System.esp.json'
$configPath = [IO.Path]::GetFullPath($configPath)

if (-not (Test-Path -LiteralPath $configPath -PathType Leaf)) {
    throw "Missing WRF Classic Skill System config: $configPath"
}

$config = Get-Content -LiteralPath $configPath -Raw | ConvertFrom-Json

if ($config.schemaVersion -ne 2) { throw 'schemaVersion must be 2' }
if ($config.module -ne 'weaponSkills') { throw 'module must be weaponSkills' }
if ($config.RequiredPlugin -ne 'Classic Skill System.esp') { throw 'RequiredPlugin must be Classic Skill System.esp' }
if ($config.ProviderPriority -ne 200) { throw 'ProviderPriority must be 200' }
if ($config.Rules.Count -ne 10) { throw "Expected 10 NVSS rules, found $($config.Rules.Count)" }

$expectedSkills = @{
    'NVSS Pistols' = '0xF9C'
    'NVSS Rifles' = '0xF9C'
    'NVSS Shotguns' = '0xF9C'
    'NVSS Sniper Rifles' = '0xF9C'
    'NVSS Heavy Guns' = '0xF9C'
    'NVSS Automatic Guns' = '0xF9C'
    'NVSS Energy Weapons' = '0xF9A'
    'NVSS Explosives' = '0xF9B'
    'NVSS Melee Weapons' = '0xF9F'
    'NVSS Unarmed' = '0xFA5'
}

$expectedPriorities = @{
    'NVSS Explosives' = 40
    'NVSS Energy Weapons' = 30
    'NVSS Shotguns' = 20
    'NVSS Sniper Rifles' = 20
    'NVSS Heavy Guns' = 10
    'NVSS Automatic Guns' = 5
    'NVSS Pistols' = 0
    'NVSS Rifles' = 0
    'NVSS Melee Weapons' = 0
    'NVSS Unarmed' = 0
}

$seen = @{}
foreach ($rule in $config.Rules) {
    if (-not $expectedSkills.ContainsKey($rule.RuleName)) {
        throw "Unexpected rule: $($rule.RuleName)"
    }
    if ($seen.ContainsKey($rule.RuleName)) {
        throw "Duplicate rule: $($rule.RuleName)"
    }
    $seen[$rule.RuleName] = $true

    $skill = $rule.RequiredSkill
    if ($skill.Type -ne 'AV') { throw "$($rule.RuleName): Type must be AV" }
    if ($skill.Plugin -ne 'Classic Skill System.esp') { throw "$($rule.RuleName): wrong skill plugin" }
    if ($skill.FormID -ne $expectedSkills[$rule.RuleName]) {
        throw "$($rule.RuleName): expected local FormID $($expectedSkills[$rule.RuleName]), found $($skill.FormID)"
    }
    if ($skill.FormID -notmatch '^0x[0-9A-Fa-f]{1,4}$') {
        throw "$($rule.RuleName): FormID is not a local hexadecimal ID"
    }
    if ($null -ne $skill.EditorID) { throw "$($rule.RuleName): must use FormID, not EditorID" }
    if ([double]$skill.ScaleFactor -ne 1.0) { throw "$($rule.RuleName): ScaleFactor must be 1.0" }
    if ([double]$rule.RequiredValue -ne 25.0) { throw "$($rule.RuleName): RequiredValue must be 25" }

    $priority = if ($null -eq $rule.Priority) { 0 } else { [int]$rule.Priority }
    if ($priority -ne $expectedPriorities[$rule.RuleName]) {
        throw "$($rule.RuleName): expected priority $($expectedPriorities[$rule.RuleName]), found $priority"
    }
}

foreach ($ruleName in $expectedSkills.Keys) {
    if (-not $seen.ContainsKey($ruleName)) { throw "Missing rule: $ruleName" }
}

Write-Output "Classic Skill System WRF config OK: $configPath"
