import pathlib
import sys
import xml.etree.ElementTree as ET
from collections import defaultdict
from zipfile import ZipFile

errors = []
def check(condition, message):
    if not condition:
        errors.append(str(message))
        print("FAIL:", message, flush=True)

original, = pathlib.Path(sys.argv[1]).rglob("*.apk")
with ZipFile(original) as old, ZipFile(sys.argv[2]) as new:
    actual_abis = {n.split("/")[1] for n in new.namelist() if n.startswith("lib/") and n.endswith(".so")}
    print("Packaged ABIs:", sorted(actual_abis), flush=True)
    check(actual_abis == {"arm64-v8a", "armeabi-v7a"}, f"Unexpected ABIs: {actual_abis}")
    for abi in ("arm64-v8a", "armeabi-v7a"):
        for lib in ("libmain.so", "libSDL2.so", "libcurl.so", "libjpeg.so", "libwebp.so"):
            path = f"lib/{abi}/{lib}"
            check(path in old.namelist() and path in new.namelist() and old.read(path) == new.read(path), f"Missing or changed native library: {path}")
        engine = f"lib/{abi}/libmedia3_exoplayer_jni.so"
        check(engine in new.namelist() and new.getinfo(engine).file_size > 0, f"Missing official engine JNI: {engine}")
    for path in old.namelist():
        if not path.endswith("/") and path.startswith(("assets/art/", "assets/fonts/", "assets/licencas/")):
            check(path in new.namelist() and old.read(path) == new.read(path), f"Missing or changed asset: {path}")
    dex = b"".join(new.read(n) for n in new.namelist() if n.startswith("classes") and n.endswith(".dex"))
    for descriptor in (b"Lspace/nuvio/nativelegacy/NuvioActivity;", b"Lcom/nuvio/tv/LegacyMasterPlayerActivity;",
                       b"Lcom/nuvio/tv/HybridPlaybackBridge;", b"Landroidx/media3/exoplayer/upstream/DefaultAllocatorNative;"):
        check(descriptor in dex, f"Missing DEX descriptor: {descriptor!r}")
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
check(root.get("package") == "space.nuvio.legacymaster", f"Wrong package: {root.get('package')}")
launchers = set()
for component in app:
    if component.tag not in ("activity", "activity-alias"):
        continue
    if component.get(A+"enabled") == "false":
        continue
    for filt in component.findall("intent-filter"):
        if any(c.get(A+"name") in {"android.intent.category.LAUNCHER",
                                   "android.intent.category.LEANBACK_LAUNCHER"}
               for c in filt.findall("category")):
            launchers.add(component.get(A+"name"))
check(launchers == {"space.nuvio.nativelegacy.Icone_original"}, f"Unexpected enabled launchers: {launchers}")
check(app.get(A+"name") == "com.nuvio.tv.LegacyMasterApplication", "Wrong application owner")
check(any(c.get(A+"name") == "com.nuvio.tv.LegacyMasterPlayerActivity" and c.get(A+"exported") == "false"
          for c in app.findall("activity")), "Missing private official player Activity")
check(not any(c.get(A+"name") in {"com.nuvio.tv.MainActivity", ".MainActivity"}
              for c in app.findall("activity")), "Official home must not be registered")
if errors:
    raise SystemExit(f"APK verification failed: {len(errors)} check(s)")
print("PASS: Legacy application/launcher, private official player, ARM-only package, exact rebuilt native UI and artwork.")
