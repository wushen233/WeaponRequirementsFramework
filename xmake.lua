-- FO4_BUILD_CONTRACT_V1: no-project-stage; effects=after_build copies DLL to project data unless disabled.
if os.getenv("WRF_VERIFY_EXPORT") == "1" then
    local locked = os.getenv("COMMONLIBF4_DIR")
    if not locked or not os.isfile(path.join(locked, "xmake.lua")) then
        raise("Set COMMONLIBF4_DIR to the locked CommonLibF4 source directory")
    end
    includes("build/wrf-src-r10/source")
    return
end
set_xmakever("3.0.0")
set_project("WeaponRequirementsFramework")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")
add_rules("mode.debug", "mode.releasedbg")
set_policy("package.requires_lock", true)

local project_dir = os.scriptdir()
includes(path.join(os.scriptdir(), "scripts", "resolve-workspace-root.lua"))
local fo4_workspace_root = resolve_fo4_workspace_root(os.scriptdir())
includes(path.join(fo4_workspace_root, "shared", "xmake", "commonlibf4.lua"))
local commonlibf4_path = resolve_commonlib4(project_dir)
if not commonlibf4_path or not os.isdir(commonlibf4_path) then
    raise("The project CommonLibF4 profile could not be resolved")
end

local framework = os.getenv("FUSIONFRAMEWORK_DIR") or path.join(fo4_workspace_root, "projects", "FusionFramework")
local libdir = os.getenv("FUSIONFRAMEWORK_LIBDIR") or path.join(framework, "build", "windows", "x64", "releasedbg")
local import_lib = path.join(libdir, "FusionFramework.lib")
if not os.isfile(import_lib) then raise("Missing Fusion Framework import library") end
local hud = os.getenv("FUSIONHUD_DIR") or path.join(fo4_workspace_root, "projects", "fusion-hud-fo4")
if not os.isfile(path.join(hud, "include/fusionhud/Provider.h")) then
    raise("Missing Fusion HUD headers")
end
if not os.isfile(path.join(framework, "include", "fusionframework", "SettingsBackup.h")) then
    raise("Fusion Framework 4.x SDK with SettingsBackup.h required. Set FUSIONFRAMEWORK_DIR to the integration SDK.")
end
if os.getenv("WRF_RELEASE_ROOT") then
    add_cxflags("/d1trimfile:" .. path.translate(os.getenv("WRF_RELEASE_ROOT")) .. "\\", {force = true})
end
includes(commonlibf4_path)

add_requires("toml11 v4.4.0")
add_requires("imgui v1.92.7", { configs = { dx11 = true } })
add_requires("nlohmann_json v3.12.0")

-- =======================================================
-- 单个模组配置
-- =======================================================

-- 1. 项目基础信息定义
local plugin_name = "WeaponRequirementsFramework"
local plugin_version = "2.0.0"
local plugin_version_major, plugin_version_minor, plugin_version_patch = plugin_version:match("^(%d+)%.(%d+)%.(%d+)$")

-- 2. 定义编译目标
target(plugin_name)
    set_group("Projects")
    set_version(plugin_version)
    -- 使用基础插件规则，由 main.cpp 手动控制版本声明
    add_rules("commonlibf4.plugin", {
        name = plugin_name,
        author = "h_wushen",
        description = "Configurable weapon strength and skill requirements for Fallout 4",
        version = plugin_version
    })

    -- 3. 核心依赖
    if os.getenv("FO4_BUILD_NO_PROJECT_STAGE") == "1" then
        set_values("commonlib.plugin.install", false)
    end
    add_deps("commonlibf4")
    add_files(path.join(framework, "src/consumer/Require.cpp"))
    add_files(path.join(framework, "src/consumer/Task.cpp"))
    add_files(path.join(framework, "src/consumer/ActorValues.cpp"))
    add_includedirs(path.join(framework, "ui/src"), path.join(framework, "include"), path.join(hud, "include"))
    add_syslinks("delayimp")
    add_shflags(import_lib, "/DELAYLOAD:FusionFramework.dll", "/PDBALTPATH:WeaponRequirementsFramework.pdb", {force = true})

    add_packages("toml11", "nlohmann_json")
    add_packages("imgui", { links = {} })

    -- 4. 源码管理
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/pch.h")
    set_encodings("utf-8")
    add_cxxflags("/utf-8", { force = true, tools = { "msvc", "clang-cl" } })

    -- 5. 注入 ConditionBoy 风格的版本宏
    add_defines(
        'PLUGIN_NAME="' .. plugin_name .. '"',
        "PLUGIN_VERSION_MAJOR=" .. plugin_version_major,
        "PLUGIN_VERSION_MINOR=" .. plugin_version_minor,
        "PLUGIN_VERSION_PATCH=" .. plugin_version_patch
    )

    -- 6. 自动化安�?

    after_build(function (target)
        if os.getenv("FO4_BUILD_NO_PROJECT_STAGE") == "1" then
            return
        end
        local staging_dir = path.join(project_dir, "data", "F4SE", "Plugins")
        os.mkdir(staging_dir)
        os.cp(target:targetfile(), staging_dir)
    end)
