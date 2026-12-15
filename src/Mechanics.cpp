#include "pch.h"
#include <fusionframework/InputHandlers.h>
#include <fusionframework/WeaponTypes.h>
#include <fusionframework/LeftHand.h>
#include <fusionframework/Condition.h>
#include <fusionframework/FormLookup.h>
#include <RE/M/MeleeThrowHandler.h>
#include "Mechanics.h"
#include "NoticeGate.h"
#include "RefreshQueue.h"
#include "Swing.h"
#include <fusionframework/PlayerUpdate.h>
#include <fusionframework/ActorValues.h>
#include <RE/U/UIUtils.h>
#include <RE/B/BSInputDeviceManager.h>
#include <RE/C/ControlMap.h>
#include "Config.h"
#include "ClassificationManager.h"
#include <unordered_set>
#include <atomic>
#include <chrono>
#include <cmath>

namespace WRF::Mechanics
{

	// =========================================================
	// 基础工具与判定
	// =========================================================
	const char* GetFormName(RE::TESForm* a_form) {
		if (!a_form) return "NULL";
		const char* name = a_form->GetFormEditorID();
		if (name && name[0]) return name;
		auto fullName = a_form->As<RE::TESFullName>();
		if (fullName && fullName->GetFullNameLength() > 0) return fullName->GetFullName();
		return "<No Editor ID>";
	}

	std::string GetCleanName(RE::TESForm* form) {
		std::string finalName = "战斗技能";
		if (form) {
			auto fullName = form->As<RE::TESFullName>();
			if (fullName && fullName->GetFullNameLength() > 0) finalName = fullName->GetFullName();
			else finalName = form->GetFormEditorID();
		}
		if (finalName.find("PRKFEx") != std::string::npos || finalName.find("Demo") != std::string::npos || finalName.find("AV_") != std::string::npos) finalName = "战斗技能";
		return finalName;
	}

	std::string GetFallbackIcon(RE::TESForm* a_form) {
		auto cfg = Config::GetSingleton();
		if (cfg->IconPool.empty()) return "[Weapon]";
		return cfg->IconPool[a_form ? (a_form->GetFormID() % cfg->IconPool.size()) : 0];
	}

	bool HasKeyword(RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance, RE::BGSKeyword* a_kwd) {
		if (!a_kwd) return false;
		if (auto baseKw = static_cast<RE::BGSKeywordForm*>(a_weapon); baseKw && baseKw->HasKeyword(a_kwd)) return true;
		if (a_instance) {
			auto instData = static_cast<RE::TESObjectWEAP::InstanceData*>(a_instance);
			if (instData && instData->keywords && instData->keywords->HasKeyword(a_kwd)) return true;
		}
		return false;
	}

	static EquippedWeapon ReadHand(RE::Actor* actor, std::uint32_t hand, bool resolveStack) {
		if (!actor || !actor->currentProcess || !actor->currentProcess->middleHigh) return {};
		auto item = fusionframework::lefthand::Equipped(*actor, hand);
		auto weapon = item.object ? item.object->As<RE::TESObjectWEAP>() : nullptr;
		if (!weapon) return {};
		// Input callbacks need only the live hand instance and must not scan the inventory on each held frame.
		if (resolveStack) {
			auto selected = fusionframework::condition::SelectEquippedWeapon(*actor, item, hand);
			if (selected && selected->instance) item.instanceData = selected->instance;
		}
		const auto category = GetWeaponCategory(weapon, item.instanceData.get());
		if (category < 1 || category > 3) return {};
		return {weapon, item.instanceData, category};
	}

	EquippedWeapon GetEquippedMainWeapon(RE::Actor* actor) {
		auto right = ReadHand(actor, fusionframework::lefthand::kRightIndex, true);
		if (right.weapon) return right;
		return ReadHand(actor, fusionframework::lefthand::kLeftIndex, true);
	}

	bool IsPlayerInPowerArmor(RE::Actor* a_actor) {
		if (!a_actor) return false;
		if (RE::PowerArmor::ActorInPowerArmor(*a_actor)) return true;
		auto cfg = Config::GetSingleton();
		return (cfg->isPowerArmorFrame && a_actor->HasKeyword(cfg->isPowerArmorFrame)) ||
			(cfg->FurnitureTypePowerArmor && a_actor->HasKeyword(cfg->FurnitureTypePowerArmor));
	}

