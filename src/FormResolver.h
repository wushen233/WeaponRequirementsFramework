#pragma once

#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>

#include <RE/B/BSFixedString.h>
#include <RE/T/TESDataHandler.h>
#include <RE/T/TESForm.h>
#include <fusionframework/FormLookup.h>

namespace WRF
{
	inline std::string_view TrimIdentifier(std::string_view value)
	{
		while (!value.empty()) {
			const auto ch = static_cast<unsigned char>(value.front());
			if (std::isspace(ch) || ch == 0xEF || ch == 0xBB || ch == 0xBF) value.remove_prefix(1);
			else break;
		}
		while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.remove_suffix(1);
		return value;
	}

	template <class T>
	T* ResolveIdentifier(std::string_view identifier)
	{
		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler || identifier.empty()) return nullptr;

		if (const auto split = identifier.find('|'); split != std::string_view::npos) {
			const auto pluginView = TrimIdentifier(identifier.substr(0, split));
			const auto formIDView = TrimIdentifier(identifier.substr(split + 1));
			if (pluginView.empty() || formIDView.empty()) return nullptr;

			try {
				std::size_t parsed = 0;
				if (formIDView.front() == '-' || formIDView.front() == '+') return nullptr;
				const auto parsedID = std::stoull(std::string(formIDView), &parsed, 16);
				if (parsed != formIDView.size() || parsedID > UINT32_MAX) return nullptr;
				const auto rawID = static_cast<RE::TESFormID>(parsedID);

				const auto* mod = fusionframework::forms::LoadedFile(pluginView);
				if (!mod) return nullptr;
				const bool fullLight = (rawID >> 24) == 0xFE;
				if (mod->IsLight() ? (rawID > 0xFFF && !fullLight) : fullLight) return nullptr;
				return fusionframework::forms::LookupForm<T>(rawID, pluginView);
			} catch (...) {
				return nullptr;
			}
		}

		const std::string editorID(TrimIdentifier(identifier));
		if (editorID.empty()) return nullptr;
		if (auto* form = RE::TESForm::GetFormByEditorID(RE::BSFixedString(editorID))) return form->As<T>();
		return nullptr;
	}
}
