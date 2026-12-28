"""Check a built playtest before or after offline Android signing."""
from pathlib import Path
import sys
import zipfile
from xml.etree import ElementTree
from subprocess import check_output

apk = Path(sys.argv[1])
manifest = ElementTree.fromstring(check_output(["apkanalyzer", "manifest", "print", str(apk)]))
attr = "{http://schemas.android.com/apk/res/android}"
assert manifest.get("package") == "com.falloutquest.app.playtest"
app = manifest.find("application")
assert app.get(attr + "debuggable", "false") == "false"
assert app.get(attr + "allowBackup") == "false"
assert app.get(attr + "requestLegacyExternalStorage") == "true"
permissions = {p.get(attr + "name"): p.get(attr + "maxSdkVersion") for p in manifest.findall("uses-permission")}
assert permissions["android.permission.MANAGE_EXTERNAL_STORAGE"] is None
for mode in ("READ", "WRITE"):
    assert permissions[f"android.permission.{mode}_EXTERNAL_STORAGE"] == "29"
for perm in manifest.findall("uses-permission"):
    name = perm.get(attr + "name")
    assert name not in {"android.permission." + n for n in (
        "INTERNET",
        "RECORD_AUDIO", "CAMERA", "ACCESS_FINE_LOCATION", "READ_MEDIA_IMAGES", "READ_MEDIA_VIDEO")}, name
with zipfile.ZipFile(apk) as z:
    assert z.testzip() is None
    for name in z.namelist():
        assert not name.lower().endswith((
            ".esm", ".esp", ".bsa", ".nif", ".dds", ".exe", ".bik", ".fqps",
            ".sav", ".fos", ".jks", ".keystore", ".pem", ".p12", ".key", ".log", ".b64")), name
    for notice in ("bullet-LICENSE.txt", "meshoptimizer-LICENSE.txt", "ffmpeg/NOTICE.txt"):
        assert z.read("assets/third_party/" + notice)
    dex = b"".join(z.read(n) for n in z.namelist() if n.endswith(".dex"))
    assert b"Internal shared storage / FalloutQuest / " in dex
    assert b"adb push Data" not in dex and b"adb shell appops" not in dex
    lib = z.read("lib/arm64-v8a/libfalloutquest.so")
    assert b"The rest of the main quest will be available in the following playtest." in lib
    assert b"com.falloutquest.app.playtest/files" in lib
    assert b"com.falloutquest.app/files" not in lib
    assert b"debug.falloutquest.perf_capture" not in lib
print("Playtest shared game storage, private saves, assets and notice verified")