	static int GetWeaponCategoryFor(const Classification::Result& categories, RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		if (!a_weapon) return 0;
		if (categories.Has("Weapon.Handling.Unarmed")) return 1;
		if (categories.Has("Weapon.Handling.Melee1H") || categories.Has("Weapon.Handling.Melee2H")) return 2;
		if (categories.Has("Weapon.Handling.Pistol") || categories.Has("Weapon.Handling.Rifle") ||
			categories.Has("Weapon.Handling.Heavy")) return 3;
		auto weapData = a_instance ? static_cast<RE::TESObjectWEAP::InstanceData*>(a_instance) : &a_weapon->weaponData;
		const auto type = weapData->type.get();
		if (type == RE::WEAPON_TYPE::kGrenade || type == RE::WEAPON_TYPE::kMine) return 4; // Grenade/Mine
		static auto kwdEx = RE::TESForm::GetFormByID(0x092A87);
		static auto kwdTh = RE::TESForm::GetFormByID(0x0B2CA9);
		if ((kwdEx && HasKeyword(a_weapon, a_instance, kwdEx->As<RE::BGSKeyword>())) || (kwdTh && HasKeyword(a_weapon, a_instance, kwdTh->As<RE::BGSKeyword>()))) return 4;
		if (type == RE::WEAPON_TYPE::kHandToHand) return 1;
		if (fusionframework::itemrules::IsMeleeWeaponType(type)) return 2;
		if (fusionframework::itemrules::IsRangedWeaponType(type)) return 3;
		// Preserve the two legacy extension values outside CommonLib's named types.
		if (static_cast<int>(type) == 12 || static_cast<int>(type) == 13) return 3;
		return 0;
	}

	int GetWeaponCategory(RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		if (!a_weapon) return 0;
		return GetWeaponCategoryFor(Classification::Evaluate(a_weapon, a_instance), a_weapon, a_instance);
	}

	int GetPAWeaponState(RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		auto cfg = Config::GetSingleton();
		if (!a_weapon) return 0;
		if (HasKeyword(a_weapon, a_instance, cfg->WeaponTypePowerArmor)) return 3;
		if (HasKeyword(a_weapon, a_instance, cfg->WRF_PASupport)) return 2;
		if (HasKeyword(a_weapon, a_instance, cfg->WeaponTypePistol)) return 1;
		return 0;
	}

	static bool IsHeavyWeaponFor(const Classification::Result& categories, RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		auto cfg = Config::GetSingleton();
		if (a_weapon && categories.Has("Weapon.Handling.Heavy")) return true;
		return a_weapon && (HasKeyword(a_weapon, a_instance, cfg->WeaponTypeHeavyGun) || HasKeyword(a_weapon, a_instance, cfg->WeaponTypeMinigun) ||
			HasKeyword(a_weapon, a_instance, cfg->WeaponTypeGatlingLaser) || HasKeyword(a_weapon, a_instance, cfg->WeaponTypeFatMan) ||
			HasKeyword(a_weapon, a_instance, cfg->WeaponTypeMissileLauncher) || HasKeyword(a_weapon, a_instance, cfg->WeaponTypeFlamer) ||
			HasKeyword(a_weapon, a_instance, cfg->WeaponTypeJunkJet) || HasKeyword(a_weapon, a_instance, cfg->WeaponTypeCryolator) ||
			HasKeyword(a_weapon, a_instance, cfg->WeaponTypeBroadsider));
	}

	bool IsHeavyWeapon(RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		if (!a_weapon) return false;
		return IsHeavyWeaponFor(Classification::Evaluate(a_weapon, a_instance), a_weapon, a_instance);
	}

	int GetAmmoRequirement(RE::TESForm* a_item) {
		if (!a_item || !a_item->As<RE::TESAmmo>()) return -1;
		auto cfg = Config::GetSingleton();
		auto ammo = a_item->As<RE::TESAmmo>();

		// 模式 B：基于弹药自身重量计算需求（JSON 规则驱动）
		if (cfg->iAmmoCalcMode == Config::AmmoCalcMode::kWeightBased) {
			float weight = ammo->weight;
			float roundedWeight = std::round(weight);
			int req = 0;
			bool matched = false;
			for (const auto& rule : cfg->CustomAmmoWeightMappings) {
				bool match = roundedWeight >= rule.minWeight;
				if (match && rule.maxWeight >= 0.0f) {
					match = roundedWeight <= rule.maxWeight;
				}
				if (match) {
					req = rule.value;
					matched = true;
					break;
				}
			}
			if (cfg->bDebugMode) {
				if (matched) {
					REX::INFO("[WRF DEBUG] 弹药重量模式: weight={:.3f} -> 取整={:.0f}, [MATCH] req={}", weight, roundedWeight, req);
				} else {
					REX::INFO("[WRF DEBUG] 弹药重量模式: weight={:.3f} -> 取整={:.0f}, [NO MATCH]", weight, roundedWeight);
				}
			}
			return req;
		}

		// 模式 A：原有的固定配置驱动
		std::uint32_t id = a_item->formID;
		if (cfg->bEnableCustomAmmoReq) {
			if (cfg->CustomAmmoReqs.contains(id)) return cfg->CustomAmmoReqs[id];
			if (cfg->MSF_AmmoMapping.contains(id) && cfg->CustomAmmoReqs.contains(cfg->MSF_AmmoMapping[id])) return cfg->CustomAmmoReqs[cfg->MSF_AmmoMapping[id]];
		}
		if (cfg->ObjectTypeAmmo && ammo->HasKeyword(cfg->ObjectTypeAmmo)) return cfg->iReq_AmmoBase;
		return 0;
	}

