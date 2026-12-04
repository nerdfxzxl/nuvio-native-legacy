# Player 2 Android integration

Branch `feature/player-2-upstream-engine` starts at recovery `de2bdede0c569228a50ee8b75dfc05c0fda3a08d`. Original selector branch at investigation was `955764652ad71b3ffb4ffe5d6aed4b340ec6070e`. Official NuvioTV dev is pinned to `9ba270d600e35585226d672770c7d03aba4baeee`. Use git rev-parse HEAD for the current checkpoint. [Recovery APK 155](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47316324489) passed CI. Its rendering performance is physically unverified.

## Preservation baseline

- Confirmed on APK 153 by the owner: some original TV failures persist, average transfer around 20 Mbps versus approximately 100 Mbps in official, slow start and rebuffering. Working streams recovered. No failing-source trace or reusable media URL was supplied.
- Regression coverage: existing phone output policy, ARC passthrough, DSP, subtitle rendering, surface readiness, generation checks, resume, error and release ordering. Keep player.c and video_android.c commands, callbacks and UI ownership.
- Accepted source behavior: custom home, detail, selector, addon focus memory, player controls, overlays, preferences and gestures. Keep the tile-pinning and detail text reuse from 155. Physical FPS pending.
- Integration points: NvPlayer.criarPlayer builds the session for both direct and prepared opens. OrigemPlayer swaps factories at the unread byte offset on adoption. Native callbacks and surface retention stay with the existing session owner. Protect bounded silent preparation separately from normal Media3 loading.
- Official app substitutes common, datasource, datasource-okhttp, extractor, exoplayer and exoplayer-hls. Stock DASH, container, database and decoder use Media3 1.8.0. The official FFmpeg AAR exactly matches Legacy's existing dual-ABI pinned artifact.
- Official PlayerMediaSourceFactory combines shared HTTP transport, progressive range scheduling and optional cache. BitrateAwareLoadControl supplies a device byte target and lets Media3 control active loading. Do not import Compose, settings repositories or permissive TLS fallback into Legacy.

## Verification and continuation

Physical acceptance pending for TV and phone. Compare identical authorized failing and working streams in cold starts. Measure first frame, network payload during active loading, forward buffer and stall duration. Also test cancel, seek, resume, track switching, ARC and phone playback, profile persistence, and selector frame times in the same catalog.

## Candidate integration

The Android application graph replaces the six forked modules globally and stages checksum-pinned release AARs, engine JNI and AV1/IAMF/MPEG-H extensions from official dev. Original artifacts retain their notices. FFmpeg is already identical. DASH, decoder, database and container use the upstream-compatible Maven versions. The fork's TS extractor enables HDMV DTS and the upstream timestamp search window on TV. Existing renderer adapters keep DSP, passthrough, subtitles and frame callbacks under the same owner.

TV progressive playback uses the upstream ParallelRangeDataSource scheduler when enabled and within its memory budget. TV serial and adaptive media use shared OkHttp with official IPv4-first resolution and playback socket options. Provider headers, verified TLS and Media3 transfer events are preserved. The adapter removes upstream process-wide retained sessions and speculative cross-title caches so closing a source cancels its workers. Legacy's existing proof-aware seek cache remains available. Silent preparation uses serial reads until adoption. Active TV playback delegates loading and startup decisions to the customized DefaultLoadControl with the full effective byte target. Phone keeps its existing transport and loading policy around the shared engine.

Both profiles now adjust in 5 MB increments, keeping old presets and exact saved MB values. Official dev currently uses a 25 MB RAM step and exposes an optional 2048 MB range. Legacy uses the owner's requested increment and retains its 2048 MB endpoint and runtime device clamp. The existing live estimator accounts for configured HTTP chunks; allocator and process readings are separate.

Verification: native slider migration, both profiles' UI plumbing, tile pinning and detail label regression checks passed locally. Compilation, range fixture tests, packaged native libraries and device performance require verification. Check the Android APK workflow for this branch, fix compilation/packaging failures and record the successful run. Verify cold and prepared opens, signed headers, parallel cancel during seeks and cross-title switching before physical acceptance.
