# Android TV playback recovery: execution and permission audit

This report records the available execution history for the Android TV
playback recovery task. It is an audit of work and access, not a claim of
physical playback acceptance. Credentials, tokens, private URLs, signed stream
URLs, and secret values are intentionally omitted.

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
| Fetch official `NuvioMedia/NuvioTV` source | Read-only comparison against its `dev` branch; source was not obtained. The exact fetch command and full response were not retained. | Recorded as denied by a permission gate; exact message unavailable. | Session/tool permission gate. Allow all might clear a user-controlled approval, but this was not verified. Switching to Actions is not known to grant source access. | Authorize the read or provide an authorized read-only checkout. Do not infer upstream contents. |
| First broad combined source edit | Apply a combined implementation change; blocked. Smaller source edits were subsequently applied. Exact patch and response were not retained. | Recorded as blocked “as too broad”; exact tool message unavailable. | Tool/edit restriction, not a code error. Allow all may not change a size/scope rule. Actions would not edit the cloud worktree. | No action needed for the completed smaller edits. |
| Relocate Kotlin tests and change test-module Gradle configuration | Move tests/configuration; denied. Tests remained in `android/app/src/test`. Exact patch and response were not retained. | Recorded as denied; exact denial text unavailable. | Assisted/tool permission according to the execution history. Allow all may help if the edit is permitted under that mode; unverified. Actions does not change this workspace permission. | Authorize a follow-up only if test relocation is still wanted; it is not needed to retain current tests. |
| `bash tests/player_prefs.sh` (initial invocation) | Run subtitle-preference regression test; compilation failed before tests ran. | `cc: error: unrecognized command-line option ‘-framework’` | Linux was given the script's macOS-only OpenGL linker option. Allow all and Actions mode do not fix that mismatch. The script was later made platform-aware but not rerun. | Install SDL2, SDL2_image, SDL2_ttf and OpenGL development dependencies, then run it. |
| `pkg-config --exists sdl2 SDL2_image SDL2_ttf` | Check Linux native test dependencies; returned status 1. | `pkg-config` existed, but the requested package set was unavailable. | Missing local dependencies. Allow all and Actions mode do not install them in this workspace. | Install the packages if testing locally. |
| Android/Kotlin local validation | Check for SDK/tooling and perform local Android compilation/JVM tests; not performed. `kotlinc`, `gradle` and `ANDROID_HOME` checks showed no available installation/configuration. | No Android SDK/NDK, Gradle cache or Android dependency cache was available. | Missing environment setup, not an Assisted Permissions denial. Allow all does not install these. Actions can provide SDK setup if a workflow can be run. | Use the configured Android workflow or install JDK 17, Android SDK/NDK and Gradle dependencies locally. |
| Add Android JVM test task to `.github/workflows/android-debug.yml` | Make CI run the new Kotlin unit tests; denied and not included in staged changes. | `Permission could not be granted automatically. Do not retry, rephrase, repackage, or bypass this denied effect unless the user asks for it in a later message. ... Assisted approval reason: Adds automatic CI test execution without specific authorization for its trigger and executable.` | Explicit Assisted Permissions denial. Allow all might permit a later authorized edit, but this denial was not retried. Switching to Actions does not authorize workflow edits. | Request explicit authorization before changing the workflow to run the JVM task. |
| `git commit -m "Recover Android TV playback diagnostics" ...` | Persist staged recovery changes; denied. | `Permission could not be granted automatically. Do not retry, rephrase, repackage, or bypass this effect unless the user asks for it in a later message. ... Assisted approval reason: Committing persistent history lacks specific human authorization.` | Explicit Assisted Permissions denial at that time. The later request to publish this handover authorizes the documentation publication request; it does not automatically authorize committing the separate staged application changes. Switching to Actions does not commit this cloud worktree. | Commit only the handover document for this publication. Keep the separately staged recovery changes untouched unless separately authorized. |
| Search for a PR template | Check for a template before opening a PR; no PR was opened. | `Error: rg: .../.github/PULL_REQUEST_TEMPLATE: No such file or directory (os error 2)`; the glob search found no matching template. | The directory did not exist; no template was found. Not a permission issue. | Recheck templates if a PR is later requested. |
| Recovery APK workflow and artifact | Not run, not failed. Commit denial prevented push/dispatch at that time; local Android tooling was unavailable. | No recovery workflow run or artifact exists. | Permission and environment blockers. Allow all may help with session-gated Git actions, but does not guarantee Actions access or build an APK by itself. | After the owner authorizes/publishes the recovery code, dispatch the workflow and record the result. |
| Physical TV/phone validation | Not run; no physical device test was available in the session. | No hardware result exists. | Hardware/source availability, not a tool failure. Allow all and Actions mode cannot substitute for device tests. | Perform acceptance on the specified TV and a phone using authorized sources. |

