# Definitive Android TV playback recovery

## Scope and baseline

All implementation work is on `recovery/definitive-tv-playback`, created from
`feature/official-stream-selector` at `955764652ad71b3ffb4ffe5d6aed4b340ec6070e`.
The primary branch was fetched explicitly and its latest 100 commits inspected.
The branch remains shallow beyond that history window.

| Branch | Verified revision | Relevant evidence |
|---|---|---|
| `feature/official-stream-selector` | `955764652ad71b3ffb4ffe5d6aed4b340ec6070e` | APK 151 handoff; last full Android workflow run built `0c7e38217969ceaad47d8f2289ba7e55af9cc306` |
| `feature/player-2-upstream-engine` | `981627974a6eae0e2a5d2782982539679d8a6846` | Integrated build 47348942243 passed; transport fixture tests and APK packaging checks passed |
| `experiment/nuviotv-master-hybrid-poc` | `fc12ae5f88177acb2c81f16904404380c86b3cbf` | Hybrid workflow 47413126888 passed; official player Activity handoff was headerless-only |
| `experiment/hybrid-direct-player` | `d3cb28d18e53f8523fb423a0a046ff1bb1b4a390` | Hybrid workflow 47529698891 passed; Legacy player path uses the upstream Media3 fork and TV transport changes |
| `experiment/legacy-master-nuvio-player` | `f7e847f7528e4a2038bdc92bdb00e6fc749f9f8f` | Workflow 47777819157 passed compilation/package gates; owner reports the imported official player still fails on the TV |

The primary history records APK 151 as compiled, not physically accepted.
`docs/TV_RECOVERY_AFTER_150.md` records that no sanitized failing-source trace
or reproducible media identity was available. The owner-reported comparison is
the only physical evidence in scope: Legacy on the Xiaomi TV can fail on
otherwise valid streams and has low throughput; phone playback is better; the
standalone official app reaches about 100 Mbps; the Legacy player in the
NuvioTV-master hybrid plays the formerly failing streams but still transfers
slowly. Successful CI is not evidence of physical playback acceptance.

The official `NuvioMedia/NuvioTV` `dev` branch was subsequently fetched
read-only at `100632ba5e4240ee6336ac387fb3db362dab6a4e` (shallow fetch). This
resolves the earlier access blocker. The official source confirms the TS
extractor settings and exposes material transport differences described below.
The old pins `9ba270d600e35585226d672770c7d03aba4baeee` and
`c78036174c60c16cd2dd172bd8a2d5df2401dbdf` remain historical references, not
the current verified `dev` revision.

## Comparative findings

### Legacy player versus the working direct-player hybrid

`git diff` and isolated worktrees show that the hybrid keeps Legacy's
`NuvioActivity`, SDL/native UI, `NvPlayer` session owner, renderer setup,
surface handoff, audio route/passthrough, subtitle delivery, and release/
recovery callbacks. The meaningful player-side changes are concentrated in
the Media3 dependency graph, HTTP source construction, active TV load control,
and MPEG-TS extractor configuration; this is not just a UI or Activity change.

* Primary uses stock Media3 1.8.0, `DefaultHttpDataSource`, and Legacy's
  `ParaleloDataSource`. The latter implements bounded parallel byte ranges,
  manual redirect following (including cross-protocol redirects), validators,
  retries, serial fallback, speculative queueing, and cancellation. Serial and
  parallel requests are not backed by the shared OkHttp client used in the
  hybrid.
* The direct hybrid replaces six Media3 modules with checksum-pinned local
  NuvioTV AARs (common, datasource, datasource-okhttp, exoplayer,
  exoplayer-hls, extractor); DASH, container, database, and decoder remain
  Media3 1.8.0. It adds OkHttp 4.12.0, Guava 33.3.1-android,
  `annotation-experimental` 1.3.1, and core-library desugaring. The AAR SHA-256
  manifest is `tools/android/player2-engine.sha256` on that branch. The
  optional IAMF extension was removed after the 16-KB ELF gate rejected its
  4-KB-aligned native library; the gate was retained. The existing FFmpeg
  decoder AAR is unchanged. The new engine also packages Media3 JNI, AV1, and
  MPEG-H libraries in both ARM ABIs.
