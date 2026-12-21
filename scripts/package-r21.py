"""Local WRF R21 test packages. Keep the combined HUD in the full test build only."""
import hashlib
import re
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo

root = Path(__file__).resolve().parents[1]
packages = root / "build/package"
out = packages / "R21"
out.mkdir(exist_ok=True)
manifest = "Docs/WRF/SHA256SUMS.txt"
swf = "Interface/Fusion/PipboyTabs.swf"
plugin = "F4SE/Plugins/WeaponRequirementsFramework.dll"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def require(ok, label):
    if not ok:
        raise ValueError(label)


def sums(files):
    return "".join(f"{digest(v)}  {k}\n" for k, v in sorted(files.items())).encode()


def package(label, files):
    path = out / f"WRF-2.0.0-R21-{label}.zip"
    require(len(set(k.lower() for k in files)) == len(files), label)
    for k, data in files.items():
        require(not Path(k).is_absolute() and ".." not in Path(k).parts and ":" not in k and "\\" not in k, k)
        require(not re.search(r"(?i)ItemIntegrationFramework|ItemUICards|MCM/|simpleini|\.(pdb|toml|log)$", k), k)
        require(not re.search(rb"(?i)[a-z]:[\\/](users|workspaces|userdata|tmr ae)[\\/]", data.replace(b"\0", b"")), k)
    if not path.exists():
        with ZipFile(path, "x") as z:
            for k, v in sorted(files.items()):
                z.writestr(ZipInfo(k, (2026, 12, 16, 0, 0, 0)), v, ZIP_DEFLATED)
    with ZipFile(path) as z:
        require(z.testzip() is None and sorted(z.namelist()) == sorted(files) and
                all(z.read(k) == v for k, v in files.items()), path)
    print(path.name, len(files), digest(path.read_bytes()))


base = packages / "R17/WRF-2.0.0-R17-Full-Test.zip"
require(digest(base.read_bytes()) == "1b4226c4d0bf4e9299870d1434c5ae2614e717d0ed1df1f8224eec81bb762000", base)
with ZipFile(base) as z:
    original = {k: z.read(k) for k in z.namelist()}
full = original.copy()
del full[manifest]
for k in full:
    if k.startswith("F4SE/") and k != plugin or k.startswith("Interface/Translations/"):
        full[k] = (root / "config" / k).read_bytes()
    elif k.startswith("Docs/WRF/"):
        source = "docs/WRF-R21.md" if k.endswith("/README.md") else k.removeprefix("Docs/WRF/")
        full[k] = (root / source).read_bytes()
dll = (root / "build/windows/x64/releasedbg/WeaponRequirementsFramework.dll").read_bytes()
for key in (b"F4SEPlugin_Load", b"WRF_CardSkillFactorV1", b"CSF_CardConditionFactorV1", b"wrfRequirements",
            b"WRFSettings", b"WeaponRequirementsFramework.toml", b"clip RTTI mismatch", b"bDebugMode = false"):
    require(key in dll, key)
for key in (b"swing probe", b"swing localTime", b"swing category=", b"swing clip=", b"adjustedDelta",
            b"PA attack form=", b"Sprint blocked notice", b"status form=", b"FO4UIF", b"ItemIntegrationFramework"):
    require(key not in dll, key)
full[plugin] = dll
core = {k: v for k, v in full.items() if k != swf}
core[manifest] = sums(core)
full[manifest] = sums(full)
patch = {k: v for k, v in full.items() if v != original[k]}
require(original | patch == full, "R17 update")
for revision in (18, 19, 20):
    with ZipFile(next((packages / f"R{revision}").glob("*.zip"))) as z:
        original.update({k: z.read(k) for k in z.namelist()})
    require(original | patch == full, revision)
package("Full-Test", full)
package("Core", core)
package("Update-from-R17-R20", patch)
