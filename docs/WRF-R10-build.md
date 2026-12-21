# WRF 2.0.0 R10 native source

Extract the Source and Native-Sources archives into adjacent folders. Use an x64 Visual Studio environment and xmake with the supplied package lock. The local toolchain was MSVC 14.44.35207, Windows SDK 10.0.26100.0 and xmake 3.1.1. Keep the game and mod installation environment variables unset.

Set COMMONLIBF4_DIR to the extracted commonlibf4 folder, FUSIONFRAMEWORK_DIR to FusionFramework and FUSIONHUD_DIR to FusionHUD. Supply the matching x64 FusionFramework.lib import library separately and point FUSIONFRAMEWORK_LIBDIR at its directory. Set WRF_RELEASE_ROOT to the shared parent folder for path trimming and FO4_BUILD_NO_PROJECT_STAGE to 1. Use absolute paths.

From the Source directory run `xmake f -p windows -a x64 -m releasedbg` and `xmake build -j 2 WeaponRequirementsFramework`. The native archive includes library source for reference. Xmake still resolves imgui with DX11, toml11, nlohmann_json and spdlog using its package cache or repositories. The exported build has no project staging step.

The WRFRequirements helper is supplied for Fusion HUD integration. This native build does not compile a SWF. Existing game plugin, audio and compiled scripts are separate runtime inputs. See THIRD_PARTY_NOTICES.md and licenses for component terms.