	SkillReqInfo GetSkillRequirement(RE::Actor* a_actor, RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		if (!a_actor || !a_weapon) return { false, false, "", 0, 0.0f, "", 0 };
		auto cfg = Config::GetSingleton();
		bool debug = cfg->bDebugMode;

		if (debug) {
			REX::INFO("[WRF DEBUG] GetSkillRequirement: weapon={} ({:08X}), mappings={}",
				GetFormName(a_weapon), a_weapon->formID,
				cfg->CustomSkillMappings.size());
		}

		const auto categories = Classification::Evaluate(a_weapon, a_instance);
		for (const auto& mapping : cfg->CustomSkillMappings) {
			bool isMatch = Classification::HasAnyCategory(categories, mapping.categories);
			if (isMatch) {
				if (!mapping.skillAVs.empty()) {
					float maxSkill = 0.0f; RE::ActorValueInfo* bestAV = mapping.skillAVs[0];
					for (auto av : mapping.skillAVs) { float val = a_actor->GetActorValue(*av) * mapping.scaleFactor; if (val > maxSkill) { maxSkill = val; bestAV = av; } }
						return { true, false, GetCleanName(bestAV), static_cast<int>(mapping.reqValue), mapping.reqValue - maxSkill, mapping.icon, 100 };
				}
				else if (!mapping.perks.empty()) {
					float maxRank = 0.0f; RE::BGSPerk* bestPerk = mapping.perks[0];
					for (auto pk : mapping.perks) { float r = a_actor->GetPerkRank(pk); if (r > maxRank) { maxRank = r; bestPerk = pk; } }
					int mRank = bestPerk && bestPerk->data.numRanks > 0 ? bestPerk->data.numRanks : 5;
					return { true, true, GetCleanName(bestPerk), static_cast<int>(mapping.reqValue), mapping.reqValue - maxRank, mapping.icon, mRank };
				}
		}
	}
	if (debug) REX::INFO("[WRF DEBUG] GetSkillRequirement: no category provider match");
	return { false, false, "", 0, 0.0f, GetFallbackIcon(a_weapon), 0 };
}

	float GetWeaponWeight(RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance)
	{
		if (!a_weapon) {
			if (Config::GetSingleton()->bDebugMode) REX::INFO("[WRF DEBUG] GetWeaponWeight: a_weapon 为 nullptr");
			return 0.0f;
		}
		float w;
		if (a_instance) {
			auto inst = static_cast<RE::TESObjectWEAP::InstanceData*>(a_instance);
			w = inst->weight;
			if (Config::GetSingleton()->bDebugMode) REX::INFO("[WRF DEBUG] GetWeaponWeight: 使用实例重量 inst->weight = {:.2f}", w);
		}
		else {
			w = a_weapon->weaponData.weight;
			if (Config::GetSingleton()->bDebugMode) REX::INFO("[WRF DEBUG] GetWeaponWeight: 使用基础重量 weaponData.weight = {:.2f}", w);
		}
		return w;
	}

