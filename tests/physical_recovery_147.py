#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p): return (root/p).read_text()
base="android/app/src/main/java/space/nuvio/nativelegacy/"
n=read(base+"NvPlayer.kt")
http=read(base+"ParaleloDataSource.kt")
guard=read(base+"StartupMediaGuard.kt")
mem=read(base+"PlaybackMemoryBudget.kt")
fc=read("src/fontecache.c")
s=read("src/streams.c")
assert "player?.stop()" in n[n.index("private fun falhaVideo"):n.index("private fun confirmarRetomada")]
assert "recursosAtuais?.carga?.cancelada = true" in n
assert "r.startupGuard.observe" in n and "startup-stop=" in n
assert "128L * 1024L * 1024L" in guard and "25_000L" in guard
assert "parameters.bufferedDurationUs < 1_000_000L" in n
assert "parameters.bufferedDurationUs >= floorUs" in n
assert "bytes - minOf(bytes / 8, 8 shl 20)" in n
assert "continueSerialAtPlayhead()" in http
assert "f.get(chunkWait, TimeUnit.SECONDS)" in http
assert "spec.subrange(pos - spec.position, fim - pos)" in http
assert "Server ignored a large HTTP byte range" in http
assert "else autoRoom" in mem
assert "detail_aberto() || stream_folha_aberta() || player_aberto()" in fc
assert "if (!lista[i].display.length && !t->descMedida)" in s
assert "detail_episodios_netflix_aberto() || detail_aberto()" in read("src/main.c")
print("PASS bounded startup/terminal stop, forward reserve, same-range failover, speculative-work and detail profiling contracts")
