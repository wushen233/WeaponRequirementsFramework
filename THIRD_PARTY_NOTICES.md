# WRF 2.0.0 third-party notices

WRF source is GPL-3.0-only. See LICENSE and COPYRIGHT. Distribute the corresponding WRF source and native dependency sources alongside the binary. Each dependency retains its own license.

## Runtime integration

Fusion Framework and Fusion HUD are separate installations. Their native code is GPL-3.0-or-later. WRF consumes the provider and damage headers and compiles FusionFramework/src/consumer/Require.cpp, Task.cpp and ActorValues.cpp. The Fusion license, contributor and third-party files under licenses refer to those upstream distributions. The local combined PipboyTabs.swf includes Fusion HUD, CSF and WRF changes and is reserved for integration testing. The upstream-ready WRF package excludes it.

## Native dependencies

- Dear-Modding-FO4/commonlibf4 at 55a0e7b975fa1a9f6639dba690c7f5e3f118bba9 and commonlib-shared at 5408d22adf937cc00e0ccd4bdeef66021172884d use GPL-3.0-or-later with the Modding Exception and GPL-3.0 Linking Exception (with Corresponding Source). See licenses/commonlibf4 and licenses/commonlib-shared. The original CommonLibF4 MIT attribution is retained under licenses/native/commonlibf4.
- The DearModdingUI API revision is acabd633c9d3b9c774247c635b6fe2a22f9807ea. See licenses/native/DearModdingUI-API.
- Dear ImGui v1.92.7, toml11 v4.4.0, JSON for Modern C++ v3.12.0 and spdlog v1.16.0 retain their MIT notices under licenses/native. The package lock records the xmake resolutions.
- The vendored Xbyak headers retain MITSUNARI Shigeo's BSD notice in src/xbyak/COPYRIGHT and licenses/native/Xbyak.

The ESP, Papyrus binaries and audio are carried forward from the existing WRF F4SE distribution. The native source archive covers the F4SE plugin. It includes WRF_Native.psc and does not include source for the other legacy PEX files or the original audio projects.
