# Weapon Requirements Framework 2.0.0 R21

Development snapshot. The item card requires a compatible Fusion HUD build with WRF support.

Configurable weapon strength, ammunition, skill, movement, and power armor
requirements for Fallout 4. WRF 2.0 uses Fusion HUD for Pip-Boy item cards
and Fusion Framework for shared damage modifiers.

Mod page and downloads: [Weapon Requirements Framework on Nexus Mods](https://www.nexusmods.com/fallout4/mods/101555)

## Features

- Data-driven strength and skill requirements for weapons
- Optional ammunition requirement calculation
- Movement and power armor restrictions
- Slower player melee swings below the Strength requirement, configurable in Fusion Settings
- Configurable combat penalties when requirements are not met
- Weapon and ammunition requirement rows in Fusion HUD
- Public native Papyrus query API
- Multi-runtime Fallout 4 support through CommonLibF4

## Source layout

- `src`: native F4SE/CommonLibF4 plugin and Fusion integration.
- `papyrus`: public native Papyrus declarations.
- `config/F4SE`: default WRF rules and RobCo Patcher data.
- `src/FusionOptions.inl`: Fusion Settings controls and embedded defaults.
- `config/Interface`: English and Chinese translations.
- as3/WRFRequirements.as contains the WRF row for integration by Fusion HUD.
- tests/ covers the refresh queue and swing rules.

Compiled plugins, scripts, sounds and interface movies are distributed separately.

## Build

Use Windows x64, Visual Studio 2022 C++ and xmake 3 or later. See [dependency notices](THIRD_PARTY_NOTICES.md). Set COMMONLIBF4_DIR to the CommonLibF4 checkout with its submodules initialized. Set FUSIONFRAMEWORK_DIR and FUSIONHUD_DIR to matching SDK source roots. The Framework must provide Require.cpp, Task.cpp and ActorValues.cpp in src/consumer. Set FUSIONFRAMEWORK_LIBDIR to the folder containing the matching x64 FusionFramework.lib.

Leave XSE_FO4_GAME_PATH and XSE_FO4_MODS_PATH unset. Set FO4_BUILD_NO_PROJECT_STAGE=1. Compile papyrus/WRF_Native.psc separately with the Fallout 4 Papyrus compiler.

    xmake f -p windows -a x64 -m releasedbg
    xmake build -j 2 WeaponRequirementsFramework

## Configuration

Use Fusion Settings to edit WRF options. Changes are saved to `Data/F4SE/Plugins/WeaponRequirementsFramework.toml`. Existing MCM values are ignored. Reapply your preferences after upgrading.

The repository keeps editable runtime configuration under `config` using the
same directory structure expected below Fallout 4's `Data` directory. The
default providers are in `config/F4SE/Plugins/Weapon Requirements Framework/`,
under `Classifications`, `Skills`, and `Strength`. Copy this tree into the
game's `Data` directory or your package staging directory.

Classification categories in `WRF_Default.json` can coexist across weapon
families and modifiers. `Weapon.Handling` categories are exclusive, as are
`Weapon.Configuration` categories. Each missing Strength point extends supported player melee swings by 15% by default, up to twice their normal duration. Set the coefficient to zero to disable this penalty. Custom clip names may not match. Skill providers may name a `RequiredPlugin`; those files are
skipped when that plugin is not loaded. The repository includes the vanilla
skill provider and optional integrations for Classic Skill System, S7 System,
and You Are Exceptional.

The released ESP is required by some default rules. It is supplied
through the Nexus package because compiled game plugins are outside this source
repository.

## License

Original WRF source is released under GPL-3.0-only. Built binaries also contain
`commonlib-shared` code distributed under GPL-3.0 with the CommonLib Modding
Exception. Vendored Xbyak remains under its BSD-3-Clause license. See `COPYRIGHT` and `THIRD_PARTY_NOTICES.md`.
