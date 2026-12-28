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
assert app.get(attr + "requestLegacyExternalStorage", "false") == "false"
for perm in manifest.findall("uses-permission"):
    name = perm.get(attr + "name")
    assert name not in {"android.permission." + n for n in (
        "MANAGE_EXTERNAL_STORAGE", "READ_EXTERNAL_STORAGE", "WRITE_EXTERNAL_STORAGE", "INTERNET",
        "RECORD_AUDIO", "CAMERA", "ACCESS_FINE_LOCATION", "READ_MEDIA_IMAGES", "READ_MEDIA_VIDEO")}, name
with zipfile.ZipFile(apk) as z:
    assert z.testzip() is None
    for name in z.namelist():
        assert not name.lower().endswith((
            ".esm", ".esp", ".bsa", ".nif", ".dds", ".exe", ".bik", ".fqps",
            ".sav", ".fos", ".jks", ".keystore", ".pem", ".p12", ".key", ".log", ".b64")), name
    for notice in ("bullet-LICENSE.txt", "meshoptimizer-LICENSE.txt", "ffmpeg/NOTICE.txt"):
        assert z.read("assets/third_party/" + notice)
    lib = z.read("lib/arm64-v8a/libfalloutquest.so")
    assert b"The rest of the main quest will be available in the following playtest." in lib
    assert b"com.falloutquest.app.playtest/files" in lib
    assert b"com.falloutquest.app/files" not in lib
    assert b"debug.falloutquest.perf_capture" not in lib
print("Isolated playtest manifest, assets, notice and native storage paths verified")
