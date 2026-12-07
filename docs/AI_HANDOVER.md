# Android TV playback recovery: execution and permission audit

This report records the available execution history for the Android TV
playback recovery task. It is an audit of work and access, not a claim of
physical playback acceptance. Credentials, tokens, private URLs, signed stream
URLs, and secret values are intentionally omitted.

## Current continuation update (2026-12-07)

This update supersedes earlier status statements below where noted. The owner
explicitly authorized preserving/committing/pushing the staged recovery work,
fetching official NuvioTV read-only, wiring regression tests into
`android-debug.yml`, and running the APK workflow, with no paid spending and
no changes to other branches.

- Successfully fetched official `NuvioMedia/NuvioTV` `dev` read-only at
  `100632ba5e4240ee6336ac387fb3db362dab6a4e`. It is a shallow fetch into a
  local read-only remote-tracking ref; no official source was changed.
- Verified that official `PlayerRuntimeControllerInitialization.kt` configures
  the same HDMV-DTS flag and 1,500-TS-packet timestamp search now used by the
  recovery's TV-only extractor policy.
- Official source uses OkHttp 4.12.0, shared pooling, IPv4-first DNS,
  conditional receive-buffer requests, HTTP/1.1 with a narrow HTTP/2-on-403
  fallback, provider-User-Agent fallback, and a gated progressive range path.
  Official defaults disable parallel connections and its performance/buffer
  engines; configured range defaults are 2 connections and 16-MiB chunks.
  Official internal engine defaults to ExoPlayer but permits MPV/AUTO; the
  owner's actual standalone-app engine setting was not captured.
  The stock/custom buffer values and important TLS caveat are documented in
  `DEFINITIVE_TV_PLAYBACK_RECOVERY.md`. The TLS trust-all fallback is
  intentionally not copied because it weakens certificate and hostname
  verification.
- No throughput root cause is confirmed. The direct Legacy-player hybrid
  already had substantial transport changes and was still reported slow;
  device settings, sanitized playback traces and comparative measurements are
  unavailable. No network or buffer tuning was inferred from source alone.
- Added a preference test for legacy subtitle settings that lack the
  `leg_tocado` marker. Added `:app:testDebugUnitTest` after APK build and before
  upload in `.github/workflows/android-debug.yml`; this was previously denied
  and is now explicitly authorized.
- Latest local checks passed `bash tests/audioescolha.sh`, recovery contracts
  146/147/149, `bash -n tests/player_prefs.sh`, and staged/unstaged whitespace
  checks. The expanded `bash tests/player_prefs.sh` invocation now selects the
  Linux linker path but cannot compile because SDL2 headers and development
  packages are absent. The workflow preflight installs those packages.
- Recovery commit `f606c31` was pushed to
  `recovery/definitive-tv-playback`. The first workflow run,
  [47847071509](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47847071509),
  failed in the preflight linker for the C preference test because Linux
  `-lm` was missing. The link fix was committed as `b8adba6` and pushed.
- Retry run
  [47848102832](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47848102832)
  succeeded. It passed Android C/native preflight (including SDL-backed
  subtitle preference tests), the debug APK build and
  `:app:testDebugUnitTest`, then uploaded
  `Nuvio-2.0.8-android-debug.apk` (86,976,297 bytes; SHA-256
  `f960805cb2ad63fbf1539007f88a1965dbe744d3455ad672ea9d3bf1cb377590`).
  The downloaded APK passed ZIP integrity validation. This is build/test
  evidence only, not hardware acceptance.