* The hybrid's pooled TV HTTP client uses IPv4-first DNS, a playback
  `SocketFactory` that enables TCP no-delay and requests a receive buffer only
  when the kernel grants more than its reported autotuning ceiling, verified
  platform TLS, redirects, retries, and 15-second connect/read/write timeouts.
  It prefers HTTP/1.1; requests with provider headers can retry HTTP/2 after a
  403. The browser User-Agent has an in-memory fallback for hosts that reject
  it. Header values and full media URLs are not logged.
* `TvBaselineHttp` removes any provider-supplied `Range` header so Media3 owns
  byte offsets. `ParallelRangeDataSource` validates 206/Content-Range and
  representation identity, keeps provider headers, and falls back when a
  server ignores ranges. The TV progressive path uses this source; adaptive
  media and other serial TV HTTP use the shared OkHttp source. Phone and
  explicitly limited playback retain their existing transport. The local
  fixture tests cover unaligned ranges, provider headers, cross-chunk reads,
  short probes, range-ignoring servers, and malformed Content-Range.
* Primary `CargaPlayer` reserves up to one eighth (capped at 8 MiB) below its
  byte ceiling and combines a one-second loading floor with profile startup
  and rebuffer thresholds. The direct hybrid gives active TV playback the full
  planned byte target and delegates loading/start decisions to Media3. Silent
  preparation remains bounded. Phone retains the Legacy load policy.
* The direct hybrid configures the TV TS extractor to accept HDMV DTS audio and
  search up to 1,500 TS packets for timestamps. Primary uses the default
  `DefaultExtractorsFactory`. No evidence identifies the owner's failing
  streams as MPEG-TS or DTS, so this is a verified compatibility disparity,
  not a proven root cause.

The hybrid transport and dependency changes are coupled, and no controlled
hardware results isolate which one enables the Legacy player to open the
reported streams. The existing branch tests verify fixture correctness and
packaging, not real provider throughput or TV decoder behavior.

### Official NuvioTV `dev` versus Legacy

The read-only checkout at `100632ba5e4240ee6336ac387fb3db362dab6a4e` confirms
the following implementation differences in the active ExoPlayer path:

* **Extractor:** `PlayerRuntimeControllerInitialization.kt` configures
  `FLAG_ENABLE_HDMV_DTS_AUDIO_STREAMS` and a timestamp search of 1,500 TS
  packets. This exactly confirms the disparity identified between primary and
  the direct-player hybrid; the recovery's TV-only `TvTsExtractorPolicy`
  matches these settings while retaining phone defaults.
* **Engine selection:** `PlayerSettingsDataStore.kt` defaults the internal
  engine to ExoPlayer, with MPV and AUTO as other choices. The owner's actual
  standalone-app setting was not recorded, so the 100-Mbps report cannot be
  attributed to the ExoPlayer path without verifying that setting.
* **HTTP stack:** `PlayerPlaybackNetworking` uses OkHttp 4.12.0 and a shared
  connection pool (32 idle connections, three-minute keep-alive), IPv4-first
  DNS, TCP no-delay, redirect/retry support, and 15-second connect/read/write
  timeouts. Its normal client remains HTTP/1.1. Requests with provider proxy
  headers can retry once over HTTP/2 after a 403; browser User-Agents can
  retry with an in-memory fallback after 403/428. Legacy primary uses
  `DefaultHttpDataSource` and `ParaleloDataSource`; the direct hybrid adopted
  OkHttp and a separate range source.
* **Socket policy:** official serial playback requests an 8-MiB receive buffer
  only if the kernel grants more than its reported TCP autotuning ceiling.
  The opt-in many-connection source uses a no-delay socket factory without
  stacking that receive-buffer request on every chunk connection. This is a
  measured-kernel guard, not a recommendation to copy a fixed socket size.
* **Range path:** official `PlayerMediaSourceFactory` selects
  `ParallelRangeDataSource` only when parallel connections are enabled, only
  for progressive sources, and not for native Usenet. Its default setting is
  disabled; configured defaults are two connections and 16-MiB chunks. It
  probes bounded data, checks `Content-Range`/`Accept-Ranges`, falls back to
  one connection when range support is unavailable, gates startup
  prefetch, and dynamically clamps depth after rate limits. HLS/DASH use the
  shared OkHttp client serially. The reported standalone-app 100-Mbps result
  cannot be attributed to the parallel source without the physical app
  settings used in that comparison.
