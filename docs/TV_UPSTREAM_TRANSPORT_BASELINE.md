# TV upstream transport baseline (diagnostic, not physical acceptance)

Legacy parent 955764652ad71b3ffb4ffe5d6aed4b340ec6070e; official dev c78036174c60c16cd2dd172bd8a2d5df2401dbdf.
APK 151 is the previous compiled baseline; see docs/TV_RECOVERY_AFTER_150.md.
The owner reports slow startup, buffering at approximately media bitrate, failing streams, and no noticeable UI smoothness improvement. No sanitized device trace available.

## Verified source differences
- Legacy NvPlayer uses stock Media3 1.8.0, DefaultHttpDataSource and custom ParaleloDataSource with a TV-only speculative queue. Official PlayerPlaybackNetworking uses a shared OkHttp client; PlayerMediaSourceFactory uses direct or parallel OkHttp transport depending on configuration. Official app also substitutes a customized Media3 engine, so this is not full engine parity.
- Legacy CargaPlayer overrides both shouldContinueLoading and shouldStartPlayback and reserves a soft byte target. Official BitrateAwareLoadControl delegates those decisions to Media3 and supplies a memory-derived byte target. Leave this variable unchanged for the first comparison.
- Legacy renderer and native SDL UI differ from official Compose rendering. Prior UI hot-path fixes did not establish physical performance parity.

## Experiment A
On TV progressive HTTP only, use a pooled standard OkHttp Media3 data source, no custom parallel queue and no VOD disk cache. Existing cache is not intentionally erased. Use the same source for preparation and adoption; preserve byte counting and current startup/load control, surface lifecycle, audio/subtitle/decoder behavior and error policy. Recalculate the memory allocation without parallel overhead. Preserve phone, adaptive sources and explicit limited connection behavior. Keep TLS verification. Provider Range is filtered; Media3 owns range offsets. No secrets or URLs logged by new code.

This intentionally changes the effective buffer byte budget as well as transport because the queue no longer reserves memory. It is a combined network-path isolation, not proof that OkHttp alone fixes anything. HTTP settings and cache are temporarily overridden for eligible TV playback on this recovery branch. Do not merge until device acceptance.

## Tests and next gates
Added Robolectric tests for eligibility and header handling. Existing tests retained. Recovery branch push runs normal Android debug preflight and packaging via a branch-scoped workflow change. Compile/test and build result are pending, not claimed successful.

Test same authorized progressive source in APK 151, this candidate, and official NuvioTV, using same TV network/settings and cold starts; record time to first frame, first error code, actual payload throughput during active loading, forward buffer and stall duration. Test one formerly failing and one playable source. Phone smoke test must match previous behavior.
If baseline improves, isolate cache and parallel downloader separately, then restore validated parallel throughput. If it does not, compare stock active load-control policy, then decoder/extractor/engine differences, using a separate candidate. UI performance remains outstanding; profile SDL frame times, texture uploads and main-thread work against upstream interaction behavior, not animation duration alone.

## APK 152 CI failure and correction
Run [152](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47296552694) passed native C/artwork preflight and compiled the Kotlin test module. The test runtime classpath failed before executing tests: Maven Central HTTP 429 downloading org.robolectric:nativeruntime-dist-compat:1.0.16. Full APK packaging was skipped. The existing Robolectric JVM resolver mirror setting does not affect Gradle artifact resolution. Route only the affected module through the same Google-hosted Maven Central mirror using Gradle exclusiveContent; keep its version, all tests and all playback source unchanged. Retry the full gated build on the recovery branch.

## User physical report after APK 153
Previously working streams are restored; originally failing sources still fail. Reported average throughput ~20 Mbps; buffer behavior remains unsatisfactory. User explicitly deferred playback fixes. No player engine, HTTP transport, load policy or decoder changes in this checkpoint. No physical logs supplied. Retain this state for subsequent diagnosis.

## Non-playback UI checkpoint
Android RAM target now uses the existing numeric editor for both profiles: Automatic or 32–2048 MB in 32 MB increments. Old 0/1/2/3 preferences migrate to 0/64/128/256 MB. Exact requested MB travels through the existing buffer profile JNI; the existing device-safe allocation clamp is unchanged. Live configured-memory estimate uses pending values and the existing memory estimator. The estimate is for configured HTTP settings, not a measurement of real RAM; this branch still bypasses parallel HTTP and disk cache for eligible TV VOD. Non-Android retains presets.
Selector rendering now pins already-resident visible text tiles before any card uploads, preventing a newly exposed card from evicting later visible tiles in the same frame. No UI behavior or playback source selection changes. Added migration/source tests to full Android preflight. Detail page performance and measured 60 FPS remain open; no unmeasured claim of success. Build verification pending.

Detail action chips were requesting a differently colored rasterized glyph texture at every focus spring step and repeatedly checking trailer availability. Render white cached labels with GPU tint, and build the action list once per draw; event handling and action order are unchanged. This reduces avoidable text-cache churn and provider lookups, but is not proof of the reported post-stream-load slowdown's root cause. Full build and physical frame measurements are pending.
