from pathlib import Path
import hashlib
import subprocess
import sys
import tempfile

base, output, jar, card = [Path(x).resolve() for x in sys.argv[1:]]
if hashlib.sha256(base.read_bytes()).hexdigest() != "360eb3f6d48437416daab8927a4701e0fad596631809a25d1d477f009891b830":
    raise ValueError("Expected Fusion HUD PipboyTabs with the R100b jury panel")
ffdec = ["java", "-Xmx512m", "-jar", str(jar)]
cls = "FusionItemCondition"
wrf = 'getlex QName(PackageNamespace(""),"WRFRequirements")'
with tempfile.TemporaryDirectory() as tmp:
    def run(*args):
        subprocess.run(args, cwd=tmp, check=True, timeout=60)
    run(*ffdec, "-format", "script:pcode", "-selectclass", cls, "-export", "script", "pc", base)
    source = "\n".join(x.strip() for x in Path(tmp, "pc/scripts", cls + ".pcode").read_text(encoding="utf8").splitlines())
    cmd = [*ffdec, "-replace", base, "patched.swf"]
    sync = f"""{wrf}
getlocal0
getproperty Multiname("_menu",[PackageNamespace(""),PrivateNamespace("FusionItemCondition")])
getlocal2
callpropvoid QName(PackageNamespace(""),"sync"), 2"""
    def patch(name, index, point, code):
        start = source.index("\nmethod\n", source.index(f'trait method QName(PackageNamespace(""),"{name}")')) + 1
        method = source[start:source.index("end ; method", start) + 12]
        if method.count(point) != 1:
            raise ValueError(name)
        if name == "Tick":
            anchor = 'callpropvoid Multiname("Set",[PackageNamespace(""),PrivateNamespace("FusionItemCondition")]), 3'
            if method.count(anchor) != 1:
                raise ValueError("Tick.Set")
            method = method.replace(anchor, anchor + "\n" + sync)
        file = Path(tmp, name + ".pcode")
        file.write_text(method.replace("maxstack 4\n", "maxstack 8\n").replace(point, point + "\n" + code), encoding="utf8")
        cmd.extend([cls, file, str(index)])
    patch("Tick", 196, "ofs0111:\nsetlocal 6", f"""{wrf}
getlocal0
getproperty Multiname("_code",[PackageNamespace(""),PrivateNamespace("FusionItemCondition")])
getlocal 6
getlocal2
callproperty QName(PackageNamespace(""),"rows"), 3
setlocal 6""")
    patch("AfterCardRedraw", 197, "ofs002b:", sync)
    patch("Set", 199, 'getproperty Multiname("value",[PackageNamespace(""),PrivateNamespace("FusionItemCondition")])', f"""pop
{wrf}
getlocal 5
callproperty QName(PackageNamespace(""),"cacheValue"), 1""")
    patch("Render", 208, "ofs0e14:", f"""{wrf}
getlocal0
getproperty Multiname("_extra",[PackageNamespace(""),PrivateNamespace("FusionItemCondition")])
getlocal 29
getlocal0
getproperty Multiname("_rows",[PackageNamespace(""),PrivateNamespace("FusionItemCondition")])
getlocal 7
getlocal 8
getlocal 27
callpropvoid QName(PackageNamespace(""),"display"), 6""")
    run(*ffdec, "-selectclass", "CSFJuryPanel,WRFRequirements", "-export", "script", "check", card)
    for required in ("CSFJuryPanel", "WRFRequirements"):
        if not Path(tmp, "check/scripts", required + ".as").is_file():
            raise ValueError("Compile CSFJuryPanel.as with -source-path+=as3 -includes=WRFRequirements")
    run(*cmd)
    run("java", "-Xmx512m", "-cp", jar, Path(__file__).with_name("LinkCard.java").resolve(), "patched.swf", card, output)
