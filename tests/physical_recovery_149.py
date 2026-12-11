#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p): return (root/p).read_text()
k="android/app/src/main/java/space/nuvio/nativelegacy/"
n=read(k+"NvPlayer.kt")
http=read(k+"ParaleloDataSource.kt")
policy=read(k+"HdrPolicyP5.kt")
main=read("src/main.c")
assert "extraPrefetch = !r.phonePcm" in n
assert "val depth = if (!background) 1 else conexoes + if (extraPrefetch) 1 else 0" in http
assert "if (!background && !demand) return" in http
assert "allowBackgroundPrefetch = { r.phonePcm || r.backgroundHttpReady }" in n
assert "r?.backgroundHttpReady = true" in n
assert "accelerated + stock.filter { it !in accelerated }" in policy
assert "if (mobile) return stock" in policy
assert "[device-playback]" in n
assert "effectiveChunkMB=" in n
assert '&& !(getenv("NUVIO_INTERFACE_AUTO")' in main
assert 'android_pedir_superficie(pedeW, pedeH);' in main
print("PASS TV queue, hardware-first fallback, effective network settings and physical-TV UI holder contracts")
