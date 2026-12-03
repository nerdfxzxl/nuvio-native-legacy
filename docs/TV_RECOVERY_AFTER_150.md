# TV recovery following APK 150

Investigation baseline `8c8ba095f33c2678e01e4c47027c62a09e247ac2`. Upstream dev `4ea044dfb0e564f48bee15521968a745736c5957`. [APK 150](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/46841177054) compiled. Owner reports newly failing streams, rebuffering and slow UI on the Xiaomi TV, excellent phone playback. No stream-specific known-good SHA or sanitized failure trace has been supplied. The reports for 145–149 and APKs 147–150 show CI success throughout.

## Source findings

- 19b61cc introduced conflicting active load/start gates. At the hard byte ceiling the loader always stops but the startup/rebuffer floor can still forbid playback with positive playable duration. Between the soft and hard targets the rebuffer floor can also exceed the forward loading override. Upstream BitrateAwareLoadControl lets Media3 decide startup and uses its memory budget as the byte target. Smaller TV heaps reach Legacy's limits sooner.
- 8c8ba09 extended TV range speculation before the extractor consumes the first probe. Each cue/index seek can abandon a full queue, charging actual network bytes to the 128 MiB pre-handoff guard. Upstream PlayerMediaSourceFactory gates background prefetch at startup. Phone skips the extra slot. Keep validated ranges, byte/time budgets and exact resume offsets.
- Official uses Compose keyed LazyColumn and remembered metadata. Legacy draws native SDL cards through a viewport and Android text tile cache. Investigate repeated geometry/ranking work and hidden detail frame consumers. See tests and prior reports for focus continuity.
- Both use Media3 decoder fallback. Legacy also has custom HDR codec adapter, guarded renderer, surface handoff, route recovery and per-device audio policy. TV prefers hardware and may use HDMI passthrough. Phone uses stock candidate ordering and PCM. No trace implicates one specific codec.
- Source findings explain possible failures. No physical throughput, decoder, ARC or frame pacing result yet.

## Continuation

Implement and test positive-duration start at memory saturation, bound unnecessary startup range work on TV, audit native detail/selector hot paths, run integration and trigger full Android build. Record changes, tests, CI URLs and remaining physical checks here. Starting files: NvPlayer.kt, ParaleloDataSource.kt, src/streams.c and src/app.c.