	float CalculateRequirement(RE::Actor* a_actor, RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance, bool a_includeAmmo) {
		if (!a_weapon) return 0.0f;
		const auto categories = Classification::Evaluate(a_weapon, a_instance);
		if (GetWeaponCategoryFor(categories, a_weapon, a_instance) == 4) return -1.0f;
		auto cfg = Config::GetSingleton();
		bool debug = cfg->bDebugMode;

		if (debug) {
			const char* wName = GetFormName(a_weapon);
			REX::INFO("[WRF DEBUG] ===== CalculateRequirement 开始 =====");
			REX::INFO("[WRF DEBUG] 武器: {} ({:08X})", wName, a_weapon->formID);
			REX::INFO("[WRF DEBUG] 分类 Provider 规则数: {}", cfg->CustomStrengthMappings.size());
		}

		float baseReq = -1.0f, addMod = 0.0f, multMod = 1.0f;
		for (const auto& rule : cfg->CustomStrengthMappings) {
			bool isMatch = !rule.categories.empty() && Classification::HasAnyCategory(categories, rule.categories);
			if (!isMatch) isMatch = std::find(rule.weapons.begin(), rule.weapons.end(), a_weapon) != rule.weapons.end();
			if (!isMatch) continue;
			if (rule.isModifier) {
				if (rule.isMultiplier) multMod *= rule.value;
				else addMod += rule.value;
			} else if (baseReq < 0.0f) {
				baseReq = rule.value;
			}
		}
		if (baseReq < 0.0f) baseReq = 0.0f;
		float req = (baseReq + addMod) * multMod;

		if (cfg->bEnableAmmoReq && a_includeAmmo) {
			RE::TESAmmo* ammo = a_instance ? static_cast<RE::TESObjectWEAP::InstanceData*>(a_instance)->ammo : a_weapon->weaponData.ammo;
			if (ammo) {
				int aReq = GetAmmoRequirement(ammo);
				if (debug) REX::INFO("[WRF DEBUG] 弹药需求: ammo={:08X}, aReq={}", ammo->formID, aReq);
				if (aReq > 0) {
					if (cfg->bAmmoReqCompensation) {
						req = std::max(0.0f, req - aReq);
						if (debug) REX::INFO("[WRF DEBUG] 弹药补偿: req 减少 {} -> {:.1f}", aReq, req);
					}
					bool hasAmmo = false;
					if (a_actor) {
						std::uint32_t ammoCount = 0;
						a_actor->GetItemCount(ammoCount, ammo, false);
						if (ammoCount > 0) hasAmmo = true;
					}
					if (cfg->bAmmoReqAlwaysActive || hasAmmo) {
						req += aReq;
						if (debug) REX::INFO("[WRF DEBUG] 弹药加成: req 增加 {} -> {:.1f} (hasAmmo={}, alwaysActive={})", aReq, req, hasAmmo, cfg->bAmmoReqAlwaysActive);
					}
				}
			}
		}

		if (cfg->bHeavyGunnerReduction && IsHeavyWeaponFor(categories, a_weapon, a_instance) && a_actor) {
			int rank = 0;
			if (cfg->PerkHeavyGunner5 && a_actor->GetPerkRank(cfg->PerkHeavyGunner5) > 0) rank = 5;
			else if (cfg->PerkHeavyGunner4 && a_actor->GetPerkRank(cfg->PerkHeavyGunner4) > 0) rank = 4;
			else if (cfg->PerkHeavyGunner3 && a_actor->GetPerkRank(cfg->PerkHeavyGunner3) > 0) rank = 3;
			else if (cfg->PerkHeavyGunner2 && a_actor->GetPerkRank(cfg->PerkHeavyGunner2) > 0) rank = 2;
			else if (cfg->PerkHeavyGunner1 && a_actor->GetPerkRank(cfg->PerkHeavyGunner1) > 0) rank = 1;
			if (rank >= 2) {
				req -= (rank - 1);
				if (debug) REX::INFO("[WRF DEBUG] 重枪手减免: rank={}, req 减少 {} -> {:.1f}", rank, (rank - 1), req);
			}
		}

		float finalReq = std::max(0.0f, req);
		finalReq = std::round(finalReq);
		if (debug) REX::INFO("[WRF DEBUG] ===== 最终力量需求: {:.0f} =====", finalReq);
		return finalReq;
	}

	static RE::ActorValueInfo* StrengthValue() {
		static auto* strength = fusionframework::forms::LookupForm<RE::ActorValueInfo>(0x2C2, "Fallout4.esm");
		return strength;
	}

	float GetStrengthDeficit(RE::Actor* a_actor, RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		if (!a_actor || !Config::GetSingleton()->bModEnabled) return 0.0f;
		if (!a_weapon) {
			const auto selected = GetEquippedMainWeapon(a_actor);
			return selected.weapon ? GetStrengthDeficit(a_actor, selected.weapon, selected.instance.get()) : 0.0f;
		}
		auto* avStr = StrengthValue();
		return std::max(0.0f, CalculateRequirement(a_actor, a_weapon, a_instance) - (avStr ? a_actor->GetActorValue(*avStr) : 5.0f));
	}

	DamageMults CalculateDamageMults(RE::Actor* a_actor, RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		DamageMults m;
		auto cfg = Config::GetSingleton();
		if (!a_actor || !a_weapon || !cfg->bModEnabled) {
			m.strMult = 1.0f; // 默认倍率
			m.skillMult = 1.0f;
			return m;
		}

		// 1. 初始化为 1.0 (中性，不参与惩罚)
		m.strMult = 1.0f;
		m.skillMult = 1.0f;

		int cat = GetWeaponCategory(a_weapon, a_instance);
		auto skillReq = GetSkillRequirement(a_actor, a_weapon, a_instance);

		// 2. 只有技能才会影响伤害 (Skill -> Damage)
		if (cat != 1) { // 假设 1 是徒手，或者你按需调整分类
			float pSkill = (skillReq.hasReq && skillReq.reqValue > 0) ? std::clamp(100.0f * (1.0f - (skillReq.deficit / static_cast<float>(skillReq.reqValue))), 0.0f, 100.0f) : 100.0f;
			m.skillMult = cfg->fSkillDamageBase + (pSkill / 100.0f) * (cfg->fSkillDamageMax - cfg->fSkillDamageBase);
		}

		// 3. 计算惩罚值 (normDef 已经是归一化后的技能缺口)
		float normDef = skillReq.isPerk ? skillReq.deficit : (skillReq.deficit / 20.0f);

		// 4. 彻底移除力量对伤害的 strMult *= ... 逻辑
		// 现在的 strMult 保持 1.0，不会对伤害产生衰减

		// 应用技能伤害衰减
		if (skillReq.deficit > 0) {
			if (cat == 1 || cat == 2) { // 近战
				m.skillMult *= std::max(1.0f - (normDef * cfg->fMeleeSkillPenaltyMult), 0.01f);
			}
			else if (cat == 3) { // 远程
				m.skillMult *= std::max(1.0f - (normDef * cfg->fGunDamageDynCoef), 0.01f);
			}
			else if (cat == 4) { // 投掷
				m.skillMult *= std::max(1.0f - (normDef * cfg->fThrownDamageDynCoef), 0.01f);
			}
		}

		// 确保伤害不会低于设定的最低下限
		m.skillMult = std::max(m.skillMult, cfg->fDamageMinLimit);

		return m;
	}