* **Load control:** official stock defaults are 15-s minimum, 45-s maximum,
  5-s initial and 3-s rebuffer thresholds, with a 50-MiB custom target value;
  the custom buffer engine and performance mode are opt-in. The performance
  helper uses a different, device-memory-bounded policy. These are not
  evidence for raising Legacy buffer sizes.
* **Lifecycle/rendering:** official ExoPlayer creation uses its own runtime
  controller, renderer setup, configurable libass pipeline, lifecycle-aware
  rebuild/release, and engine-switch/failover paths. Legacy owns its player
  session, surface handoff, audio route, subtitle delivery and release
  barriers through `NvPlayer`; no complete upstream lifecycle/UI was
  transplanted.
* **Important security exclusion:** official source includes a TLS fallback
  that accepts any certificate and hostname after an SSL exception. Legacy's
  verification checks must not be weakened to copy this behavior; no such
  fallback was added.

These are source-confirmed differences, not experimentally isolated
throughput causes. In particular, the direct-player hybrid already included
substantial transport changes yet was still reported slow on the TV. No
change was justified at the end of source comparison alone. The subsequent
opt-in A/B work below is a controlled comparison, not a confirmed throughput
fix or proof of root cause.

### Other hybrid experiments

`experiment/nuviotv-master-hybrid-poc` stages Legacy native UI libraries,
resources, and SDL host sources into the pinned official application and uses
an in-process one-shot token to open the official player Activity. Its first
handoff intentionally excludes streams with custom headers; it is not a
comparison of the production Legacy player under the same playback request.

`experiment/legacy-master-nuvio-player` makes Legacy the Android application
and imports the official player as a library. It disables native VOD playback
and starts a private official-player Activity; native playback remains for
trailers/detail UI, protected by a release barrier. Thus its failing official
player report does not contradict the working Legacy player in the direct
hybrid. Its failed build 47688196517 was a manifest collision between two
FileProvider authorities and paths resources; commit `f7e847f` separates the
Legacy provider, and build 47777819157 succeeds. Neither build establishes
physical playback.

## Upstream-style transport A/B continuation

The owner requested an in-app Legacy/upstream-style transport selector before
physical acceptance. These changes were committed and pushed to
`recovery/definitive-tv-playback` as `9aaba46`, based on `927b8ea`. Android
workflow [47862345098](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47862345098)
had one test-only host assertion failure, corrected in `d86aff3`. Workflow
[47863896581](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47863896581)
passed preflight and all Android-card tests but failed at Kotlin compilation:
the `upstream` stats snapshot was scoped inside a lambda and used afterward.
The scope fix was pushed in `eb62420`; workflow
[47866037322](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47866037322)
completed successfully: native/artwork preflight, full APK compilation,
Android playback recovery unit tests, and artifact upload all passed. The
verified APK artifact is `Nuvio-2.0.8-android-debug.apk` (86,998,613 bytes),
with both Android ABIs and SHA-256
`6a3e864243e8a7ca8b0cbd289bcf741ed8f45f793b7832cedee1a8ec6dc27565`.
See `docs/AI_HANDOVER.md` for the detailed audit. Physical A/B testing remains
outstanding.

* The append-only, device-local selector defaults to Legacy. The upstream
  style is used only for Android TV progressive HTTP(S); phones, limited
  playback, HLS/DASH and non-HTTP streams remain on Legacy. The setting is
  snapshotted for the next player open.
* The selected TV path uses Media3's OkHttp DataSource and DataSpec-generated
  ranges, a shared pooled OkHttp client, IPv4-first DNS, TCP_NODELAY,
  HTTP/1.1, normal redirects/retries, 15-second timeouts, conditional receive
  window handling, and official-style one-time browser User-Agent retry on
  403/428. Provider Range is not copied; authorization and other non-empty
  provider headers are retained. The transport does not log URLs or headers.
* Upstream timing is 15s/45s min/max, 5s initial and 3s rebuffer. The byte
  target is capped at 50 MiB and never raised above Legacy's device allocation;
  the existing parallel-memory reservation remains in place. The receive
  window is conditional, not a blanket buffer increase.
