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
  `-lm` was missing. Added `-lm`; the correction and this status update are
  pending commit/push and workflow retry.
- `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md` records the verified official
  comparison. Recovery code, CI wiring, and both handoffs are on the recovery
  branch at `f606c31`; the follow-up Linux linker correction is not yet pushed.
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
  Run `47847071509` did not reach the APK build or JVM tests. There is still no
  APK, artifact hash, or physical acceptance result.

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
- No throughput improvement, physical playback acceptance, successful local
  Android compilation, or recovery APK has been demonstrated. No speculative
  network or buffer tuning was applied.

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
| Android/Kotlin local validation | Check for SDK/tooling and perform local Android compilation/JVM tests; not performed. `kotlinc`, `gradle` and `ANDROID_HOME` checks showed no available installation/configuration. | No Android SDK/NDK, Gradle cache or Android dependency cache was available. | Missing environment setup, not an Assisted Permissions denial. Allow all does not install these. Actions can provide SDK setup if a workflow can be run. | Use the configured Android workflow or install JDK 17, Android SDK/NDK and Gradle dependencies locally. |
| Add Android JVM test task to `.github/workflows/android-debug.yml` | Initially denied; after explicit owner authorization, `:app:testDebugUnitTest` was added after the APK build and before artifact upload. | Initial response: `Permission could not be granted automatically. Do not retry, rephrase, repackage, or bypass this denied effect unless the user asks for it in a later message. ... Assisted approval reason: Adds automatic CI test execution without specific authorization for its trigger and executable.` Later authorized edit succeeded. | Initial Assisted Permissions denial resolved by the owner's later explicit authorization. | No further action for the workflow edit; test execution remains pending CI. |
| `git commit -m "Recover Android TV playback diagnostics" ...` | Initial application commit attempt was denied. A later owner request explicitly authorized preserving/committing/pushing all staged recovery changes. Separately, `e07a641` was committed and pushed with only `docs/AI_HANDOVER.md`. | Initial response: `Permission could not be granted automatically. Do not retry, rephrase, repackage, or bypass this effect unless the user asks for it in a later message. ... Assisted approval reason: Committing persistent history lacks specific human authorization.` First doc commit attempt failed because the required co-author trailer was missing; retry with the required trailer succeeded. | Initial Assisted Permissions denial resolved by later explicit authorization. | Commit and push the staged recovery implementation on the recovery branch; do not alter other branches. |
| Search for a PR template | Check for a template before opening a PR; no PR was opened. | `Error: rg: .../.github/PULL_REQUEST_TEMPLATE: No such file or directory (os error 2)`; the glob search found no matching template. | The directory did not exist; no template was found. Not a permission issue. | Recheck templates if a PR is later requested. |
| Recovery APK workflow and artifact | Dispatched on `f606c31` as run `47847071509`; preflight failed before the APK job began. The Linux link omission is fixed locally and retry remains pending. | Full relevant error is listed above. | Actions execution succeeded, then a code/test-runner failure occurred. Not a permission denial or spending limit. | Push the `-lm` correction and dispatch once more; capture test/build/artifact results. |
| Physical TV/phone validation | Not run; no physical device test was available in the session. | No hardware result exists. | Hardware/source availability, not a tool failure. Allow all and Actions mode cannot substitute for device tests. | Perform acceptance on the specified TV and a phone using authorized sources. |

The initial denials above were later resolved only where the owner explicitly
authorized the operation: official-source fetch, workflow test wiring, and
recovery commit/push. No denial was bypassed. The authorized workflow run
started successfully; its first failure was a linker configuration error.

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
  `47413126888`, `47529698891`, and `47777819157`. They establish build or
  packaging outcomes only. No artifact was downloaded for this recovery task.

The prior task-completion notice said comparison branches and several file
writes were denied. That conflicts with the detailed execution record:
comparison branches were fetched and the files listed below were created or
modified. The earlier official-source fetch and commit denials are
corroborated; the later owner authorization resolved the fetch denial, and
the current source comparison is recorded above.

## 4. Recovery worktree and persistence

The recovery branch contains documentation commit `e07a641` (`docs: add
playback recovery audit handover`) and implementation commit `f606c31`
(`Recover Android TV playback diagnostics`), both pushed to
`recovery/definitive-tv-playback`. The current `-lm` test-runner fix and
workflow status update are not yet committed. The branch was created from
baseline `955764652ad71b3ffb4ffe5d6aed4b340ec6070e`; no other branch was
modified or merged.

Files included in implementation commit `f606c31`:

- `.github/workflows/android-debug.yml`
- `android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/PlaybackFailureDiagnostics.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/TvTsExtractorPolicy.kt`
- `android/app/src/test/java/space/nuvio/nativelegacy/PlaybackRecoveryPolicyTest.kt`
- `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md`
- `src/player.c`
- `tests/player_prefs.c`
- `tests/player_prefs.sh`

`docs/*.md` is ignored in this repository; both handoff documents were
force-added to the index. The first handover commit was intentionally
documentation-only. The owner later explicitly authorized and the session
successfully pushed the separate recovery implementation commit.

The recovery implementation is persisted on the remote recovery branch. Only
the current Linux link fix and updated run-status documentation remain local
until the follow-up commit is pushed.

## 5. Tests and build status

**Passed:**

- `bash tests/audioescolha.sh`
- `python3 tests/physical_recovery_146.py`
- `python3 tests/physical_recovery_147.py`
- `python3 tests/physical_recovery_149.py`
- `bash -n tests/player_prefs.sh`
- `git diff --check` and `git diff --cached --check`

The initial `bash tests/player_prefs.sh` failed on the macOS-only
`-framework` option. After making the script platform-aware, it was rerun and
failed before compilation because local SDL2 development headers/libraries are
absent. Workflow run `47847071509` installed SDL but failed at link because
the Linux command omitted `-lm`; that fix is now applied locally. New
Kotlin/JVM tests have not run. Android compilation and APK creation have not
been performed. No recovery CI artifact, hash, or physical acceptance result
exists.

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
the owner’s TV, phone and authorized test streams.

## 7. Continuation plan

1. Commit and push the Linux `-lm` correction and updated handoff to
   `recovery/definitive-tv-playback`. Do not modify or merge another branch.
2. Dispatch `.github/workflows/android-debug.yml` once more. The repo is public and
   the workflow uses standard `ubuntu-24.04`; public-repository standard
   hosted-runner usage is free. Do not enable paid features or change billing.
3. Record the run result, APK artifact and SHA-256 in
   `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md`. If CI fails, inspect the complete
   relevant logs and correct the underlying issue before retrying.
4. Confirm the new JVM tests in CI and updated C preference test in preflight.
   Local SDK/NDK and SDL dependencies are not installed.
5. Conduct physical TV and phone comparisons on identical authorized sources.
   Record sanitized failure stage, first-frame timing, active transfer rate,
   forward buffer, rebuffering, renderer/codec, ARC/HDR and subtitle behavior.
   Never retain or publish signed URLs, credentials or headers.
6. Keep throughput cause and physical acceptance unresolved until device
   measurements support conclusions. Do not present build success as
   playback acceptance.
