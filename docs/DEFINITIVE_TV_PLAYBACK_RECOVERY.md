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
network or buffer change is justified without sanitized device measurements.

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
  local HTTP fixtures, or source comparison. No network parameter or buffer
  size is being raised based only on the reported 20/100 Mbps figures.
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
* Source investigation and CI history are complete. No Android SDK, Android
  NDK, Gradle cache, or Android dependency cache is installed in this
  workspace. Local Android compilation is therefore not currently available.
* `bash tests/audioescolha.sh` passed. The three existing TV recovery contract
  tests (`physical_recovery_146.py`, `_147.py`, `_149.py`) passed. The updated
  `tests/player_prefs.sh` cannot run locally because SDL2 development
  dependencies are absent; before it was made platform-aware, the repository
  script also failed here on its macOS-only `-framework OpenGL` flag. The new
  Android JVM tests have not run locally because the Android SDK/Gradle
  dependency environment is absent. `git diff --check` passed.
* The earlier official reference fetch and application commit were denied;
  the owner later explicitly authorized both. The read-only fetch succeeded.
  Only the handover document has been committed and pushed so far; the
  application recovery changes remain staged pending final validation.
* No recovery Actions run or APK artifact exists yet. The workflow run and
  physical acceptance results remain pending.

## Continuing work

1. Keep all edits on `recovery/definitive-tv-playback`; do not merge any
   experiment branch. Commit and push the staged implementation, workflow test,
   and updated handoff.
2. Manually dispatch `.github/workflows/android-debug.yml` once. It includes
   the portable subtitle-preference C regression and the Android JVM recovery
   tests, and retains the existing ELF, TLS, APK privacy, and dependency
   checksum gates.
3. If an APK is produced, record its exact run URL, artifact/hash, and source
   commit here. Do not call it TV-accepted without the Xiaomi TV and phone
   checks.
4. Physical comparison must use identical authorized working/failing sources
   and settings. Record sanitized first error/stage, time to first frame,
   actual payload bytes/second during active loading, forward buffer,
   rebuffer duration/count, codec/renderer, ARC/HDR/subtitle results, and
   phone smoke results. Do not retain or publish signed URLs or credentials.
5. If unresolved after these local changes, continue from the logged branch
   and source revisions above and obtain a sanitized device trace. Never claim
   upstream parity or physical acceptance from compilation alone.