* Per-session diagnostics expose transfer/call counts, active calls,
  connection reuse, ranges/Content-Range, redirects, failures, status and
  protocol, allocator usage, and actual serial payload bytes. Origin data is
  limited to sanitized scheme/host/port; signed paths, query strings and
  authentication headers are not logged.
* The official HTTP/2-on-403 retry is not copied because Legacy currently
  flattens provider headers and does not preserve the `proxyHeaders`
  provenance that gates the upstream retry. The official trust-all TLS
  fallback is explicitly excluded. System TLS and hostname verification
  remain enabled.
* Kotlin policy and MockWebServer regression tests cover mode gates, byte/time
  caps, redirects, Media3 range behavior, header retention/filtering,
  connection reuse, User-Agent fallback, transfer measurement, origin
  sanitization, and receive-window decision thresholds. The Android workflow
  preflight now runs these tests and the updated P2 source contract.
* Local source/localization checks pass. In Actions run `47862345098`, native
  ARM64 compile-check and artwork validation passed; 16 of 17 Android-card
  tests passed, with one brittle loopback-host assertion. That assertion was
  fixed in `d86aff3`. Run `47863896581` passed native/artwork preflight and all
  17 Android-card tests, but `:app:compileDebugKotlin` failed with
  `Unresolved reference 'upstream'` at `NvPlayer.kt:2714`, then the other
  references in the same scope. Commit `eb62420` moves the snapshot outside
  the lambda. Subsequent workflow `47866037322` passed compilation, playback
  recovery unit tests and APK upload; its artifact hash and validation are
  recorded below.
* Local Android-card test and APK build remain unverified: the only installed Java is Temurin 27.0.1.1, which
  the Gradle/Kotlin toolchain rejects; `ANDROID_HOME` and an SDK are absent.
  Native SDL tests also need SDL2 development headers, and the P5 Kotlin tests
  need `kotlinc`. The configured Actions workflow produced the verified A/B
  APK; no physical TV/phone result exists at this checkpoint.

## Verified defects, hypotheses, and guardrails

* **Confirmed source gap, corrected on this branch:** the primary TS extractor
  did not enable the HDMV-DTS/timestamp-search behavior present in the working
  direct hybrid. `TvTsExtractorPolicy` now applies those settings to TV
  playback only; phone playback keeps Media3's prior extractor defaults. The
  affected stream format is still unknown, so this is a verified disparity
  correction, not a proven fix for the owner's failing stream.
* **Confirmed subtitle-default issue, corrected:** the native subtitle style
  default and Restore default previously enabled outline. Both now default to
  no outline. Existing settings with `leg_tocado` preserve an explicitly
  selected border; a stored outline is migrated to off only when that marker
  proves the border was untouched. Files without the marker retain their
  stored value because it may represent an older manual choice.
* **Unconfirmed:** the exact cause of the originally failing stream errors,
  the cause of the TV/phone throughput gap, and whether connection reuse,
  DNS ordering, HTTP negotiation, buffer policy, native library/resource
  contention, or decoder selection dominates. No sanitized error trace,
  first-frame timing, or per-stage physical transfer sample was supplied.
* **Not established:** any physical improvement from branch compilation,
  CI transport fixtures, or source comparison. The transport code and
  regression suite passed CI, but a controlled Legacy/upstream-style
  comparison has not been performed on hardware. No unconditional socket
  tuning or increase above the current device-specific load-control budget is
  based on the reported 20/100 Mbps figures.
* The recovery adds a bounded failure-stage summary (source/extractor,
  selection, renderer, first frame, or active playback) with playback state,
  track count, video MIME, first-frame status, forward buffer, transferred
  bytes, range counters, and allocator/load-control bytes. Error causes remain
  restricted to exception class names and allowlisted codes. No URL, title,
  file name, request header, token, or initialization bytes are logged.
* Preserve the native Legacy UI/navigation, profiles and sync, resume
  ownership, Continue Watching, HDR/Dolby Vision, ARC passthrough, subtitles,
  phone behavior, and the existing 60-second live recovery timeout. No
  unrelated UI, buffer, animation, or certificate-verification changes.

## Implementation and verification log

* Recovery branch created locally from the verified primary revision; no
  existing branch was modified or merged.
* Official NuvioTV `dev` was fetched read-only at
  `100632ba5e4240ee6336ac387fb3db362dab6a4e`; no source from it was merged.
