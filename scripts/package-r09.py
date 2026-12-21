"""Build local R09 review archives using the R08 runtime and locked native sources."""
from hashlib import sha256
from pathlib import Path
import re
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
out = root / "build/package/R09"
stage = root / "build/wrf-src-r09"


def check(ok, context):
    if not ok:
        raise ValueError(context)


def digest(data):
    return sha256(data).hexdigest()


def unpack(path, expected):
    check(digest(path.read_bytes()) == expected, path)
    with ZipFile(path) as z:
        return {k: z.read(k) for k in z.namelist()}


def archive(name, files):
    path = out / ("WRF-2.0.0-R09-" + name + ".zip")
    check(len({k.lower() for k in files}) == len(files), name)
    for k, b in files.items():
        check(not Path(k).is_absolute() and ".." not in Path(k).parts and "\\" not in k and ":" not in k, k)
        check(not re.search(r"(?i)ItemIntegrationFramework|ItemUICards|IIF_API|CombatDamageAPI|\.pdb$|MCM/Settings/", k), k)
        check(not re.search(rb"(?i)[a-z]:[\\/](users|workspaces|userdata|tmr ae)[\\/]", b), k)
    manifest = "Docs/WRF/SHA256SUMS.txt" if name.endswith("Test") or name == "Core" else "SHA256SUMS.txt"
    files[manifest] = "".join(f"{digest(v)}  {k}\n" for k,v in sorted(files.items())).encode()
    if not path.exists():
        with ZipFile(path, "x") as z:
            for k,b in sorted(files.items()):
                z.writestr(ZipInfo(k, (2026,12,16,0,0,0)), b, ZIP_DEFLATED)
    with ZipFile(path) as z:
        check(sorted(z.namelist()) == sorted(files) and all(z.read(k) == v for k,v in files.items()), path)
    print(name, len(files), digest(path.read_bytes()))
    return path


def tree(folder):
    return {p.relative_to(root).as_posix():p.read_bytes() for p in (root/folder).rglob("*") if p.is_file()}


def prepare(native_input):
    deps = unpack(native_input, "7525e050e2a74a99391f360ab20241b641dc18d67fb89f88e20ecca1044a70e0")
    deps = {k:b for k,b in deps.items() if k.split("/")[0] in
            {"commonlibf4","FusionFramework","FusionHUD","nlohmann_json-v3.12.0","spdlog-v1.16.0","README.md"}}
    deps["README.md"] = ("# WRF R09 native dependency sources\n\nSupply matching FusionFramework.lib separately. "
        "The xmake cache is external. SimpleIni v4.25 is included from the build package headers. "
        "Fusion headers and consumer source follow the CSF R100b snapshot.\n\n" +
        "\n".join(line for line in deps["README.md"].decode().splitlines() if line.startswith(
        ("- commonlib","- Fusion","- nlohmann","- spdlog"))) + "\n").encode()
    simple, = (root/"build/xmake-state/packages/s/simpleini/v4.25").glob("*/include/SimpleIni.h")
    for p in simple.parent.rglob("*"):
        if p.is_file():
            deps["simpleini-v4.25/"+p.relative_to(simple.parent).as_posix()] = p.read_bytes()
    deps["simpleini-v4.25/LICENSE"] = (root/"licenses/native/simpleini-v4.25/LICENSE").read_bytes()
    for k,b in deps.items():
        if k.startswith(("FusionFramework/include/","FusionHUD/include/")) or k.endswith("/Require.cpp"):
            file = root.parent/k.replace("FusionHUD/", "fusion-hud-fo4/")
            check(file.read_bytes().replace(b"\r\n", b"\n")==b.replace(b"\r\n", b"\n"), k)
    files = {k:(root/k).read_bytes() for k in ("LICENSE","COPYRIGHT","CONTRIBUTING.md","THIRD_PARTY_NOTICES.md",
             "xmake-requires.lock","papyrus/WRF_Native.psc","as3/WRFRequirements.as")}
    for directory in ("src","licenses","config"):
        files.update({k:b for k,b in tree(directory).items() if not k.endswith(".ini2")})
    files["README.md"] = (root/"docs/WRF-R09-build.md").read_bytes()
    lua = (root/"xmake.lua").read_text(encoding="utf8")
    lua = lua[lua.index("set_xmakever"):lua.index("includes(path.join(os.scriptdir()")] + '''
local fo4_workspace_root = project_dir
local commonlibf4_path = os.getenv("COMMONLIBF4_DIR")
''' + lua[lua.index("if not commonlibf4_path"):lua.index("    -- 6.")]
    files["xmake.lua"] = lua.rstrip().encode()+b"\n"
    for k in list(files)+list(deps):
        check(Path(k).suffix.lower() not in {".pex",".swf",".dll",".esp",".exe",".lib",".pdb",".bak"}, k)
    for name,items,folder in [("Native-Sources",deps,"deps"),("Source",files,"source")]:
        path = archive(name, items)
        dest = stage/folder
        if not dest.exists():
            with ZipFile(path) as z:
                z.extractall(dest)
        check(all((dest/k).read_bytes()==v for k,v in items.items()),dest)


def runtime(release, dll):
    base = unpack(root/"build/package/WRF-2.0.0-R08-Fusion-full-test.zip","f358f7b59118f9ae75f48a7265f6a20042ab1f9fab86ee2856442588466a54fa")
    files = {k:b for k,b in base.items() if k.startswith(("Scripts/","Sound/")) or k.endswith(".esp")}
    swf = "Interface/Fusion/PipboyTabs.swf"
    for k,b in release.items():
        if k.startswith("config/"):
            files[k[7:]]=b
        if k.startswith("licenses/") or k in ("LICENSE","COPYRIGHT","THIRD_PARTY_NOTICES.md"):
            files["Docs/WRF/"+k]=b
    files["Docs/WRF/README.md"]=(root/"docs/WRF-R09.md").read_bytes()
    check(all(k in dll for k in (b"WRF_CardSkillFactorV1",b"CSF_CardConditionFactorV1",b"wrfRequirements",b"F4SEPlugin_Load")), "Missing native interface")
    check(not any(k in dll for k in (b"IIF WRF Reason",b"FO4UIF",b"ItemIntegrationFramework")), "Legacy bindings")
    files["F4SE/Plugins/WeaponRequirementsFramework.dll"]=dll
    archive("Core",dict(files))
    files[swf]=base[swf]
    archive("Full-Test",files)

out.mkdir(parents=True, exist_ok=True)
if __name__ == "__main__":
    if sys.argv[1] == "--runtime":
        with ZipFile(out/"WRF-2.0.0-R09-Source.zip") as z:
            files = {k:z.read(k) for k in z.namelist()}
        runtime(files, (stage/"normal.dll").read_bytes())
    else:
        prepare(Path(sys.argv[1]))
