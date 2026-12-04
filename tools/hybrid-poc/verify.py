import pathlib
import sys
import xml.etree.ElementTree as ET
from collections import defaultdict
from zipfile import ZipFile

original, = pathlib.Path(sys.argv[1]).rglob("*.apk")
with ZipFile(original) as old, ZipFile(sys.argv[2]) as new:
    actual_abis = {n.split("/")[1] for n in new.namelist() if n.startswith("lib/") and n.endswith(".so")}
    assert actual_abis == {"arm64-v8a", "armeabi-v7a"}, actual_abis
    for abi in ("arm64-v8a", "armeabi-v7a"):
        for lib in ("libmain.so", "libSDL2.so", "libcurl.so", "libjpeg.so", "libwebp.so"):
            path = f"lib/{abi}/{lib}"
            assert old.read(path) == new.read(path), path
        assert new.getinfo(f"lib/{abi}/libmedia3_exoplayer_jni.so").file_size > 0
    for path in old.namelist():
        if not path.endswith("/") and path.startswith(("assets/art/", "assets/fonts/", "assets/licencas/")):
            assert old.read(path) == new.read(path), path
    dex = b"".join(new.read(n) for n in new.namelist() if n.startswith("classes") and n.endswith(".dex"))
    for descriptor in (b"Lspace/nuvio/nativelegacy/NuvioActivity;", b"Lcom/nuvio/tv/MainActivity;",
                       b"Lcom/nuvio/tv/HybridPlaybackBridge;", b"Landroidx/media3/exoplayer/upstream/DefaultAllocatorNative;"):
        assert descriptor in dex, descriptor
    totals = defaultdict(int)
    for entry in new.infolist():
        parts = entry.filename.split("/")
        key = "/".join(parts[:2]) if parts[0] == "lib" else parts[0]
        totals[key] += entry.compress_size
    print("APK compressed payload breakdown (MiB):")
    for key, size in sorted(totals.items(), key=lambda item: -item[1])[:20]:
        print(f"  {key}: {size / 1048576:.1f}")

root = ET.parse(sys.argv[3]).getroot()
A = "{http://schemas.android.com/apk/res/android}"
app = root.find("application")
assert root.get("package") == "com.nuvio.hybridpoc", root.get("package")
launchers = set()
for component in app:
    if component.tag not in ("activity", "activity-alias"):
        continue
    for filt in component.findall("intent-filter"):
        if any(c.get(A+"name") in {"android.intent.category.LAUNCHER",
                                   "android.intent.category.LEANBACK_LAUNCHER"}
               for c in filt.findall("category")):
            launchers.add(component.get(A+"name"))
assert launchers == {"space.nuvio.nativelegacy.NuvioActivity"}, launchers
assert any(c.get(A+"name") in {"com.nuvio.tv.MainActivity", ".MainActivity"}
           for c in app.findall("activity"))
print("PASS: sole Legacy launcher, ARM-only package, official player Activity, exact native UI and artwork.")
