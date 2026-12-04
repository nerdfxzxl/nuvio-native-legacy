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
## Implementation checkpoint

Parent 1b7a7c26566067237a056bed7143cc065e098bdf. NvPlayer and StartupMediaGuard now allow positive-duration samples to drain when the allocator reaches its Media3 byte target. APK 146 and earlier allowed progress at the hard ceiling. Both paths keep their device budget and preload cap. HdrPolicyP5 and player.c distinguish pre-handoff budget exhaustion from a codec rejection. The same terminal stop and explicit recovery controls own cancellation.

ParaleloDataSource now waits for demand beyond the initial TV probe before creating range workers, including tail probes. Steady reading still uses the configured workers and spare slot. Phone starts its existing pool at open. Cancellation iterates the concurrent set directly while workers retire connections. No bitrate estimate, chunk size or timeout was increased. Tests cover extractor seeks, exact network payload and the transition to a full queue.

The SDL detail action layout repeatedly computed every More menu entry merely to check visibility. That called the movie stream availability check and account locks after results arrived. detail.c now short-circuits cheap, sufficient eligibility checks. The menu itself still calculates every entry on demand. streams.c avoids computing discarded resolution and HDR groups per VOD result, removes a duplicate geometry measurement, and warms the nearest two tiles from the entering edge instead of traversing tall offscreen paragraphs from their tops. StreamCardText releases canceled tile jobs before purging and transfers the fresh JNI payload directly to its worker. Existing cache keys, focus identity, upload ceiling, clipping and Dynamic Clock transitions remain in use.

Tests in tests/android-card exercise the production guard and HTTP source with Robolectric. The regular Gradle preflight gates APK packaging on their success. Android app range tests cover demand activation. Local source contracts for 146/147/149, selector timing and detail actions passed. Local player-info compile initially lacked SDL2 headers. Use the full workflow result for Android compilation and acceptance. Check baseline and candidate with identical source, resume point, cache condition and phone/TV settings. Record time to first frame, bytes before handoff, rebuffer count/duration and actual frame-time samples before calling device acceptance.

## APK 151 verification

[Integrated run 151](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47206737605) passed both Android preflight and full debug packaging at `0c7e38217969ceaad47d8f2289ba7e55af9cc306`. [Download the uploaded artifact](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47206737605/artifacts/15774597689). The archive contains the debug APK. GitHub recorded 81,284,908 bytes and archive SHA-256 `d24277cfa49f66a2a97fd6b352b451b791c81acb8b21c9ba691e1272697ecea5`.

The Android regression exercised three extractor probes on a 16 MiB fixture, including a seek and return. It verified three requests and 3 MiB of payload. The positive-duration saturated allocator test passed, along with stream-card graphics checks. Native and JVM checks covered handoff, error actions, audio route and HDR policies, delayed callback ownership, stream parsing, post-play and player HUD geometry. CI ran the full configured preflight and compiled the application. There is no physical device trace in this run.

Resume with the APK above. Compare one previously failing source and one playable high-bitrate source on the Xiaomi and official NuvioTV with matching settings. If startup fails, retain the first error code and stage (including startup-stop, forwardMs, selected video and decoder) before retrying. For the closed detail page and open selector, compare frame-time samples before/after source loading and during held D-pad navigation. Record phone playback and HDMI ARC smoke results alongside the TV evidence. End-to-end TV acceptance remains open.