	static void UpdateMainPerkInternal(RE::Actor* a_actor) {
		auto cfg = Config::GetSingleton();
		if (!cfg->WRF_MainScript_Perk) return;
		bool hasP = a_actor->GetPerkRank(cfg->WRF_MainScript_Perk) > 0;

		if (cfg->bModEnabled) {
			if (!hasP) a_actor->AddPerk(cfg->WRF_MainScript_Perk, 1);
		}
		else {
			if (hasP) a_actor->RemovePerk(cfg->WRF_MainScript_Perk);
		}
	}

	static RE::BSTSmartPointer<RE::BSInputEnableLayer> g_restrictionLayer;
	static bool s_isCurrentlyGated = false, s_isRunGated = false, s_recentSprintSnapshot = false;
	static std::atomic<int> g_tripFrames{ 0 };
	static std::unordered_set<std::string> s_heldKeys;

	bool IsPlayerMoving() { auto pc = RE::PlayerControls::GetSingleton(); return pc && (pc->data.moveInputVec.x != 0 || pc->data.moveInputVec.y != 0); }
	bool IsPlayerTryingToSprint() { auto p = RE::PlayerCharacter::GetSingleton(); return s_heldKeys.count("Sprint") || (p && p->sprintToggled); }
	static bool SprintButtonHeld() {
		auto controls = RE::ControlMap::GetSingleton();
		auto devices = RE::BSInputDeviceManager::GetSingleton();
		if (!controls || !devices) return false;
		for (auto type : { RE::INPUT_DEVICE::kKeyboard, RE::INPUT_DEVICE::kMouse, RE::INPUT_DEVICE::kGamepad }) {
			auto device = devices->devices[static_cast<int>(type)];
			if (!device) continue;
			const auto key = controls->GetMappedKey("Sprint", type);
			if (key == RE::ControlMap::kInvalid || key == UINT32_MAX) continue;
			const auto it = device->deviceButtons.find(key);
			if (it != device->deviceButtons.end() && it->second && it->second->heldDownSecs > 0.f) return true;
		}
		return false;
	}

	static void TryShowSprintMsg() {
		static NoticeGate gate;
		if (!gate.Begin(std::chrono::steady_clock::now())) return;
		RE::SendHUDMessage::ShowHUDMessage("$SprintBlockedMessage", nullptr, true, false);
	}

