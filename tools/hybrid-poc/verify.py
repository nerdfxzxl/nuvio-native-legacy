import pathlib
import sys
from zipfile import ZipFile

original, = pathlib.Path(sys.argv[1]).rglob("*.apk")
with ZipFile(original) as old, ZipFile(sys.argv[2]) as new:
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
print("Original native UI bytes, artwork, both Activities and fork-specific playback class present.")
