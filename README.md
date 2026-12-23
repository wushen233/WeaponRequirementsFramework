# WeaponRequirementsFramework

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

## Requirement rows

Build with FUSIONHUD_DIR pointing to a Fusion HUD SDK that defines FUSIONHUD_REQUIREMENT_ROWS_V1.
The inspectItem provider supplies one row on inspection, workbench, container and barter cards. A host
without this extension gets no extra row or description text. The Pip-Boy binding is unchanged.
This build removes the experimental WRF_CardRequirementsV1 and V2 query exports.

## Source layout

- `src`: native F4SE/CommonLibF4 plugin and Fusion integration.
- `papyrus`: public native Papyrus declarations.
- `config/F4SE`: default WRF rules and RobCo Patcher data.
- `src/FusionOptions.inl`: Fusion Settings controls and embedded defaults.
- `config/Interface`: English and Chinese translations.
- `archive/legacy-translation-generators/`: retired one-off generators that
  still target a second-generation workspace path; they are not current tools.

Compiled DLL, PEX, ESP, and UI assets are not included. Install the complete
mod package from Nexus Mods for normal gameplay.

## Requirements

- Windows 10 or later
- Visual Studio 2022 Build Tools with Desktop development with C++
- Git
- XMake 3.0 or later
- A CommonLibF4 checkout selected by the build environment
- Fallout 4 Script Extender
- Fusion Framework and Fusion HUD

## Build

This project uses the workspace-pinned CommonLibF4 profile and toolchain. The
project wrapper delegates to the shared build entry point and does not clone a
project-local CommonLibF4:

```powershell
.\scripts\build.ps1
```

Select a non-default CommonLibF4 profile only when the project metadata records
why it is required:

```powershell
.\scripts\build.ps1 -CommonLibF4Profile wushen-main
```

Build output and xmake state stay under this project's `build/` directory; the
completed DLL is staged under `data/F4SE/Plugins/`. Compile
`papyrus/WRF_Native.psc` with the Fallout 4 Papyrus compiler when building a
complete mod package.

## Configuration

Use Fusion Settings to edit WRF options. Changes are saved to `Data/F4SE/Plugins/WeaponRequirementsFramework.toml`. Existing MCM values are ignored. Reapply your preferences after upgrading.

The repository keeps editable runtime configuration under `config` using the
same directory structure expected below Fallout 4's `Data` directory. The
default providers are in `config/F4SE/Plugins/Weapon Requirements Framework/`,
under `Classifications`, `Skills`, and `Strength`. Copy this tree into the
game's `Data` directory or your package staging directory.

Classification categories in `WRF_Default.json` can coexist across weapon
families and modifiers. `Weapon.Handling` categories are exclusive, as are
`Weapon.Configuration` categories. The melee recovery penalty starts at attack
input because WRF does not replace the shared animation-event handler used by
OAR and MSF. Skill providers may name a `RequiredPlugin`; those files are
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
