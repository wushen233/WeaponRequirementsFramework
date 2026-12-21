from pathlib import Path
from zipfile import ZipFile
from hashlib import sha256
import configparser
import re
import tomllib

base = Path(__file__).resolve().parents[1] / "build/package"
def read(name):
    with ZipFile(base / "R10" / ("WRF-2.0.0-R10-" + name + ".zip")) as z:
        files = {p:z.read(p) for p in z.namelist()}
    manifest, = [p for p in files if p.endswith("SHA256SUMS.txt")]
    assert files.pop(manifest).decode() == "".join(f"{sha256(v).hexdigest()}  {k}\n" for k,v in sorted(files.items()))
    assert not any(re.search(r"(?i)(^|/)MCM/|ItemIntegrationFramework|simpleini|WeaponRequirementsFramework\.toml$", p) for p in files)
    return files

source = read("Source")
core = read("Core")
full = read("Full-Test")
assert full.pop("Interface/Fusion/PipboyTabs.swf") and full == core
assert not any(k.endswith(".swf") or "ConditionSystemFramework.dll" in k for k in core)
assert all(core[k[7:]] == v for k,v in source.items() if k.startswith("config/"))
options = source["src/FusionOptions.inl"].decode()
defaults = tomllib.loads(options.split('R"toml(')[1].split(')toml"')[0])
old = configparser.ConfigParser()
old.optionxform = str
with ZipFile(base / "R09/WRF-2.0.0-R09-Source.zip") as z:
    old.read_string(z.read("config/MCM/Config/Weapon Requirements Framework/settings.ini").decode())
expected = {(s,k):float(v) for s in old.sections() for k,v in old.items(s)}
assert expected == {(s,k):v for s,t in defaults.items() for k,v in t.items()}
rows = re.findall(r'\{"(\w+)", "(\w+)", "(\$WRF_\w+)"', options)
assert len(rows) == len(expected) == 26 and {(s,k) for s,k,g in rows} == expected.keys()
cpp = source["src/FusionSettings.cpp"].decode()
assert all('config.'+k+' =' in cpp and f'"{s}", "{k}"' in cpp for s,k in expected)
keys = set(re.findall(r'\$WRF_\w+', options+cpp))
for lang in ("en","cn","zhhans"):
    lines = core[f"F4SE/Plugins/WRF_Fusion_{lang}.txt"].decode("utf16").splitlines()
    assert len(lines) == len(keys) and {l.split("\t")[0] for l in lines if l.partition("\t")[2]} == keys
dll = core["F4SE/Plugins/WeaponRequirementsFramework.dll"]
assert not re.search(rb'(?i)[a-z]:[\\/](users|workspaces|userdata|tmr ae)[\\/]|MCM[\\/]|SimpleIni',dll.replace(b"\0",b""))
assert (base.parent/"wrf-src-r10/normal.dll").read_bytes() == dll
print(len(rows), "options,", len({g for s,k,g in rows}), "groups,", len(keys), "translations x3, Core and Full-Test PASS")
