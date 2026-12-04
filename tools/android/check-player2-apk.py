"""Verify the customized Media3 reader and its matching native backend in the full APK."""
import sys
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as apk:
    for abi in ("arm64-v8a", "armeabi-v7a"):
        for library in ("libmedia3_exoplayer_jni.so", "libffmpegJNI.so", "libgav1JNI.so",
                        "libiamfJNI.so", "libiamf.so", "libmpeghJNI.so"):
            assert apk.getinfo(f"lib/{abi}/{library}").file_size > 0, (abi, library)
    classes = (b"Landroidx/media3/common/ByteBufferDataReader;",
               b"Landroidx/media3/exoplayer/upstream/DefaultAllocatorNative;",
               b"Lspace/nuvio/nativelegacy/ParallelRangeDataSource;")
    missing = set(classes)
    for name in apk.namelist():
        if name.startswith("classes") and name.endswith(".dex"):
            data = apk.read(name)
            missing = {descriptor for descriptor in missing if descriptor not in data}
    assert not missing, missing
print("Verified customized Media3 classes and playback libraries in both ARM APK directories")