	void RefreshStatus(RE::Actor* a_actor) {
		if (!a_actor) return;
		auto cfg = Config::GetSingleton();

		if (!cfg->bModEnabled) {
			Swing::Reset();
			if (g_restrictionLayer) g_restrictionLayer.reset(); s_isCurrentlyGated = s_isRunGated = false;
			if (cfg->WRF_Mult_ScopeStability) a_actor->SetActorValue(*cfg->WRF_Mult_ScopeStability, 1.0f);
			if (cfg->WRF_Mult_ConeOfFire) a_actor->SetActorValue(*cfg->WRF_Mult_ConeOfFire, 1.0f);
			if (cfg->WRF_Mult_VATSAccuracy) a_actor->SetActorValue(*cfg->WRF_Mult_VATSAccuracy, 1.0f);
			if (cfg->WRF_StrengthDeficit) a_actor->SetActorValue(*cfg->WRF_StrengthDeficit, 0.0f);
			if (cfg->WRF_WeaponRequirementValue) a_actor->SetActorValue(*cfg->WRF_WeaponRequirementValue, 0.0f);
			if (cfg->WRF_InsufficientStrength) cfg->WRF_InsufficientStrength->value = 0.0f;
			if (cfg->WRF_InsufficientSkill) cfg->WRF_InsufficientSkill->value = 0.0f;
			if (cfg->WRF_PowerArmorWeaponState) cfg->WRF_PowerArmorWeaponState->value = 0.0f;
			UpdateMainPerkInternal(a_actor); return;
		}

		const auto selected = GetEquippedMainWeapon(a_actor);
		auto* w = selected.weapon;
		auto* i = selected.instance.get();
		const bool hasW = w != nullptr;
		const float strDef = hasW ? GetStrengthDeficit(a_actor, w, i) : 0.0f;
		Swing::Configure(selected.category, strDef, cfg->fMeleeStrPenaltyMult);
		bool inPA = IsPlayerInPowerArmor(a_actor);
		bool isDrawn = (a_actor->weaponState == RE::WEAPON_STATE::kDrawn || a_actor->weaponState == RE::WEAPON_STATE::kDrawing);

		// ========================================================
		// 动力甲限制与移动限制
		// ========================================================
		int paState = hasW ? GetPAWeaponState(w, i) : 0;
		if (hasW && paState == 0) {
			float req = CalculateRequirement(a_actor, w, i);
			auto* avStr = StrengthValue();
			if (req > (avStr ? a_actor->GetBaseActorValue(*avStr) : 5.0f)) paState = -1;
		}

		static std::uint32_t s_lastW = 0; static bool s_wasPA = false, s_wasDrawn = false;
		std::uint32_t curW = hasW ? w->GetFormID() : 0;
		if (hasW && inPA && ((curW != s_lastW) || (inPA && !s_wasPA && isDrawn) || (isDrawn && !s_wasDrawn))) {
			if (paState == -1) RE::SendHUDMessage::ShowHUDMessage("$PowerArmorMSG", nullptr, false, true);
			else if (paState == 2) RE::SendHUDMessage::ShowHUDMessage("$WRF_PASupportMSG", nullptr, false, true);
			else if (paState == 3) RE::SendHUDMessage::ShowHUDMessage("$WeaponTypePowerArmorMSG", nullptr, false, true);
		}
		if (cfg->WRF_PowerArmorWeaponState) cfg->WRF_PowerArmorWeaponState->value = static_cast<float>(paState);
		s_lastW = curW; s_wasPA = inPA; s_wasDrawn = isDrawn;

		bool restSprint = false, restRun = false;
		if (!inPA && isDrawn && strDef > 0 && hasW && cfg->bGatedSprint) {
			if (IsHeavyWeapon(w, i) || cfg->iGatedThreshold == 0 || strDef >= cfg->iGatedThreshold) {
				restSprint = true; if (cfg->bGatedRun) restRun = true;
			}
		}

		static bool s_lastR = false;
		s_isCurrentlyGated = (restSprint || restRun); s_isRunGated = restRun;
		bool trySpr = IsPlayerTryingToSprint() || s_recentSprintSnapshot;
		if (restSprint) s_recentSprintSnapshot = false;
		if (restSprint && (restSprint != s_lastR) && trySpr && IsPlayerMoving()) TryShowSprintMsg();

		if (auto input = RE::BSInputEnableManager::GetSingleton()) {
			if (s_isCurrentlyGated) {
				if (!g_restrictionLayer) input->AllocateNewLayer(g_restrictionLayer, "WRF_Gating");
				if (g_restrictionLayer) {
					input->EnableOtherEvent(g_restrictionLayer->layerID, RE::OtherInputEvents::OTHER_EVENT_FLAG::kSprinting, !restSprint, RE::UserEvents::SENDER_ID::kScript);
					input->EnableOtherEvent(g_restrictionLayer->layerID, RE::OtherInputEvents::OTHER_EVENT_FLAG::kRunning, !restRun, RE::UserEvents::SENDER_ID::kScript);
					if (!restRun && restSprint && restSprint != s_lastR) g_tripFrames = 3;
				}
			}
			else if (g_restrictionLayer) g_restrictionLayer.reset();
		}
		s_lastR = restSprint;

		float swayM = 1.0f, spreadM = 1.0f, vatsM = 1.0f; bool skillDef = false;
		const int cat = selected.category;
		if (cfg->WRF_EquippedWeaponType) cfg->WRF_EquippedWeaponType->value = static_cast<float>(cat);

		if (hasW) {
			auto sReq = GetSkillRequirement(a_actor, w, i);
			if (sReq.hasReq && sReq.deficit > 0) skillDef = true;
			if (cat == 3 || cat == 4) {
				if (strDef > 0 && !inPA) { swayM = 1.0f + (strDef * cfg->fSwayDynCoef); spreadM = 1.0f + (strDef * cfg->fSpreadDynCoef); }
				if (skillDef) vatsM = 1.0f - ((sReq.isPerk ? sReq.deficit : (sReq.deficit / 20.0f)) * cfg->fVATSAccuracyDynCoef);
			}
		}

		if (cfg->WRF_Mult_ScopeStability) a_actor->SetActorValue(*cfg->WRF_Mult_ScopeStability, std::max(0.05f, swayM));
		if (cfg->WRF_Mult_ConeOfFire) a_actor->SetActorValue(*cfg->WRF_Mult_ConeOfFire, std::max(0.05f, spreadM));
		if (cfg->WRF_Mult_VATSAccuracy) a_actor->SetActorValue(*cfg->WRF_Mult_VATSAccuracy, std::clamp(vatsM, 0.05f, 5.0f));
		if (cfg->WRF_InsufficientStrength) cfg->WRF_InsufficientStrength->value = (strDef > 0) ? 1.0f : 0.0f;
		if (cfg->WRF_InsufficientSkill) cfg->WRF_InsufficientSkill->value = skillDef ? 1.0f : 0.0f;
		if (cfg->WRF_WeaponRequirementValue) a_actor->SetActorValue(*cfg->WRF_WeaponRequirementValue, hasW ? CalculateRequirement(a_actor, w, i) : 0.0f);
		if (cfg->WRF_StrengthDeficit) a_actor->SetActorValue(*cfg->WRF_StrengthDeficit, strDef);

		UpdateMainPerkInternal(a_actor);
	}

	static RefreshQueue refreshQueue;

