#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p): return (root/p).read_text()
a=read("src/app.c"); s=read("src/streams.c"); r=read("src/plrui.c")
p=read("src/player.c"); v=read("src/video_android.c")
k=read("android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt")
act=read("android/app/src/main/java/space/nuvio/nativelegacy/NuvioActivity.kt")
assert 'stream_invalidar("new source target")' in s
assert "!stream_lista_do_alvo(folhaAlvo)" in a
assert "folhaReloadTopo && filtro==0" in s
assert "focoFixo >= 0 ? focoFixo : filtrado(foco)" in s
assert "nv_mobile_startup_deadline(1, prazoManual" in a
assert "if (sombra) gfx_arco" not in r
assert "video_android_janela_exata" in p and "video_android_janela_exata" in v
assert "PlaybackMemoryBudget.device" in k and "PlaybackMemoryBudget.device" in act
assert "allocation.chunkBytes" in k and "allocation.bufferMb" in k
assert "nativeTrueBars" in k and "player_true_black_bars" in p
print("PASS source ownership, refresh focus, spinner, geometry, shared memory budget and black-bar preservation contracts")