* Added the TV-only TS extractor policy and stage-classified failure
  diagnostics, plus JVM tests for TV/phone policy and failure-stage cases.
* Disabled subtitle outline in the native default and Restore style. Added a
  narrow preference migration for stored defaults with a known untouched
  marker, while preserving explicit/manual settings and unmarked legacy files.
  Added regression cases for the new default, migration, and manual-choice
  preservation, including unmarked legacy files; made `tests/player_prefs.sh`
  usable on Linux and added it to Android preflight.
* Added `:app:testDebugUnitTest` to the Android workflow after the APK build so
  `PlaybackRecoveryPolicyTest` runs before artifact upload.
* Commit `9aaba46` adds a device-local upstream-style
  transport mode, conservative upstream-compatible load thresholds,
  conditional pooled OkHttp transport, actual-transfer metrics, and focused
  policy/MockWebServer tests. It also updates the CI preflight source
  contracts. This does not transplant the NuvioTV application or its UI.
* Source investigation and CI history are complete. No Android SDK, Android
  NDK, Gradle cache, or Android dependency cache is installed locally, so the
  build ran in GitHub Actions.
* `bash tests/audioescolha.sh` and TV recovery contract tests
  (`physical_recovery_146.py`, `_147.py`, `_149.py`) passed locally. The
  expanded `tests/player_prefs.sh` could not compile locally because SDL2
  development dependencies are absent. Its first Actions attempt
  (`47847071509`) exposed a missing Linux `-lm` link flag; that was corrected.
  Retry [`47848102832`](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47848102832)
  passed C/native preflight, full APK compilation, and
  `:app:testDebugUnitTest`; the APK artifact upload succeeded.
* Downloaded `Nuvio-2.0.8-android-debug.apk` (86,976,297 bytes) and verified its
  ZIP integrity. SHA-256:
  `f960805cb2ad63fbf1539007f88a1965dbe744d3455ad672ea9d3bf1cb377590`.
  The Actions artifact is available from the run for 14 days.
* The transport A/B APK from successful run
  [`47866037322`](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47866037322)
  passed native/artwork preflight, full APK compilation, Android playback
  recovery unit tests, and upload. The 86,998,613-byte
  `Nuvio-2.0.8-android-debug.apk` passed ZIP integrity checks and contains
  both `arm64-v8a` and `armeabi-v7a`. SHA-256:
  `6a3e864243e8a7ca8b0cbd289bcf741ed8f45f793b7832cedee1a8ec6dc27565`.
  The artifact is available for 14 days; it is a build result, not physical
  playback acceptance.
* Recovery commits `e07a641`, `f606c31`, `b8adba6`, `9aaba46`, `1013fc8`,
  `466cf83`, `d86aff3`, `eb62420`, and `c78af0a` are pushed to
  `recovery/definitive-tv-playback`. Review PR
  [#2](https://github.com/nerdfxzxl/nuvio-native-legacy/pull/2) targets
  `feature/official-stream-selector` and remains open, unmerged.
* The earlier successful APK run did not contain the new A/B transport.
  Run `47863896581` passed preflight but did not build an APK due to Kotlin
  compilation failure; commit `eb62420` fixed the scope issue and run
  `47866037322` produced the verified A/B APK above. Physical TV/phone
  validation is still outstanding. No throughput cause or physical acceptance
  is confirmed; build and tests are not a substitute.

## Continuing work

1. Keep further work on `recovery/definitive-tv-playback`; do not merge any
   experiment branch. Review and update PR #2 without merging automatically.
2. The A/B APK and SHA-256 from run `47866037322` are recorded above. Download
   the artifact from that run, install it on the target TV and phone, and
   execute the controlled comparisons below; avoid repeated full builds
   unless a new source change requires one.
3. Physical comparison must use identical authorized working/failing sources
   and settings. Record sanitized first error/stage, time to first frame,
   actual payload bytes/second during active loading, forward buffer,
   rebuffer duration/count, codec/renderer, ARC/HDR/subtitle results, and
   phone smoke results. Do not retain or publish signed URLs or credentials.
4. If unresolved after these local changes, continue from the logged branch
   and source revisions above and obtain a sanitized device trace. Never claim
   upstream parity or physical acceptance from compilation alone.
