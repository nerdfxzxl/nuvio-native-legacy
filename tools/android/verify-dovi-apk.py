"""Verify the official bridge is the sole packaged Android DV converter."""
import hashlib
import os
import pathlib
import struct
import subprocess
import tempfile
import zipfile

apks = sorted(pathlib.Path("build/android").glob("*-android-debug.apk"))
assert apks, "No debug APK found"
ndk = pathlib.Path(os.environ.get("ANDROID_HOME") or os.environ["ANDROID_SDK_ROOT"]) / "ndk/27.2.12479018"
readelf = ndk / "toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-readelf"
for apk in apks:
    with zipfile.ZipFile(apk) as archive, tempfile.TemporaryDirectory() as temp:
        for abi, elf_class, machine in (("armeabi-v7a", 1, 40), ("arm64-v8a", 2, 183)):
            assert f"lib/{abi}/libnuvio_dovi.so" not in archive.namelist(), "Old converter still packaged"
            name = f"lib/{abi}/libdovi_bridge.so"
            data = archive.read(name)
            assert data[:4] == b"\x7fELF" and data[4] == elf_class and data[5] == 1, name
            assert struct.unpack_from("<H", data, 18)[0] == machine, name
            target = pathlib.Path(temp) / (abi + ".so")
            target.write_bytes(data)
            symbols = subprocess.check_output([str(readelf), "--dyn-syms", "--wide", str(target)], text=True)
            for suffix in ("nativeGetBridgeVersion", "nativeIsConversionPathReady", "nativeProcessVideoSample"):
                assert any("Java_com_nuvio_tv_core_player_DoviBridge_" + suffix in line and " UND " not in line
                           for line in symbols.splitlines()), f"JNI export missing: {name} {suffix}"
            assert b"dovi-bridge-libdovi-capi-0.2" in data, "Real libdovi build marker missing"
            print(f"{apk.name} {name}: {len(data)} bytes sha256={hashlib.sha256(data).hexdigest()}")