	void WatchStrength() {
		auto* strength = StrengthValue();
		if (!strength) {
			REX::WARN("[WRF] Strength form unavailable, skipping change listener");
			return;
		}
		fusionframework::actorvalues::ChainModifiedCallback(*strength,
			[](RE::Actor* actor, const RE::ActorValueInfo&, float, float, RE::Actor*) {
				if (actor && actor == RE::PlayerCharacter::GetSingleton()) refreshQueue.Request();
			});
		REX::INFO("[WRF] Fusion strength listener registered form={:08X}", strength->GetFormID());
	}

	void QueuePostLoadRefresh() {
		Swing::Reset();
		refreshQueue.AfterLoad(std::chrono::steady_clock::now());
	}

	static void OnPlayerUpdate(RE::PlayerCharacter* player, float) {
		if (player && refreshQueue.Consume(std::chrono::steady_clock::now())) RefreshStatus(player);
		Swing::UpdatePlayer(player);
	}

	void DumpWeaponDebugInfo(RE::TESObjectWEAP* a_weapon, RE::TBO_InstanceData* a_instance) {
		if (!a_weapon || !Config::GetSingleton()->bDebugMode) return;
		REX::INFO("==================================================");
		REX::INFO("[WRF 武器雷达] {}", GetFormName(a_weapon));
		REX::INFO("  -> FormID: {:08X}, Cat: {}", a_weapon->formID, GetWeaponCategory(a_weapon, a_instance));
		auto bk = static_cast<RE::BGSKeywordForm*>(a_weapon);
		if (bk && bk->keywords) for (uint32_t i = 0; i < bk->numKeywords; ++i) if (bk->keywords[i]) REX::INFO("  [基础] {}", GetFormName(bk->keywords[i]));
		if (a_instance) {
			auto ik = static_cast<RE::TESObjectWEAP::InstanceData*>(a_instance);
			if (ik && ik->keywords && ik->keywords->keywords)
				for (uint32_t i = 0; i < ik->keywords->numKeywords; ++i) if (ik->keywords->keywords[i]) REX::INFO("  [配件] {}", GetFormName(ik->keywords->keywords[i]));
		}
		REX::INFO("==================================================");
	}