No denied commit, workflow edit, or official-source fetch was retried in that
execution. The later user request to publish this document is a new,
explicitly scoped request to publish documentation; it does not authorize
publishing or committing the separate application changes.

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
- **Official NuvioTV:** source was not accessed. Existing Legacy documents
  contain inconsistent upstream pins; current `dev` was not independently
  verified.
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
modified. The official-source fetch and the earlier commit denial are
corroborated. The intermediate edit denials are listed with the retained
detail limits in section 2.

## 4. Recovery worktree and persistence

At the end of recovery work, branch `recovery/definitive-tv-playback` pointed
to baseline `955764652ad71b3ffb4ffe5d6aed4b340ec6070e` and tracked
`origin/feature/official-stream-selector`. The recovery implementation was
staged and uncommitted. No recovery commit, remote recovery branch, PR, or
recovery Actions run existed.

Staged files from that earlier task:

- `.github/workflows/android-debug.yml`
- `android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/PlaybackFailureDiagnostics.kt`
- `android/app/src/main/java/space/nuvio/nativelegacy/TvTsExtractorPolicy.kt`
- `android/app/src/test/java/space/nuvio/nativelegacy/PlaybackRecoveryPolicyTest.kt`
- `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md`
- `src/player.c`
- `tests/player_prefs.c`
- `tests/player_prefs.sh`

`docs/*.md` is ignored in this repository; the previous handoff was force-added
to the index. The current request is documentation-only. The commit for this
handover must include only `docs/AI_HANDOVER.md`; it must not include,
unstage, reset or otherwise alter the separately staged application changes.

The recovery work exists only in the current cloud worktree/session unless
someone has separately preserved it. If that environment is discarded, the
uncommitted staged changes may be lost. Preserve the active workspace before
ending the session; do not reset or discard the index.

## 5. Tests and build status

**Passed:**

- `bash tests/audioescolha.sh`
- `python3 tests/physical_recovery_146.py`
- `python3 tests/physical_recovery_147.py`
- `python3 tests/physical_recovery_149.py`
- `bash -n tests/player_prefs.sh`
- `git diff --check` and `git diff --cached --check`

The initial `bash tests/player_prefs.sh` failed on the macOS-only
`-framework` option. The script was then made platform-aware, but the updated
test was not rerun because the SDL development packages were absent. New
Kotlin/JVM tests were added but not run. Android compilation and APK creation
were not performed. No recovery CI artifact, hash, or physical acceptance
result exists.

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
write access. Repository and organization policies still apply. The session
reported an authenticated GitHub CLI identity, but no push was attempted and
that does not prove installation write access.

The existing Android workflow installs JDK 17, Android SDK platform 35,
NDK `27.2.12479018`, build-tools `35.0.0`, and CMake `3.22.1`. It requires
repository secrets named `NUVIO_SUPABASE_URL`, `NUVIO_SUPABASE_ANON_KEY`, and
`TV_LOGIN_WEB_BASE_URL`; values are not included here. Other integration
secrets are optional per the workflow. The debug signing secret is optional.
Local Linux execution of the preference test additionally requires SDL2,
SDL2_image, SDL2_ttf and OpenGL development packages.

Public upstream source access was permission-blocked in the previous session.
An owner-provided authorized checkout or explicit access is required before
claiming parity with official NuvioTV. Hardware acceptance requires the owner’s
TV, phone and authorized test streams.

## 7. Continuation plan

1. Publish this document on `recovery/definitive-tv-playback` as a
   documentation-only commit. Include only `docs/AI_HANDOVER.md`; preserve all
   other staged changes.
2. Resume the recovery task from the staged state if the worktree survives.
   Do not repeat the completed Legacy/hybrid comparison. Obtain explicit
   permission before committing/pushing the application changes or editing CI
   to run the Kotlin tests.
3. If authorized, push the recovery branch and dispatch the existing Android
   workflow once. Record the run result, APK artifact and hash in
   `docs/DEFINITIVE_TV_PLAYBACK_RECOVERY.md`.
4. Run the new JVM tests when Android dependencies are available and run the
   updated C preference test with SDL development packages installed.
5. Obtain authorized official-source access before completing the upstream
   comparison. Do not infer contents from inconsistent historical pins.
6. Conduct physical TV and phone comparisons on identical authorized sources.
   Record sanitized failure stage, first-frame timing, active transfer rate,
   forward buffer, rebuffering, renderer/codec, ARC/HDR and subtitle behavior.
   Never retain or publish signed URLs, credentials or request headers.
7. Keep throughput cause and physical acceptance unresolved until device
   measurements support conclusions. Do not present build success as
   playback acceptance.
