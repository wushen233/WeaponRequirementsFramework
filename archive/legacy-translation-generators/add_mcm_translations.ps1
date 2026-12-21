param(
    [string]$Language  # "en" or "cn"
)

$basePath = "D:\UserData\Desktop\commonlibf4-template\projects\WeaponRequirementsFramework\Interface\Translations"

if ($Language -eq "en") {
    $outFile = Join-Path $basePath "Weapon Requirements Framework_en.txt"
} else {
    $outFile = Join-Path $basePath "Weapon Requirements Framework_cn.txt"
}

Write-Host "Writing to: $outFile"

# Build key-value pairs
$pairs = @()

function Add-KV([string]$k, [string]$v) {
    return @{Key = "`$$k"; Value = $v}
}

if ($Language -eq "en") {
    $pairs += Add-KV "WRF_MCM_DisplayName" "Weapon Requirements Framework"
    $pairs += Add-KV "WRF_MCM_Title" "<p align='center'><font size='30'>Weapon Requirements Settings</font></p>"
    $pairs += Add-KV "WRF_MCM_SectionModControl" "Mod Control"
    $pairs += Add-KV "WRF_MCM_ModEnabled" "Enable Mod"
    $pairs += Add-KV "WRF_MCM_ModEnabledHelp" "Turn all mod functions on or off."
    $pairs += Add-KV "WRF_MCM_DebugMode" "Enable Debug Logging"
    $pairs += Add-KV "WRF_MCM_DebugModeHelp" "Output detailed weapon requirement calculations to the F4SE log. Log path: Documents\My Games\Fallout4\F4SE\Weapon Requirements Framework.log"
    $pairs += Add-KV "WRF_MCM_PageRequirements" "Weapon Requirement Adjustments (Rule Settings)"
    $pairs += Add-KV "WRF_MCM_SectionStrengthMode" "Strength Calculation Mode Selection"
    $pairs += Add-KV "WRF_MCM_StrengthCalcMode" "Strength Requirement Calculation Mode"
    $pairs += Add-KV "WRF_MCM_StrengthCalcModeHelp" "Select the strength calculation method. [JSON-Weapon/Keyword] Match weapon EditorID or keyword against JSON rule files. [JSON-Weight Range] Match weapon weight range against JSON rule files."
    $pairs += Add-KV "WRF_MCM_StrengthCalcModeOpt0" "JSON-Weapon/Keyword"
    $pairs += Add-KV "WRF_MCM_StrengthCalcModeOpt1" "JSON-Weight Range"
    $pairs += Add-KV "WRF_MCM_SectionAmmoRules" "Ammunition Requirement Calculation Rules"
    $pairs += Add-KV "WRF_MCM_AmmoCalcMode" "Ammunition Requirement Calculation Mode"
    $pairs += Add-KV "WRF_MCM_AmmoCalcModeHelp" "Select ammo strength requirement calculation method. [Fixed Configuration] Match ammo EditorID against JSON config files or use the default fallback below. [Ammo Weight] Match ammo weight range against JSON rule files."
    $pairs += Add-KV "WRF_MCM_AmmoCalcModeOpt0" "Ammo Weight"
    $pairs += Add-KV "WRF_MCM_AmmoCalcModeOpt1" "Fixed Configuration"
    $pairs += Add-KV "WRF_MCM_AmmoReqEnabled" "Enable Ammo Requirement Calculation (Master Switch)"
    $pairs += Add-KV "WRF_MCM_AmmoReqEnabledHelp" "If disabled, ammo types will not participate in strength requirement calculation at all (treated as 0)."
    $pairs += Add-KV "WRF_MCM_AmmoReqAlwaysActive" "Always Calculate Ammo Requirements (Strict Mode)"
    $pairs += Add-KV "WRF_MCM_AmmoReqAlwaysActiveHelp" "When enabled: ammo strength requirements are calculated regardless of inventory ammo. When disabled (default): only calculated when ammo is in inventory."
    $pairs += Add-KV "WRF_MCM_CustomAmmoReq" "Enable Custom Ammo Configuration"
    $pairs += Add-KV "WRF_MCM_CustomAmmoReqHelp" "When enabled: prioritize external custom configs and MSF ammo mapping. When disabled: all ammo types uniformly use the Base Ammo Requirement value."
    $pairs += Add-KV "WRF_MCM_AmmoReqCompensation" "Enable Ammo Requirement Compensation (Dynamic Empty Weapon)"
    $pairs += Add-KV "WRF_MCM_AmmoReqCompensationHelp" "When enabled: weapon base requirement becomes fully loaded requirement, system subtracts ammo requirement to derive empty weapon requirement."
    $pairs += Add-KV "WRF_MCM_AmmoBaseReq" "Base Ammo Requirement (Fallback)"
    $pairs += Add-KV "WRF_MCM_AmmoBaseReqHelp" "Default additional requirement for ammo types not covered by external rules. Default: 0"
    $pairs += Add-KV "WRF_MCM_SectionSkillMode" "Skill Detection Mode Selection"
    $pairs += Add-KV "WRF_MCM_SkillCalcMode" "Skill Requirement Detection Mode"
    $pairs += Add-KV "WRF_MCM_SkillCalcModeHelp" "Select skill detection method. [Vanilla Perk Detection] Match perk ranks against JSON rules. [Skill Value (0-100) Detection] Match 0-100 skill values against JSON rules. Restart game or reload config after switching."
    $pairs += Add-KV "WRF_MCM_SkillCalcModeOpt0" "Vanilla Perk Detection"
    $pairs += Add-KV "WRF_MCM_SkillCalcModeOpt1" "Skill Value (0-100) Detection"
    $pairs += Add-KV "WRF_MCM_SectionPerkReduction" "Perk Reductions"
    $pairs += Add-KV "WRF_MCM_HeavyGunnerReduction" "Heavy Gunner Reduction"
    $pairs += Add-KV "WRF_MCM_HeavyGunnerReductionHelp" "When enabled, Heavy Gunner perk reduces strength req for heavy weapons. Rank 2: -1, Rank 3: -2, Rank 4: -3, Rank 5: -4."
    $pairs += Add-KV "WRF_MCM_PageMovement" "Movement Penalty Adjustments"
    $pairs += Add-KV "WRF_MCM_MovementText" "Settings for weapon usage restrictions when strength is insufficient."
    $pairs += Add-KV "WRF_MCM_SectionMovePenalty" "Movement Penalty Settings"
    $pairs += Add-KV "WRF_MCM_GatedSprint" "Disable Sprinting"
    $pairs += Add-KV "WRF_MCM_GatedSprintHelp" "Prevents sprinting when strength is insufficient."
    $pairs += Add-KV "WRF_MCM_GatedRun" "Disable Running (Force Walk)"
    $pairs += Add-KV "WRF_MCM_GatedRunHelp" "Prevents running (forces walk) when strength is insufficient."
    $pairs += Add-KV "WRF_MCM_GatedThreshold" "Non-Heavy Weapon: Strength Gap Threshold"
    $pairs += Add-KV "WRF_MCM_GatedThresholdHelp" "Only affects non-heavy weapons. When (weapon req - player strength) >= this value, movement penalties trigger. Set to 0 to always trigger."
    $pairs += Add-KV "WRF_MCM_PagePowerArmor" "Power Armor Weapon Restriction Adjustments"
    $pairs += Add-KV "WRF_MCM_PAText" "Settings for weapon restrictions while wearing power armor."
    $pairs += Add-KV "WRF_MCM_SectionPARestrictions" "Power Armor Restriction Toggles"
    $pairs += Add-KV "WRF_MCM_PASoftGate" "Power Armor Weapon Restrictions"
    $pairs += Add-KV "WRF_MCM_PASoftGateHelp" "When enabled, pistols without Power Armor Support mod cannot be used inside power armor."
    $pairs += Add-KV "WRF_MCM_PAPenaltyMode" "Fire Restriction Mode"
    $pairs += Add-KV "WRF_MCM_PAPenaltyModeHelp" "Effect when weapon is restricted. [Disable Firing] blocks attacks. [Force Melee] left click becomes buttstock attack."
    $pairs += Add-KV "WRF_MCM_PAPenaltyModeOpt0" "Disable Firing"
    $pairs += Add-KV "WRF_MCM_PAPenaltyModeOpt1" "Force Melee"
    $pairs += Add-KV "WRF_MCM_PageUI" "Interface Display Settings"
    $pairs += Add-KV "WRF_MCM_SectionUI" "Interface Display Settings"
    $pairs += Add-KV "WRF_MCM_ShowUI" "Enable Info Card UI Display"
    $pairs += Add-KV "WRF_MCM_ShowUIHelp" "When enabled, displays weapon strength and skill requirements in Pipboy and container menus."
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayMode" "Inventory Damage Penalty Display Mode"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeHelp" "Global Display: show penalties everywhere. Inventory Only: only when in player inventory. Equipped Only: only when weapon is held."
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeOpt0" "Global Display (Default)"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeOpt1" "Inventory Only"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeOpt2" "Equipped Only"
    $pairs += Add-KV "WRF_MCM_PagePenalties" "System Penalty and Buff Settings"
    $pairs += Add-KV "WRF_MCM_PenaltiesIntroText" "Here you can fully control system difficulty! Set parameters to 0 to remove specific penalties. Set to negative to get buffs from insufficient stats!"
    $pairs += Add-KV "WRF_MCM_SectionSkillDamageFormula" "Global Skill Damage Formula (Floor and Ceiling)"
    $pairs += Add-KV "WRF_MCM_SkillDamageFormulaDesc" "<font color='#FFD700'><b>Formula:</b> Base Multiplier = Lv0 Multiplier + (Skill / 100) * (Max Multiplier - Lv0 Multiplier)</font>"
    $pairs += Add-KV "WRF_MCM_SkillDamageBase" "Lv0 Skill Base Damage Multiplier"
    $pairs += Add-KV "WRF_MCM_SkillDamageBaseHelp" "When skill is 0, weapon base damage multiplier. Default: 0.50 (half damage). Set to 1.0 to remove bottom-level suppression."
    $pairs += Add-KV "WRF_MCM_SkillDamageMax" "Max Level Skill Damage Multiplier"
    $pairs += Add-KV "WRF_MCM_SkillDamageMaxHelp" "When skill is max level, the max damage multiplier. Default: 1.0. Set to 2.0 to be a superhero."
    $pairs += Add-KV "WRF_MCM_SectionStrengthPenalty" "Strength Insufficiency Module"
    $pairs += Add-KV "WRF_MCM_StrengthPenaltyDesc" "<font color='#FFD700'><b>Melee Penalty Logic:</b><br>1. Insufficient strength increases attack cooldown (heavy swing).<br>2. Damage: Final = Base * [1.0 - (Strength Gap * Penalty Param)]</font>"
    $pairs += Add-KV "WRF_MCM_SwayDynCoef" "Ranged: Aim Sway Parameter"
    $pairs += Add-KV "WRF_MCM_SwayDynCoefHelp" "Effect per missing strength. Positive = penalty (more sway). Negative = buff. Default: 0.25"
    $pairs += Add-KV "WRF_MCM_SpreadDynCoef" "Ranged: Hip-Fire Spread Parameter"
    $pairs += Add-KV "WRF_MCM_SpreadDynCoefHelp" "Effect per missing strength. Positive = penalty (wild spread). Negative = buff. Default: 0.20"
    $pairs += Add-KV "WRF_MCM_MeleeStrPenaltyMult" "Melee: Strength Penalty Coefficient"
    $pairs += Add-KV "WRF_MCM_MeleeStrPenaltyMultHelp" "Effect per missing strength on swing stagger duration and damage penalty. Default: 0.15"
    $pairs += Add-KV "WRF_MCM_SectionSkillPenalty" "Skill Insufficiency Module"
    $pairs += Add-KV "WRF_MCM_SkillPenaltyDesc" "<font color='#FFD700'><b>Formula:</b> Final = Base * [1.0 - (Skill Gap * Damage Param)]</font><br>Affects all melee attacks."
    $pairs += Add-KV "WRF_MCM_GunDamageDynCoef" "Ranged: Skill Penalty Extra Damage Param"
    $pairs += Add-KV "WRF_MCM_GunDamageDynCoefHelp" "Extra effect per missing skill level. Positive = extra damage reduction. Negative = extra damage. Default: 0.00"
    $pairs += Add-KV "WRF_MCM_ThrownDamageDynCoef" "Thrown: Skill Penalty Extra Damage Param"
    $pairs += Add-KV "WRF_MCM_ThrownDamageDynCoefHelp" "Extra effect per missing skill level. Positive = damage reduction. Negative = extra damage. Default: 0.00"
    $pairs += Add-KV "WRF_MCM_VATSAccuracyDynCoef" "Ranged: VATS Hit Chance Parameter"
    $pairs += Add-KV "WRF_MCM_VATSAccuracyDynCoefHelp" "Effect per missing skill level. Positive = lower hit chance. Negative = higher hit chance. Default: 0.10"
    $pairs += Add-KV "WRF_MCM_MeleeSkillPenaltyMult" "Melee: Global Skill Damage Parameter"
    $pairs += Add-KV "WRF_MCM_MeleeSkillPenaltyMultHelp" "Effect per missing skill level on all melee attacks. Positive = damage reduction. Negative = damage increase. Default: 0.10"
    $pairs += Add-KV "WRF_MCM_SectionBottomLimits" "Bottom Limits"
    $pairs += Add-KV "WRF_MCM_DamageMinLimit" "Final Damage Minimum Floor"
    $pairs += Add-KV "WRF_MCM_DamageMinLimitHelp" "No matter how extreme your penalties, final damage multiplier never goes below this value (0.1 = 10 percent damage)."
} else {
    # Chinese translations
    $pairs += Add-KV "WRF_MCM_DisplayName" "武器需求框架"
    $pairs += Add-KV "WRF_MCM_Title" "<p align='center'><font size='30'>武器需求设置</font></p>"
    $pairs += Add-KV "WRF_MCM_SectionModControl" "模组控制"
    $pairs += Add-KV "WRF_MCM_ModEnabled" "启用模组"
    $pairs += Add-KV "WRF_MCM_ModEnabledHelp" "开启或关闭模组的所有功能。"
    $pairs += Add-KV "WRF_MCM_DebugMode" "开启调试日志"
    $pairs += Add-KV "WRF_MCM_DebugModeHelp" "在 F4SE 日志中输出详细的武器需求值计算过程。日志路径: Documents\My Games\Fallout4\F4SE\Weapon Requirements Framework.log"
    $pairs += Add-KV "WRF_MCM_PageRequirements" "武器需求值调整 (规则设置)"
    $pairs += Add-KV "WRF_MCM_SectionStrengthMode" "力量计算模式选择"
    $pairs += Add-KV "WRF_MCM_StrengthCalcMode" "力量需求计算模式"
    $pairs += Add-KV "WRF_MCM_StrengthCalcModeHelp" "选择力量需求的计算方式。【JSON·武器/关键词】按武器 EditorID 或关键词匹配 JSON 规则文件。【JSON·重量范围】按武器重量范围匹配 JSON 规则文件。"
    $pairs += Add-KV "WRF_MCM_StrengthCalcModeOpt0" "JSON·武器/关键词"
    $pairs += Add-KV "WRF_MCM_StrengthCalcModeOpt1" "JSON·重量范围"
    $pairs += Add-KV "WRF_MCM_SectionAmmoRules" "弹药需求计算规则"
    $pairs += Add-KV "WRF_MCM_AmmoCalcMode" "弹药需求计算模式"
    $pairs += Add-KV "WRF_MCM_AmmoCalcModeHelp" "选择弹药力量需求的计算方式。【固定配置】按弹药 EditorID 匹配 JSON 配置文件，或使用下方的通用托底值。【弹药重量】按弹药自身重量范围匹配 JSON 规则文件（Ammo/AmmoWeightRanges.json），默认规则：0~1重量→0，1~2重量→1，2+重量→2（封顶）。"
    $pairs += Add-KV "WRF_MCM_AmmoCalcModeOpt0" "弹药重量"
    $pairs += Add-KV "WRF_MCM_AmmoCalcModeOpt1" "固定配置"
    $pairs += Add-KV "WRF_MCM_AmmoReqEnabled" "启用弹药需求计算 (父开关)"
    $pairs += Add-KV "WRF_MCM_AmmoReqEnabledHelp" "如果不开启，弹药种类将完全不参与力量需求的计算（视为0）。"
    $pairs += Add-KV "WRF_MCM_AmmoReqAlwaysActive" "总是计算弹药需求 (严格模式)"
    $pairs += Add-KV "WRF_MCM_AmmoReqAlwaysActiveHelp" "开启后：无论你背包里有没有弹药，都计算弹药的力量需求。关闭后（默认）：只有当背包里有弹药时才计算。"
    $pairs += Add-KV "WRF_MCM_CustomAmmoReq" "启用自定义弹药配置"
    $pairs += Add-KV "WRF_MCM_CustomAmmoReqHelp" "开启后：优先使用外部自定义配置(JSON)和 MSF 弹药映射进行精细计算。关闭后：所有弹药统一使用【常规弹药基础需求】数值。"
    $pairs += Add-KV "WRF_MCM_AmmoReqCompensation" "启用弹药需求补偿 (动态空枪需求)"
    $pairs += Add-KV "WRF_MCM_AmmoReqCompensationHelp" "开启后：武器基础需求被视为【满载弹药需求】，系统自动减去弹药需求推算出【空枪需求】。打空子弹时武器需求会动态下降！"
    $pairs += Add-KV "WRF_MCM_AmmoBaseReq" "弹药通用托底需求"
    $pairs += Add-KV "WRF_MCM_AmmoBaseReqHelp" "所有未被外部规则覆盖的弹药，提供的默认附加需求值。默认：0"
    $pairs += Add-KV "WRF_MCM_SectionSkillMode" "技能检测模式选择"
    $pairs += Add-KV "WRF_MCM_SkillCalcMode" "技能需求检测模式"
    $pairs += Add-KV "WRF_MCM_SkillCalcModeHelp" "选择技能需求的检测方式。【原版 Perk 检测】按原版 Perk 等级匹配 JSON 规则。【角色值(0-100)检测】按社区还原的 0-100 技能角色值匹配 JSON 规则。切换后需重启游戏或重新加载配置。"
    $pairs += Add-KV "WRF_MCM_SkillCalcModeOpt0" "原版 Perk 检测"
    $pairs += Add-KV "WRF_MCM_SkillCalcModeOpt1" "角色值(0-100)检测"
    $pairs += Add-KV "WRF_MCM_SectionPerkReduction" "辅助能力修正 (PERK)"
    $pairs += Add-KV "WRF_MCM_HeavyGunnerReduction" "重枪手(Heavy Gunner) 减免"
    $pairs += Add-KV "WRF_MCM_HeavyGunnerReductionHelp" "开启后，重枪手 Perk 将降低重型武器的力量需求。从 2 级开始生效：2级-1需求，3级-2需求，4级-3需求，5级-4需求。"
    $pairs += Add-KV "WRF_MCM_PageMovement" "力量不足限制调整"
    $pairs += Add-KV "WRF_MCM_MovementText" "当力量不足时，对使用武器的限制设置。"
    $pairs += Add-KV "WRF_MCM_SectionMovePenalty" "移动惩罚设置"
    $pairs += Add-KV "WRF_MCM_GatedSprint" "禁用冲刺"
    $pairs += Add-KV "WRF_MCM_GatedSprintHelp" "当力量不足时，禁止冲刺。"
    $pairs += Add-KV "WRF_MCM_GatedRun" "禁用奔跑 (强制步行)"
    $pairs += Add-KV "WRF_MCM_GatedRunHelp" "当力量不足时，禁止奔跑（强制切换为步行状态）。"
    $pairs += Add-KV "WRF_MCM_GatedThreshold" "非重型武器：力量差值门槛"
    $pairs += Add-KV "WRF_MCM_GatedThresholdHelp" "仅对非重型武器生效。当（武器需求 - 玩家力量）>= 此数值时，才会触发移动惩罚。设置为 0 则只要力量不足就惩罚。"
    $pairs += Add-KV "WRF_MCM_PagePowerArmor" "动力装甲武器限制调整"
    $pairs += Add-KV "WRF_MCM_PAText" "当穿戴动力甲时，对使用武器的限制设置。"
    $pairs += Add-KV "WRF_MCM_SectionPARestrictions" "动力装甲限制开关"
    $pairs += Add-KV "WRF_MCM_PASoftGate" "动力装甲武器限制"
    $pairs += Add-KV "WRF_MCM_PASoftGateHelp" "开启后，动力装甲内无法使用未改装【动力甲支持】的手枪武器。"
    $pairs += Add-KV "WRF_MCM_PAPenaltyMode" "开火限制模式"
    $pairs += Add-KV "WRF_MCM_PAPenaltyModeHelp" "当武器被限制时触发的效果。禁止开火：完全无法攻击。强制近战：左键变为枪托攻击。"
    $pairs += Add-KV "WRF_MCM_PAPenaltyModeOpt0" "禁止开火"
    $pairs += Add-KV "WRF_MCM_PAPenaltyModeOpt1" "使用近战"
    $pairs += Add-KV "WRF_MCM_PageUI" "界面显示设置"
    $pairs += Add-KV "WRF_MCM_SectionUI" "界面显示设置"
    $pairs += Add-KV "WRF_MCM_ShowUI" "启用信息卡 UI 显示"
    $pairs += Add-KV "WRF_MCM_ShowUIHelp" "开启后，在 Pipboy 和容器菜单中显示武器的力量与技能需求。"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayMode" "面板伤害减弱显示模式"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeHelp" "全局显示：只要看到武器面板就显示惩罚（商人、箱子）。仅背包：仅当武器在玩家背包中时显示惩罚。仅装备：仅当玩家将其握在手中时显示惩罚。"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeOpt0" "全局显示 (默认)"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeOpt1" "仅在背包中显示"
    $pairs += Add-KV "WRF_MCM_UIDamageDisplayModeOpt2" "仅在装备时显示"
    $pairs += Add-KV "WRF_MCM_PagePenalties" "系统惩罚与增益设置"
    $pairs += Add-KV "WRF_MCM_PenaltiesIntroText" "在这里，你可以彻底掌控系统的难度！<br><b>降低难度提示</b>：将下方的【参数】调为 0 可取消特定惩罚；如果将其调为<b>负数</b>，则属性不足不仅不惩罚，反而会提供 <b>超级增益（Buff）</b>！"
    $pairs += Add-KV "WRF_MCM_SectionSkillDamageFormula" "全局技能伤害公式 (决定你的下限与上限)"
    $pairs += Add-KV "WRF_MCM_SkillDamageFormulaDesc" "<font color='#FFD700'><b>运算公式：</b>基础倍率 = 0级倍率 + (当前技能 / 100) × (满级倍率 - 0级倍率)</font><br>注：无论任何武器，基础伤害都会首先经过此公式缩放。"
    $pairs += Add-KV "WRF_MCM_SkillDamageBase" "0级技能基础伤害倍率"
    $pairs += Add-KV "WRF_MCM_SkillDamageBaseHelp" "当对应技能为 0 时，武器的基础伤害倍率。默认：0.5 (即只有一半伤害)。若要降低难度，调到 1.0 即可彻底取消底层的伤害压制！"
    $pairs += Add-KV "WRF_MCM_SkillDamageMax" "满级技能最高伤害倍率"
    $pairs += Add-KV "WRF_MCM_SkillDamageMaxHelp" "当对应技能满级时，武器的最高伤害倍率。默认：1.0。你想当超人可以调到 2.0！"
    $pairs += Add-KV "WRF_MCM_SectionStrengthPenalty" "力量不足模块 (物理掌控惩罚/增益)"
    $pairs += Add-KV "WRF_MCM_StrengthPenaltyDesc" "<font color='#FFD700'><b>近战惩罚逻辑：</b><br>1. <b>手感：</b>力量不足会强制增加攻击冷却（挥动沉重）。<br>2. <b>伤害：</b>最终倍率 = 基础倍率 × [ 1.0 - (力量缺口 × 惩罚参数) ]</font>"
    $pairs += Add-KV "WRF_MCM_SwayDynCoef" "远程：瞄准晃动参数"
    $pairs += Add-KV "WRF_MCM_SwayDynCoefHelp" "每缺少 1 点力量受到的影响。正数=惩罚(增加晃动)，负数=增益(力量越小，手越稳！)。默认：0.25"
    $pairs += Add-KV "WRF_MCM_SpreadDynCoef" "远程：腰射散布参数"
    $pairs += Add-KV "WRF_MCM_SpreadDynCoefHelp" "每缺少 1 点力量受到的影响。正数=惩罚(子弹乱飞)，负数=增益(力量越小，越像激光枪！)。默认：0.20"
    $pairs += Add-KV "WRF_MCM_MeleeStrPenaltyMult" "近战：力量惩罚系数 (挥动硬直 & 伤害)"
    $pairs += Add-KV "WRF_MCM_MeleeStrPenaltyMultHelp" "核心参数：每缺少 1 点力量，产生的【挥动硬直时长(秒)】及【伤害惩罚(百分比)】。数值越高，挥动越卡顿且伤害越低。默认：0.15"
    $pairs += Add-KV "WRF_MCM_SectionSkillPenalty" "技能不足模块 (战斗效能惩罚/增益)"
    $pairs += Add-KV "WRF_MCM_SkillPenaltyDesc" "<font color='#FFD700'><b>技能不足降伤公式：</b>最终倍率 = 基础倍率 × [ 1.0 - (等效Perk缺口 × 伤害参数) ]</font><br>注：此惩罚现在作用于【所有近战攻击】(含轻重击)，技能精通度对伤害至关重要！"
    $pairs += Add-KV "WRF_MCM_GunDamageDynCoef" "远程：技能不足额外伤害参数"
    $pairs += Add-KV "WRF_MCM_GunDamageDynCoefHelp" "每缺少 1 级技能受到的额外影响。正数=额外扣伤(极限自虐)，负数=额外加伤(盲拳打死老师傅)。默认：0.00"
    $pairs += Add-KV "WRF_MCM_ThrownDamageDynCoef" "投掷物：技能不足额外伤害参数"
    $pairs += Add-KV "WRF_MCM_ThrownDamageDynCoefHelp" "每缺少 1 级技能受到的额外影响。正数=额外扣伤，负数=额外加伤。默认：0.00"
    $pairs += Add-KV "WRF_MCM_VATSAccuracyDynCoef" "远程：VATS命中率参数"
    $pairs += Add-KV "WRF_MCM_VATSAccuracyDynCoefHelp" "每缺少 1 级技能受到的影响。正数=降低命中率，负数=增加命中率。默认：0.10"
    $pairs += Add-KV "WRF_MCM_MeleeSkillPenaltyMult" "近战：全局技能伤害参数"
    $pairs += Add-KV "WRF_MCM_MeleeSkillPenaltyMultHelp" "每缺少 1 级技能，对【所有近战攻击】造成的伤害影响。正数=扣除伤害，负数=增加伤害。默认：0.10"
    $pairs += Add-KV "WRF_MCM_SectionBottomLimits" "底层限制"
    $pairs += Add-KV "WRF_MCM_DamageMinLimit" "最终伤害最低下限"
    $pairs += Add-KV "WRF_MCM_DamageMinLimitHelp" "无论你把惩罚设得多变态，最终伤害倍率不会低于此值（0.1 = 10%伤害）。"
}

# Read existing file
$existingContent = @()
if (Test-Path $outFile) {
    $reader = [System.IO.StreamReader]::new($outFile, [System.Text.Encoding]::Unicode)
    while ($reader.Peek() -ge 0) {
        $existingContent += $reader.ReadLine()
    }
    $reader.Close()
}

# Build set of existing keys
$existingKeys = @{}
foreach ($line in $existingContent) {
    if ($line -match "^\$(\w+)") {
        $existingKeys[$matches[1]] = $true
    }
}

# Write file in UTF-16LE with explicit CRLF line endings (required by Fallout 4)
$writer = [System.IO.StreamWriter]::new($outFile, $false, [System.Text.Encoding]::Unicode)
$writer.NewLine = "`r`n"
foreach ($line in $existingContent) {
    if ($line.Trim() -ne "") {
        $writer.WriteLine($line)
    }
}
$addedCount = 0
foreach ($pair in $pairs) {
    $keyName = $pair.Key.Substring(1)
    if (-not $existingKeys.ContainsKey($keyName)) {
        $writer.WriteLine("$($pair.Key)`t$($pair.Value)")
        $addedCount++
    }
}
$writer.Close()
Write-Host "Added $addedCount new translation keys to $outFile"