- Opened review PR
  [#2](https://github.com/nerdfxzxl/nuvio-native-legacy/pull/2) from
  `recovery/definitive-tv-playback` to `feature/official-stream-selector`.
  Updated its description with final CI and APK evidence; it remains open and
  has not been merged.
- `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md` records the verified official
  comparison. Recovery code, CI wiring and both handoffs are committed and
  pushed.
- Billing and Actions-permissions API reads returned HTTP 403
  `Resource not accessible by integration`. The repository API reports this
  repository public. Current GitHub documentation says standard hosted-runner
  usage in public repositories remains free; the planned workflow remains on
  `ubuntu-24.04`, does not enable paid features, and no paid spending setting
  was changed. The repository currently reports 99 Actions caches totaling
  12,485,896,448 bytes and 27 unexpired artifacts totaling approximately
  2.79 GiB; cache entries observed are on experiment branches, not the
  recovery/default branch.
- The Android SDK/NDK and Gradle dependency cache are also absent locally.
  Run `47848102832` produced an APK artifact and hash; physical TV/phone
  acceptance remains outstanding.

## Current upstream-style transport A/B continuation (2026-12-07)

This section records the later transport work requested after APK #160. The
implementation is committed and pushed on `recovery/definitive-tv-playback`
as `9aaba46`, based on `927b8ea`; the MockWebServer host assertion fix was
pushed in `d86aff3`. Run
[47862345098](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47862345098)
had one test-only failure; run
[47863896581](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47863896581)
passed preflight but failed Kotlin compilation on the `upstream` snapshot's
scope. The fix is committed and pushed as `eb62420`; workflow
[47866037322](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47866037322)
completed successfully on `eb624207a3220ded7f018e7b64c2c59fb03d63ad`.
Preflight, the full debug APK build, Android playback recovery unit tests, and
artifact upload all passed. Downloaded
`Nuvio-2.0.8-android-debug.apk` (86,998,613 bytes), verified ZIP integrity and
both `arm64-v8a` and `armeabi-v7a` libraries; SHA-256:
`6a3e864243e8a7ca8b0cbd289bcf741ed8f45f793b7832cedee1a8ec6dc27565`.
The APK is available as the workflow artifact for 14 days. This is not
physical acceptance or evidence of improved throughput.

### Official-source comparison

The read-only `readonly/NuvioTV/dev` ref was inspected at
`100632ba5e4240ee6336ac387fb3db362dab6a4e`. Relevant source includes
`PlayerPlaybackNetworking.kt`, `PlaybackSocketFactory.kt`,
`PlayerMediaSourceFactory.kt`, `PlayerSettingsDataStore.kt`,
`BitrateAwareLoadControl.kt`, and `NuvioExoPlayerPerformanceHelper.kt`.

- Official playback uses OkHttp 4.12, an HTTP/1.1 client, a dispatcher capped
  at 64 requests / 32 per host, 15-second connect/read/write timeouts, normal
  TLS verification, redirect following, and retry-on-connection-failure.
  The performance helper retains a process-shared 32-idle-connection pool
  for three minutes. The exact standalone app engine and settings used in the
  owner's comparison were not captured.
- The official socket factory prioritizes IPv4, enables TCP_NODELAY, and asks
  for an 8-MiB receive buffer only when the granted size is above the
  `/proc/sys/net/ipv4/tcp_rmem` maximum, or at least 16 MiB when that ceiling
  cannot be read. This is conditional; it is not a blanket buffer increase.
- The official browser-style User-Agent can be retried once as
  `NuvioPlayer/1.0` on HTTP 403/428. A successful host is remembered in
  memory. The official playback client also has a narrow HTTP/2-on-403 path
  for HTTPS requests known to carry add-on `proxyHeaders`.
- The official saved load-control defaults are 15s minimum, 45s maximum, 5s
  initial playback and 3s after rebuffer, with a default target of 50 MiB.
  The separate performance helper can use a larger default memory target
  (175 MiB) and custom allocation policies; it is not equivalent to the
  saved default. No owner-specific standalone settings were available.
- Legacy uses `ParaleloDataSource` for progressive streams with up to four
  explicit range connections and 4-MiB chunks. That source, buffering,
  transport, and resource lifecycle differ from Media3's serial HTTP data
  source. Those source differences do not by themselves establish a root
  cause for the TV throughput gap.

### Changes in this continuation

- Added a device-local, default-Legacy selector under Android HTTP settings:
  `Legacy` or `Upstream-style`. Its persisted index is append-only. A choice
  is snapshotted for the next player open; no existing native UI/player
  transplant was made.
- Upstream-style is eligible only for Android TV progressive HTTP(S). Phone
  playback, limited sessions, adaptive HLS/DASH and non-HTTP sources remain
  on the Legacy path. Media3 owns range generation; provider `Range` and
  `User-Agent` properties are handled separately, while other non-empty
  provider headers are retained.
- Added pooled OkHttp transport, IPv4-first DNS, TCP_NODELAY, conditional
  receive-window handling, 15-second timeouts, HTTP/1.1, redirect/retry
  behavior, and the bounded official-style 403/428 browser User-Agent retry.
  Standard platform TLS/hostname verification remains enabled. The
  trust-all TLS fallback is intentionally excluded.
- Added official timing thresholds to upstream-style mode while capping
  `targetBufferBytes` at 50 MiB and never raising the device-specific Legacy
  allocation. The existing memory planner still accounts for parallel
  reservation, so upstream mode does not silently spend that reserved memory.
- Added per-session transport diagnostics for calls/active calls, socket
  connects and pool reuse, range intents and `Content-Range`, redirects,
  failures, status/protocol and sanitized origin, plus actual serial-transfer
  payload bytes feeding the existing passive meter. No full URL, credentials
  or request headers are logged. Source URI parsing is cached per transfer to
  avoid repeated URL allocations on each byte callback.
- The official HTTP/2-on-403 retry is not implemented. Legacy currently
  flattens provider headers and does not preserve the official distinction
  between `proxyHeaders` and ordinary authorization headers; applying HTTP/2
  retries to all 403s would be speculative. The TLS verification fallback is
  also deliberately not copied.
- Added transport policy and MockWebServer regression tests for mode gating,
  load thresholds/byte caps, range handling, redirects, header filtering,
  connection reuse, User-Agent fallback, transfer accounting, sanitized
  origin, and receive-window decision thresholds. Updated the older P2 source
  contract for the extracted transfer counter/audio gate and added it to
  Android preflight.

### Validation and remaining work

- Passed locally: `python3 tests/playback_p2_source_contract.py`,
  `python3 tests/http_transport_config.py`, `python3 tools/idiomas.py`
  (6,372 entries x 29 locales), and `git diff --check`.
- Also passed locally: recovery source contracts 146/147/149, player panel
  contract 131, `bash tests/audioescolha.sh`, and
  `bash -n tools/android.sh tools/android/preflight-c.sh`. The player-info
  source assertions ran, but its compiled budget test stopped at missing
  `SDL2/SDL.h`.
- Additional local blockers: `bash tests/p5_audio_fidelity.sh`,
  `bash tests/p5_audio_route.sh`, and `bash tests/p5_hdr_policy.sh` each stop
  at `kotlinc: command not found`. No result is claimed for those Kotlin
  checks.
- Android-card unit tests and APK compilation have not passed locally. The
  prior command
  `android/gradlew -p tests/android-card -Pandroid.useAndroidX=true testDebugUnitTest`
  stopped before test compilation because local Temurin Java is `27.0.1.1`
  (the bundled Kotlin/Gradle toolchain cannot parse that version), and the
  local Android SDK is not configured. Generated local Gradle metadata was
  removed. The Actions runner uses JDK 17 and provisions Android SDK/NDK.
- `bash tests/player_prefs.sh` could not compile locally because SDL2,
  SDL2_image and SDL2_ttf development packages are absent. The authorized
  Android preflight installs them. `tests/ajustes_secoes.sh` also failed in
  its conditional-platform parsing (duplicate `AJ_BUFFER` / platform-guarded
  row handling); this was not added to CI.
- The prior passing APK remains run `47848102832`; no newer APK exists yet.
  Run `47862345098` passed native C/artwork checks; 16 of 17 Android-card
  tests passed. The one failure was the test's hard-coded `127.0.0.1`
  expectation. In `47863896581`, the corrected Android-card suite passed all
  17 tests, but `:app:compileDebugKotlin` failed because `upstream` was
  declared inside a `runCatching` block and referenced afterward. The
  snapshot is now declared at function scope in commit `eb62420`. Workflow
  `47866037322` passed preflight, APK compilation, Android playback recovery
  unit tests, and artifact upload. Its APK was downloaded and passed ZIP
  integrity checks; it contains both supported ABIs and has SHA-256
  `6a3e864243e8a7ca8b0cbd289bcf741ed8f45f793b7832cedee1a8ec6dc27565`.
- No local or CI result can prove network improvement. Install the same APK
  on the target TV and phone; compare both selector modes using the same
  stream, measuring startup/rebuffering, transfer throughput, range/reuse
  counters, and data consumed on failures. Keep phone mode on Legacy for
  this test. Report outcomes without URL/header contents. Do not merge PR #2.

## 1. Execution summary

### Completed

- Created local branch `recovery/definitive-tv-playback` from primary revision
  `955764652ad71b3ffb4ffe5d6aed4b340ec6070e`.
- Fetched and compared the named Legacy branches using Git history and
  isolated worktrees. Inspected playback implementation differences, existing
  handoff documents, staging scripts, workflows, and relevant Actions history.
- Added TV-only MPEG-TS extractor configuration for HDMV DTS and bounded
  timestamp search, leaving phone extractor defaults unchanged.
- Added bounded, privacy-safe playback failure-stage diagnostics in the
  Android player.
- Changed native subtitle outline defaults to off, including Restore. Added
  migration only when stored preference metadata identifies an untouched
  legacy default; preserved explicit choices and unmarked legacy files.
- Added focused Kotlin and C preference regression tests. Made
  `tests/player_prefs.sh` platform-aware and added it to Android preflight.
- Wrote the investigation and continuation handoff in
  `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md`.

### Confirmed source issues and unresolved causes

- **Confirmed disparity:** primary Legacy's TS extractor lacked the
  HDMV-DTS/timestamp-search settings found in the direct-player hybrid. The
  reported failing streams' container and codecs are unknown, so this is not
  established as the cause of those errors.
- **Confirmed default issue:** native subtitle outlines were enabled by
  default. The default and Restore style were changed to off while protecting
  explicit user preferences.
- **Unresolved:** the exact cause of the owner's stream errors, the TV
  throughput gap, and the difference between phone and TV playback. The
  hybrids differ in Media3 AARs, HTTP transport, connection reuse, DNS,
  protocol negotiation, range handling and load control, but no controlled
  device test isolates a root cause.
- No throughput improvement or physical playback acceptance has been
  demonstrated. Android compilation and JVM tests passed in Actions, not
  locally. No speculative network or buffer tuning was applied.

## 2. Denial and failure audit

This section includes the denials and failures present in the execution
record. Exact original tool responses or commands that were not retained are
identified as such rather than reconstructed.

| Operation | Purpose and outcome | Recorded error or denial | Cause and effect of Allow all / Cloud-to-Actions | Owner action |
|---|---|---|---|---|
| Fetch official `NuvioMedia/NuvioTV` source | Initially denied; later explicitly authorized and successfully fetched read-only at `100632ba5e4240ee6336ac387fb3db362dab6a4e`. | Initial attempt was recorded as denied by a permission gate; exact original message unavailable. The later fetch succeeded. | Initial session/tool permission gate; owner authorization resolved it. Switching to Actions was unnecessary. | No further access action needed for the inspected `dev` revision. |
| First broad combined source edit | Apply a combined implementation change; blocked. Smaller source edits were subsequently applied. Exact patch and response were not retained. | Recorded as blocked “as too broad”; exact tool message unavailable. | Tool/edit restriction, not a code error. Allow all may not change a size/scope rule. Actions would not edit the cloud worktree. | No action needed for the completed smaller edits. |
| Relocate Kotlin tests and change test-module Gradle configuration | Move tests/configuration; denied. Tests remained in `android/app/src/test`. Exact patch and response were not retained. | Recorded as denied; exact denial text unavailable. | Assisted/tool permission according to the execution history. Allow all may help if the edit is permitted under that mode; unverified. Actions does not change this workspace permission. | Authorize a follow-up only if test relocation is still wanted; it is not needed to retain current tests. |
| `bash tests/player_prefs.sh` (initial invocation) | Run subtitle-preference regression test; compilation failed before tests ran. | `cc: error: unrecognized command-line option ‘-framework’` | Linux was given the script's macOS-only OpenGL linker option. Allow all and Actions mode do not fix that mismatch. The script was made platform-aware afterward. | The platform-specific command issue is fixed. |
| `bash tests/player_prefs.sh` (latest invocation) | Re-run the expanded subtitle-preference regression after the platform fix; compilation still failed before tests ran. | `Package sdl2 was not found in the pkg-config search path`; packages `sdl2`, `SDL2_image`, and `SDL2_ttf` were not found; `fatal error: SDL2/SDL.h: No such file or directory` | Missing local SDL development dependencies, not a permission denial or code-test failure. Allow all does not install packages. Actions is suitable because the workflow preflight installs the required SDL packages; this local environment does not. | Install SDL2, SDL2_image, SDL2_ttf and OpenGL development packages for local execution, or rely on the authorized Actions preflight. |
| Recovery workflow run `47847071509`, preflight step `Compile-check updated native UI files (ARM64)` | Run the newly wired C preference regression as part of Android preflight; failed during linking before later checks/build. | `/usr/bin/ld: ... undefined reference to symbol 'exp@@GLIBC_2.29'`; `/lib/x86_64-linux-gnu/libm.so.6: error adding symbols: DSO missing from command line`; `collect2: error: ld returned 1 exit status` | Linux test-runner link command omitted libm. Not an Assisted Permissions, repository, network or Actions limit. Allow all or changing Cloud/Actions would not fix the code; the failure was corrected by adding `-lm`. | No further action beyond pushing the fix and rerunning the authorized workflow. |
| `pkg-config --exists sdl2 SDL2_image SDL2_ttf` | Check Linux native test dependencies; returned status 1. | `pkg-config` existed, but the requested package set was unavailable. | Missing local dependencies. Allow all and Actions mode do not install them in this workspace. | Install the packages if testing locally. |
| Android/Kotlin local validation | `android/gradlew -p tests/android-card -Pandroid.useAndroidX=true testDebugUnitTest` stopped before test compilation. The host has Java 27.0.1.1, no `ANDROID_HOME`/Android SDK and no standalone `kotlinc`; the existing app build previously passed in Actions run `47848102832`. | Gradle/Kotlin reported `IllegalArgumentException: 27.0.1.1`; Android SDK variables are unset and no local SDK exists. | Missing compatible local build environment, not an Assisted Permissions denial. Allow all does not install JDK/SDK. Actions supplies JDK 17 and Android packages; the current transport-specific tests are pending run `47862345098`. | Use the configured workflow, or install JDK 17 plus Android SDK/NDK for local testing. |
| Add Android JVM test task to `.github/workflows/android-debug.yml` | Initially denied; after explicit owner authorization, `:app:testDebugUnitTest` was added after the APK build and before artifact upload. It passed in run `47848102832`. | Initial response: `Permission could not be granted automatically. Do not retry, rephrase, repackage, or bypass this denied effect unless the user asks for it in a later message. ... Assisted approval reason: Adds automatic CI test execution without specific authorization for its trigger and executable.` Later authorized edit succeeded. | Initial Assisted Permissions denial resolved by the owner's later explicit authorization. | No further action; CI test passed. |
| `git commit -m "Recover Android TV playback diagnostics" ...` | Initial application commit attempt was denied. Later, the owner authorized preserving and publishing the recovery work. Commits `e07a641`, `f606c31`, and `b8adba6` were pushed on the recovery branch. | Initial response: `Permission could not be granted automatically. Do not retry, rephrase, repackage, or bypass this effect unless the user asks for it in a later message. ... Assisted approval reason: Committing persistent history lacks specific human authorization.` First doc commit attempt failed because the required co-author trailer was missing; retry with the required trailer succeeded. | Initial Assisted Permissions denial resolved by later explicit authorization. | No further action; commits are persisted. |
| Search for a PR template and open review PR | No template was found; created PR #2 from the recovery branch to primary for owner review. | `Error: rg: .../.github/PULL_REQUEST_TEMPLATE: No such file or directory (os error 2)`; a glob search also found no template. PR creation succeeded: `https://github.com/nerdfxzxl/nuvio-native-legacy/pull/2`. | Missing template was not a permission issue. The authorized repository write succeeded. | Review PR #2; do not merge automatically. |
| First Bash attempt to update PR #2 description (`gh pr edit 2 --repo nerdfxzxl/nuvio-native-legacy --body ...`) | Publish final workflow and APK results in the PR description; this invocation was blocked before `gh` executed. | `Command blocked: contains dangerous shell expansion patterns (e.g., parameter transformation, indirect expansion, or nested command substitution) that could enable arbitrary code execution. Please rewrite the command without these expansion patterns.` | Local Bash-command safety filter, not Assisted Permissions, repository authorization, network, or usage. Allow all would not override the command filter; Actions would not help. Resolved by submitting the same PR body with a quoted heredoc and `--body-file -`, which succeeded. | No further action. |
| `apply_patch` updating the handoff while adding the Linux link fix | Apply the test-runner change and document it; the test script hunk succeeded but the following documentation hunk did not apply. | `Failed while applying Update File: docs/AI_HANDOVER.md: Error: Failed to find expected lines ...`; tool reported earlier hunks had applied and were not rolled back. | Patch context no longer matched the current document. Not a permission denial. The test-script change was preserved; the documentation update was reapplied with current context. Allow all or Actions mode would not resolve stale patch context. | No further action. |
| Two later broad `apply_patch` handoff updates | Refresh status and summary sections; expected text did not match the live documents, so those patch attempts failed and were replaced by smaller targeted edits. | `Failed to apply patch: Error: Failed to find expected lines in .../docs/AI_HANDOVER.md` (including mismatches around the continuation status and APK persistence text). | Patch-context mismatch, not permissions or repository access. Targeted edits succeeded afterward. Allow all or Actions mode would not help. | No further action. |
| `apply_patch` updating both handoffs with the running workflow ID | The `docs/AI_HANDOVER.md` update applied; the following `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md` hunk failed because the expected APK-status sentence did not match the actual file. The second file was re-read and patched separately. | `Failed while applying Update File: docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md: Error: Failed to find expected lines ...` | Stale patch context only; not a permission denial. Allow all/Actions would not fix it. | No action; the exact status is now documented in both files. |
| `bash tests/ajustes_secoes.sh` | Check native setting sections; parser failed on conditional-platform rows, reporting a duplicate `AJ_BUFFER` and missing platform-guarded rows. Exact stderr was not retained. This check is not part of the Android workflow. | Duplicate `AJ_BUFFER` / missing rows after the script's conditional preprocessing. | Test parser limitation, not Assisted Permissions, repository access or Android SDK. Allow all/Actions will not repair the parser. | Fix the parser if this optional check is needed; current append-only/JNI/UI contracts are covered by `tests/http_transport_config.py` and CI C preflight. |
| First GitHub Contents API verification (`gh api repos/.../contents/docs/AI_HANDOVER.md -f ref=recovery/definitive-tv-playback`) | Confirm the final report was visible on the pushed branch; this request returned 404. | `{"message":"Not Found","documentation_url":"https://docs.github.com/rest","status":"404"}` and `gh: Not Found (HTTP 404)`. | The request form did not resolve the file on the selected ref; exact API parameter behavior was not established. Repeating with an explicit URL query string for `ref` succeeded for both handoff files. Not an access denial. Allow all and Actions mode were unnecessary. | No further action; both files are verified at the recovery ref. |
| Recovery APK workflow and artifact | First run `47847071509` failed at C-test linking; after adding `-lm`, retry `47848102832` passed preflight, APK build, JVM tests and artifact upload. APK downloaded and ZIP integrity checked. | First-run error listed above. Retry conclusion: `success`; artifact `Nuvio-2.0.8-android-debug.apk`, SHA-256 `f960805cb2ad63fbf1539007f88a1965dbe744d3455ad672ea9d3bf1cb377590`. | First run was a test-runner linker defect, not permission or spending. Retry worked on standard public Actions runners. | No further build action. Download artifact from run `47848102832`; physical acceptance is still required. |
| Android transport workflow run `47862345098`, step `Check stream-card wrapping and color emoji with Android graphics` | Run regression suite before the APK job. Native ARM64 compile-check, artwork validation and Gradle cache setup passed. All sources compiled and 17 unit tests ran; one transport test failed, so APK job was skipped. | `UpstreamPlaybackHttpTest > serialTransferCounterReportsPayloadAndOnlySanitizedOrigin FAILED`; `java.lang.AssertionError` at `UpstreamPlaybackHttpTest.kt:130`; `17 tests completed, 1 failed`; `:testDebugUnitTest FAILED`. | Brittle test assumption that MockWebServer's host string always starts with `127.0.0.1`; not an Assisted Permissions, repo, network or usage denial. The test now derives host/port from the MockWebServer URL. Allow all/Cloud-to-Actions will not fix the assertion; Actions successfully compiled and ran the test suite. | Commit/push the test fix and retry the authorized Android workflow once; investigate any further actual failures from its logs. |
| Android transport workflow run `47863896581`, step `Build full APK with login configuration` | The corrected preflight passed all 17 Android-card tests, native C compile-check and artwork checks. APK compilation stopped at Kotlin compile; unit-test and upload steps were skipped. | `NvPlayer.kt:2714:17 Unresolved reference 'upstream'`, followed by the same unresolved reference at lines 2719-2724 and 2732; `:app:compileDebugKotlin FAILED`; `BUILD FAILED`. | Kotlin local-variable scope: `upstream` was declared inside the preceding `runCatching` lambda and referenced afterward. Not a permissions, network, dependency or Actions limit. Allow all/Cloud-to-Actions will not fix it. The snapshot is now declared in the enclosing function scope. | Commit/push the scope fix and run the authorized workflow again; inspect the full build/test logs. |
| Initial official-source search `git grep ... refs/remotes/official/dev` | Locate HTTP and load-control configuration; failed because the fetched ref is named `readonly/NuvioTV/dev`. The search was rerun successfully against that ref. | `fatal: unable to resolve revision: refs/remotes/official/dev` | Incorrect local ref name, not network or permission. Allow all and Actions mode are irrelevant. | No action; the correct read-only ref was used for subsequent comparisons. |
| First combined `functions.apply_patch` updating the source contract | Update counter contract, add passive-meter assertions, and tighten the setting regex; only the transport helper hunk applied before the source-contract context mismatch stopped the remaining hunks. | `Failed while applying Update File: tests/playback_p2_source_contract.py: Error: Failed to find expected lines ... Remaining hunks were not attempted.` | Stale patch context after earlier edits. Not a permission failure. Allow all/Actions would not fix the mismatch. | Re-read the current files and applied the remaining changes separately. |
| Initial `python3 tests/playback_p2_source_contract.py` runs | Check P2 and HTTP transfer contracts; initially failed on obsolete text assertions for the extracted counter and strengthened audio gate. Updated assertions then passed. | First: `P2 SOURCE FAIL: HTTP measured payload from Media3 actual transfer events`; next: `P2 SOURCE FAIL: audio stays silent until first stable rendered video frame`. Final run: `P2 SOURCE CONTRACTS: PASS`. | Stale source-contract expectations, not an application regression. Allow all and Actions mode were not relevant. | No action; contract updated for the current implementation and included in preflight. |
| `python3 tests/physical_recovery_146.py && python3 tests/physical_recovery_147.py && python3 tests/physical_recovery_149.py && python3 tests/player_panel_131_contract.py && python3 tests/player_info_142.py` | Run source/native regression contracts. The first four commands passed; the last source checks passed but its compiled test failed before execution. | `fatal error: SDL2/SDL.h: No such file or directory`; Python reported `CalledProcessError` for the `cc ...` command. | Missing local SDL2 development headers, not source-test failure or permission. Allow all does not add packages; Android Actions preflight installs them. | Run in the configured Actions preflight or install SDL2 development packages locally. |
| `bash tests/p5_audio_fidelity.sh` | Check audio fidelity regressions; did not start test compilation. | `tests/p5_audio_fidelity.sh: line 7: kotlinc: command not found` | Missing local Kotlin compiler. Allow all does not install it; Actions has the project toolchain environment. | Run in Actions or install the required Kotlin compiler locally. |
| `bash tests/p5_audio_route.sh` | Check audio route regressions; did not start test compilation. | `tests/p5_audio_route.sh: line 7: kotlinc: command not found` | Missing local Kotlin compiler. Allow all does not install it; Actions has the project toolchain environment. | Run in Actions or install the required Kotlin compiler locally. |
| `bash tests/p5_hdr_policy.sh` | Check HDR policy regressions; did not start test compilation. | `tests/p5_hdr_policy.sh: line 6: kotlinc: command not found` | Missing local Kotlin compiler. Allow all does not install it; Actions has the project toolchain environment. | Run in Actions or install the required Kotlin compiler locally. |
| Physical TV/phone validation | Not run; no physical device test was available in the session. | No hardware result exists. | Hardware/source availability, not a tool failure. Allow all and Actions mode cannot substitute for device tests. | Perform acceptance on the specified TV and a phone using authorized sources. |

The initial denials above were later resolved only where the owner explicitly
authorized the operation: official-source fetch, workflow test wiring, and
recovery commit/push. No denial was bypassed. The first workflow run exposed
and failed on a linker configuration error; the corrected retry succeeded.
The first PR-description edit command was stopped by the Bash safety filter;
the same update was successfully submitted using a quoted heredoc.

## 3. Repository and Actions access

- **Primary Legacy:** `feature/official-stream-selector` at
  `955764652ad71b3ffb4ffe5d6aed4b340ec6070e`. The inspected history was
  deepened by 100 commits and remained shallow beyond that window.
- **Named Legacy comparisons:** fetched and inspected in isolated worktrees:
  - `feature/player-2-upstream-engine` —
    `981627974a6eae0e2a5d2782982539679d8a6846`
  - `experiment/nuviotv-master-hybrid-poc` —
    `fc12ae5f88177acb2c81f16904404380c86b3cbf`
  - `experiment/hybrid-direct-player` —
    `d3cb28d18e53f8523fb423a0a046ff1bb1b4a390`
  - `experiment/legacy-master-nuvio-player` —
    `f7e847f7528e4a2038bdc92bdb00e6fc749f9f8f`
- **Official NuvioTV:** `dev` was fetched read-only at
  `100632ba5e4240ee6336ac387fb3db362dab6a4e`; this resolves the earlier
  access limitation. Existing Legacy documents still contain inconsistent
  historical pins.
- **Git comparisons:** used Git history, `git diff`, `git show`, branch
  inspection and isolated worktrees. No existing branch was merged or
  modified.
- **Actions:** inspected prior run metadata and relevant logs, including the
  reverse-hybrid FileProvider collision and the later build that passed after
  its recorded fix. Reviewed run IDs `47206737605`, `47348942243`,
  `47413126888`, `47529698891`, and `47777819157`. Recovery run
  `47847071509` failed on the missing linker flag; retry
  `47848102832` passed all jobs, including the C and Kotlin regression tests.
  Downloaded the debug APK, verified its ZIP structure, and recorded its hash
  above. This does not establish physical playback acceptance.

The prior task-completion notice said comparison branches and several file
writes were denied. That conflicts with the detailed execution record:
comparison branches were fetched and the files listed below were created or
modified. The earlier official-source fetch and commit denials are
corroborated; the later owner authorization resolved the fetch denial, and
the current source comparison is recorded above.

## 4. Recovery worktree and persistence

The recovery branch contains commits `e07a641` (`docs: add playback recovery
audit handover`), `f606c31` (`Recover Android TV playback diagnostics`),
`b8adba6` (`Fix Linux preference test linking`), and `1f5e397` (record
successful build results), plus transport commits `9aaba46`, `1013fc8`,
`466cf83`, `d86aff3`, `eb62420`, and `c78af0a`; all are pushed to
`recovery/definitive-tv-playback`. The branch was created from baseline
`955764652ad71b3ffb4ffe5d6aed4b340ec6070e`; no other branch was modified or
merged. Open review PR #2 targets `feature/official-stream-selector`; it has
not been merged.

Files changed across recovery commits:

- `.github/workflows/android-debug.yml`
- `android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/PlaybackTransportPolicy.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/UpstreamPlaybackHttp.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/HttpTransferCounter.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/PlaybackFailureDiagnostics.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/TvTsExtractorPolicy.kt`
- `android/app/src/test/java/space/nuvio/nativelegacy/PlaybackRecoveryPolicyTest.kt`
- `tests/android-card/src/test/java/space/nuvio/nativelegacy/PlaybackTransportPolicyTest.kt`
- `tests/android-card/src/test/java/space/nuvio/nativelegacy/UpstreamPlaybackHttpTest.kt`
- `src/ajustes.c`, `src/ajustes.h`, `src/ajustes_ux_tela.inc`,
  `src/ajustes_ux_padrao.inc`, and `src/video_android.c`
- `tests/playback_p2_source_contract.py` and `tests/http_transport_config.py`
- `docs/AI_HANDOVER.md`
- `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md`
- `src/player.c`
- `tests/player_prefs.c`
- `tests/player_prefs.sh`

`docs/*.md` is ignored in this repository; both handoff documents were
force-added to the index. Commit `e07a641` was documentation-only;
`f606c31` contains the recovery implementation and initial documentation;
`b8adba6` adds the Linux link fix and updated audit documentation. All were
pushed to the recovery branch.

The recovery implementation is persisted on the remote recovery branch.
Transport commits `9aaba46`, `1013fc8`, `466cf83`, `d86aff3`, `eb62420`, and
`c78af0a` are also pushed. Open review PR #2 remains unmerged. The current APK
is a 14-day Actions artifact from run `47866037322`; the verified copy was
stored in the session's temporary directory and is not committed to the
repository.

## 5. Tests and build status

**Passed:**

- `bash tests/audioescolha.sh`
- `python3 tests/physical_recovery_146.py`
- `python3 tests/physical_recovery_147.py`
- `python3 tests/physical_recovery_149.py`
- `bash -n tests/player_prefs.sh`
- `git diff --check` and `git diff --cached --check`

The initial `bash tests/player_prefs.sh` failed on the macOS-only
`-framework` option. After making the script platform-aware, it was rerun
locally and could not compile because SDL2 development headers/libraries are
absent. The first Actions run failed because the Linux command omitted `-lm`;
the correction passed on retry. Run `47848102832` passed C/native preflight,
the full debug APK build, `:app:testDebugUnitTest`, and artifact upload. APK
`Nuvio-2.0.8-android-debug.apk` was downloaded and passed `unzip -t`; its
SHA-256 is `f960805cb2ad63fbf1539007f88a1965dbe744d3455ad672ea9d3bf1cb377590`.
Physical TV/phone acceptance is not performed.

The transport APK was built by successful workflow
[`47866037322`](https://github.com/nerdfxzxl/nuvio-native-legacy/actions/runs/47866037322):
native/artwork preflight, full APK compilation, Android playback recovery
unit tests, and upload all passed. Downloaded
`Nuvio-2.0.8-android-debug.apk` is 86,998,613 bytes. `unzip -t` reported no
errors, and the package contains both `arm64-v8a` and `armeabi-v7a`. SHA-256:
`6a3e864243e8a7ca8b0cbd289bcf741ed8f45f793b7832cedee1a8ec6dc27565`.
This is the consolidated A/B build, but physical TV/phone playback and
throughput remain unverified.

Passing source-contract tests and compilation evidence from older Actions
runs do not demonstrate playback reliability or throughput on the owner’s TV.

## 6. Environment and permissions needed for continuation

For code and documentation work, a Cloud worktree is appropriate. Interactive
mode with Allow all may reduce user-controlled Assisted Permissions gates;
neither setting overrides GitHub repository authorization, organization
policy, branch protection, external-source restrictions, missing dependencies,
or physical-device requirements. Plan mode is not needed for implementation.
Use Actions for the Android build only after the relevant changes are
committed/pushed and workflow dispatch is authorized.

The session installation needs repository `contents: write` for branch push
and `actions: write` for workflow dispatch. PR creation requires pull-request
write access. Repository and organization policies still apply. The authorized
branch push and workflow dispatch succeeded. The Actions permissions endpoint
returned HTTP 403 `Resource not accessible by integration`, but this did not
prevent the actual authorized dispatch.

The existing Android workflow installs JDK 17, Android SDK platform 35,
NDK `27.2.12479018`, build-tools `35.0.0`, and CMake `3.22.1`. It requires
repository secrets named `NUVIO_SUPABASE_URL`, `NUVIO_SUPABASE_ANON_KEY`, and
`TV_LOGIN_WEB_BASE_URL`; values are not included here. Other integration
secrets are optional per the workflow. The debug signing secret is optional.
Local Linux execution of the preference test additionally requires SDL2,
SDL2_image, SDL2_ttf and OpenGL development packages.

Public upstream source access was initially permission-blocked, then fetched
after the owner's explicit authorization. Hardware acceptance still requires
the owner’s TV, phone and authorized test streams. The review PR is
https://github.com/nerdfxzxl/nuvio-native-legacy/pull/2; do not merge without
owner review and physical acceptance.

## 7. Continuation plan

1. Review PR #2 on `recovery/definitive-tv-playback`; do not merge automatically.
2. Download the current A/B APK and verify its SHA-256 against the value
   recorded above. The artifact from run `47866037322` is retained for 14 days.
   Do not enable paid features or change billing.
3. Conduct physical TV and phone comparisons on identical authorized sources.
   Record sanitized failure stage, first-frame timing, active transfer rate,
   forward buffer, rebuffering, renderer/codec, ARC/HDR and subtitle behavior.
   Never retain or publish signed URLs, credentials or headers.
4. Keep throughput cause and physical acceptance unresolved until device
   measurements support conclusions. Do not present build success as
   playback acceptance.
