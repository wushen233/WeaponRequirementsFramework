constexpr char defaults[] = R"toml(
[Main]
bModEnabled = true
bDebugMode = false

[UI]
bShowUI = true
bCardText = false
iUIDamageDisplayMode = 0

[Movement]
bGatedSprint = true
bGatedRun = false
iGatedThreshold = 4

[PowerArmor]
bPASoftGateEnabled = true
iPenaltyMode = 0

[Requirements]
iReq_AmmoBase = 0

[Modifiers]
bEnableAmmoReq = true
iAmmoCalcMode = 1
bAmmoReqAlwaysActive = false
bEnableCustomAmmoReq = true
bAmmoReqCompensation = true

[Reductions]
bHeavyGunnerReduction = true

[Penalties]
fSkillDamageBase = 0.500000
fSkillDamageMax = 1.000000
fSwayDynCoef = 0.250000
fSpreadDynCoef = 0.200000
fMeleeStrPenaltyMult = 0.150000
fGunDamageDynCoef = 0.000000
fVATSAccuracyDynCoef = 0.100000
fMeleeSkillPenaltyMult = 0.100000
fDamageMinLimit = 0.100000
fThrownDamageDynCoef = 0.000000

)toml";

constexpr Option options[] = {
    {"Main", "bModEnabled", "$WRF_General", "$WRF_ModEnabled", "$WRF_ModEnabledHelp", "", "", "", 0, 1, 1},
    {"Main", "bDebugMode", "$WRF_General", "$WRF_DebugMode", "$WRF_DebugModeHelp", "", "", "", 0, 1, 1},
    {"Modifiers", "iAmmoCalcMode", "$WRF_PageRequirements", "$WRF_AmmoCalcMode", "$WRF_AmmoCalcModeHelp", "$WRF_AmmoCalcModeOpt0", "$WRF_AmmoCalcModeOpt1", "", 0, 1, 1},
    {"Modifiers", "bEnableAmmoReq", "$WRF_PageRequirements", "$WRF_AmmoReqEnabled", "$WRF_AmmoReqEnabledHelp", "", "", "", 0, 1, 1},
    {"Modifiers", "bAmmoReqAlwaysActive", "$WRF_PageRequirements", "$WRF_AmmoReqAlwaysActive", "$WRF_AmmoReqAlwaysActiveHelp", "", "", "", 0, 1, 1},
    {"Modifiers", "bEnableCustomAmmoReq", "$WRF_PageRequirements", "$WRF_CustomAmmoReq", "$WRF_CustomAmmoReqHelp", "", "", "", 0, 1, 1},
    {"Modifiers", "bAmmoReqCompensation", "$WRF_PageRequirements", "$WRF_AmmoReqCompensation", "$WRF_AmmoReqCompensationHelp", "", "", "", 0, 1, 1},
    {"Requirements", "iReq_AmmoBase", "$WRF_PageRequirements", "$WRF_AmmoBaseReq", "$WRF_AmmoBaseReqHelp", "", "", "", 0, 10, 1},
    {"Reductions", "bHeavyGunnerReduction", "$WRF_PageRequirements", "$WRF_HeavyGunnerReduction", "$WRF_HeavyGunnerReductionHelp", "", "", "", 0, 1, 1},
    {"Movement", "bGatedSprint", "$WRF_PageMovement", "$WRF_GatedSprint", "$WRF_GatedSprintHelp", "", "", "", 0, 1, 1},
    {"Movement", "bGatedRun", "$WRF_PageMovement", "$WRF_GatedRun", "$WRF_GatedRunHelp", "", "", "", 0, 1, 1},
    {"Movement", "iGatedThreshold", "$WRF_PageMovement", "$WRF_GatedThreshold", "$WRF_GatedThresholdHelp", "", "", "", 0, 10, 1},
    {"PowerArmor", "bPASoftGateEnabled", "$WRF_PagePowerArmor", "$WRF_PASoftGate", "$WRF_PASoftGateHelp", "", "", "", 0, 1, 1},
    {"PowerArmor", "iPenaltyMode", "$WRF_PagePowerArmor", "$WRF_PAPenaltyMode", "$WRF_PAPenaltyModeHelp", "$WRF_PAPenaltyModeOpt0", "$WRF_PAPenaltyModeOpt1", "", 0, 1, 1},
    {"UI", "bShowUI", "$WRF_PageUI", "$WRF_ShowUI", "$WRF_ShowUIHelp", "", "", "", 0, 1, 1},
    {"UI", "bCardText", "$WRF_PageUI", "$WRF_CardText", "$WRF_CardTextHelp", "", "", "", 0, 1, 1},
    {"UI", "iUIDamageDisplayMode", "$WRF_PageUI", "$WRF_UIDamageDisplayMode", "$WRF_UIDamageDisplayModeHelp", "$WRF_UIDamageDisplayModeOpt0", "$WRF_UIDamageDisplayModeOpt1", "$WRF_UIDamageDisplayModeOpt2", 0, 2, 1},
    {"Penalties", "fSkillDamageBase", "$WRF_PagePenalties", "$WRF_SkillDamageBase", "$WRF_SkillDamageBaseHelp", "", "", "", 0.1, 2.0, 0.05},
    {"Penalties", "fSkillDamageMax", "$WRF_PagePenalties", "$WRF_SkillDamageMax", "$WRF_SkillDamageMaxHelp", "", "", "", 0.5, 3.0, 0.05},
    {"Penalties", "fSwayDynCoef", "$WRF_PagePenalties", "$WRF_SwayDynCoef", "$WRF_SwayDynCoefHelp", "", "", "", -2.0, 5.0, 0.05},
    {"Penalties", "fSpreadDynCoef", "$WRF_PagePenalties", "$WRF_SpreadDynCoef", "$WRF_SpreadDynCoefHelp", "", "", "", -2.0, 5.0, 0.05},
    {"Penalties", "fMeleeStrPenaltyMult", "$WRF_PagePenalties", "$WRF_MeleeStrPenaltyMult", "$WRF_MeleeStrPenaltyMultHelp", "", "", "", 0.0, 2.0, 0.01},
    {"Penalties", "fGunDamageDynCoef", "$WRF_PagePenalties", "$WRF_GunDamageDynCoef", "$WRF_GunDamageDynCoefHelp", "", "", "", -2.0, 2.0, 0.01},
    {"Penalties", "fThrownDamageDynCoef", "$WRF_PagePenalties", "$WRF_ThrownDamageDynCoef", "$WRF_ThrownDamageDynCoefHelp", "", "", "", -2.0, 2.0, 0.01},
    {"Penalties", "fVATSAccuracyDynCoef", "$WRF_PagePenalties", "$WRF_VATSAccuracyDynCoef", "$WRF_VATSAccuracyDynCoefHelp", "", "", "", -2.0, 2.0, 0.01},
    {"Penalties", "fMeleeSkillPenaltyMult", "$WRF_PagePenalties", "$WRF_MeleeSkillPenaltyMult", "$WRF_MeleeSkillPenaltyMultHelp", "", "", "", -2.0, 2.0, 0.01},
    {"Penalties", "fDamageMinLimit", "$WRF_PagePenalties", "$WRF_DamageMinLimit", "$WRF_DamageMinLimitHelp", "", "", "", 0.01, 1.0, 0.01},
};