	class MenuEquipEvents : public RE::BSTEventSink<RE::MenuOpenCloseEvent>, public RE::BSTEventSink<RE::ActorEquipManagerEvent::Event> {
	public:
		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent&, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override {
			return RE::BSEventNotifyControl::kContinue;
		}
		RE::BSEventNotifyControl ProcessEvent(const RE::ActorEquipManagerEvent::Event& a_event, RE::BSTEventSource<RE::ActorEquipManagerEvent::Event>*) override {
			if (a_event.actorAffected && a_event.actorAffected->IsPlayerRef()) {
				s_recentSprintSnapshot = IsPlayerTryingToSprint();
				if (a_event.changeType == RE::ActorEquipManagerEvent::Type::kEquip && a_event.itemAffected) {
					if (auto w = a_event.itemAffected->object->As<RE::TESObjectWEAP>()) DumpWeaponDebugInfo(w, a_event.itemAffected->instanceData.get());
				}
				refreshQueue.Request();
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	} static g_events;

	static bool GatePowerArmorAttack(void*, RE::ButtonEvent& event) {
		const bool left = event.strUserEvent == "SecondaryAttack" || event.strUserEvent == "LeftAttack";
		if (!left && event.strUserEvent != "PrimaryAttack" && event.strUserEvent != "RightAttack") return false;
		const auto cfg = Config::GetSingleton();
		if (!cfg->bModEnabled || !cfg->bPASoftGateEnabled || !event.QPressed()) return false;
		auto player = RE::PlayerCharacter::GetSingleton();
		if (!player || !player->GetWeaponMagicDrawn() || !IsPlayerInPowerArmor(player)) return false;
		const auto hand = left ? fusionframework::lefthand::kLeftIndex : fusionframework::lefthand::kRightIndex;
		const auto selected = ReadHand(player, hand, false);
		auto weapon = selected.weapon;
		if (!weapon) return false;
		const int state = GetPAWeaponState(weapon, selected.instance.get());
		if (state != 1) return false;
		if (event.heldDownSecs > 0.0f) return true;
		if (cfg->iPenaltyMode == 0) {
			RE::UIUtils::PlayMenuSound("UIVATSNoTarget");
			static NoticeGate gate;
			if (gate.Begin(std::chrono::steady_clock::now())) {
				RE::SendHUDMessage::ShowHUDMessage("$PowerArmorWeaponRestrictionsMSG", nullptr, true, true);
			}
			return true;
		}
		// Fusion restores the original button after this callback. Forward only a tap to avoid a held throw.
		auto controls = RE::PlayerControls::GetSingleton();
		auto melee = controls ? controls->meleeThrowHandler : nullptr;
		if (melee && melee->inputEventHandlingEnabled) {
			event.strUserEvent = cfg->strControl_Melee;
			if (melee->ShouldHandleEvent(&event)) {
				melee->OnButtonEvent(&event);
				event.value = 0.0f;
				event.heldDownSecs = 0.01f;
				melee->OnButtonEvent(&event);
			}
		}
		return true;
	}

	// Use the engine's handler list instead of replacing the shared PlayerControls vtable.
	// This allows MSF/OAR and other input consumers to coexist in the same process.
	class WRFInputHandler final : public RE::PlayerInputHandler {
	public:
		explicit WRFInputHandler(RE::PlayerControlsData& a_data) : RE::PlayerInputHandler(a_data) {}

		bool ShouldHandleEvent(const RE::InputEvent* a_event) override {
			return inputEventHandlingEnabled && a_event && a_event->eventType == RE::INPUT_EVENT_TYPE::kButton;
		}

		void OnButtonEvent(const RE::ButtonEvent* a_event) override {
			auto cfg = Config::GetSingleton();
			if (!cfg->bModEnabled || !a_event || a_event->strUserEvent.empty()) return;

			auto player = RE::PlayerCharacter::GetSingleton();
			if (!player) return;

			static bool s_wasMoving = false;
			const bool curMoving = IsPlayerMoving();
			if (curMoving && !s_wasMoving) {
				if (s_isCurrentlyGated && IsPlayerTryingToSprint()) TryShowSprintMsg();
				refreshQueue.Request();
			}
			s_wasMoving = curMoving;

			const std::string key = a_event->strUserEvent.c_str();
			const bool hold = a_event->value != 0;
			bool first = false;
			if (hold) {
				if (!s_heldKeys.count(key)) { first = true; s_heldKeys.insert(key); }
			} else {
				s_heldKeys.erase(key);
			}

			const bool drawn = player->GetWeaponMagicDrawn();
			const auto now = std::chrono::steady_clock::now();
			if (key == "Sprint" && first && s_isCurrentlyGated) TryShowSprintMsg();
			if (first && (key == "ReadyWeapon" || ((key == "PrimaryAttack" || key == "RightAttack") && !drawn))) {
				refreshQueue.AfterDraw(now);
			}
		}

		void PerFrameUpdate() override {
			auto cfg = Config::GetSingleton();
			if (!cfg->bModEnabled) return;

			if (auto player = RE::PlayerCharacter::GetSingleton()) {
				static bool hasDrawState = false;
				static bool wasWeaponDrawn = false;
				const bool weaponDrawn = player->GetWeaponMagicDrawn();
				if (!hasDrawState) {
					wasWeaponDrawn = weaponDrawn;
					hasDrawState = true;
				} else if (weaponDrawn != wasWeaponDrawn) {
					wasWeaponDrawn = weaponDrawn;
					s_recentSprintSnapshot = IsPlayerTryingToSprint();
					refreshQueue.Request();
				}
			}

			// The sprint layer can suppress the mapped event before PlayerInputHandler receives it.
			static bool sprintHeld = false;
			auto ui = RE::UI::GetSingleton();
			const bool pressed = s_isCurrentlyGated && ui && !ui->GameIsPaused() && SprintButtonHeld();
			if (pressed && !sprintHeld) TryShowSprintMsg();
			sprintHeld = pressed;

			if (!s_isRunGated && g_tripFrames.load() <= 0) return;
			if (auto pc = RE::PlayerControls::GetSingleton()) {
				if (s_isRunGated) {
					float mag = std::sqrt(pc->data.moveInputVec.x * pc->data.moveInputVec.x + pc->data.moveInputVec.y * pc->data.moveInputVec.y);
					if (mag > 0.4f) { pc->data.moveInputVec.x *= (0.4f / mag); pc->data.moveInputVec.y *= (0.4f / mag); }
				} else if (g_tripFrames > 0) {
					pc->data.moveInputVec.x = pc->data.moveInputVec.y = 0;
					--g_tripFrames;
				}
			}
		}
	};

	static std::unique_ptr<WRFInputHandler> g_inputHandler;

	void InstallHooks() {
		Swing::Install();
		fusionframework::player::OnUpdate(110, OnPlayerUpdate);
		using namespace fusionframework::input;
		static const bool gated = AddButtonHandler(Button::kAttackBlock, -10, GatePowerArmorAttack);
		REX::INFO("[WRF] Fusion PA attack handler registered={}", gated);
		if (auto pc = RE::PlayerControls::GetSingleton()) {
			if (!g_inputHandler) {
				g_inputHandler = std::make_unique<WRFInputHandler>(pc->data);
				pc->RegisterHandler(g_inputHandler.get());
				REX::INFO("[WRF] PlayerInputHandler registered without replacing PlayerControls vtable");
			}
		}
		// The animation event vtable is shared with OAR/MSF, so WRF keeps its
		// attack cooldown and draw-state refresh on the input/per-frame paths.

		auto eqMgr = RE::ActorEquipManager::GetSingleton();
		if (eqMgr) eqMgr->RegisterSink(&g_events);
		if (auto ui = RE::UI::GetSingleton()) ui->GetEventSource<RE::MenuOpenCloseEvent>()->RegisterSink(&g_events);
	}
}
