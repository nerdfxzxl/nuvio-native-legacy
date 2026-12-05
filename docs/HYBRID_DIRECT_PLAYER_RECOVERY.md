# Hybrid direct player recovery

Baseline: successful hybrid #6 (fc12ae5f88177acb2c81f16904404380c86b3cbf). User reports Legacy internal playback now starts formerly failing streams on TV, but throughput remains poor. Official player via old hybrid handoff stalls on Starting Stream and requests separate login/profile.

This branch keeps the exact native APK 158 and upstream player sources/AARs. It replaces the gated home/onboarding navigation with a single private player destination using Hilt and raw SavedStateHandle URL. Back, error exit and completion return to Legacy. An initial 60 foreground-second watchdog releases and returns to Legacy with visible feedback. HUD availability and active state default true, saved explicit choices remain honored. D-pad gestures and existing verification/cache remain.

Source findings: Legacy external-player JNI only supplies URL/title/package; C explicitly routes header-bearing streams internally, so no claim of complete HTTP header/metadata/resume handoff. Legacy uses TvBaselineHttp and conditional parallel range reads with memory-budgeted chunks; official uses OkHttp-based PlayerPlaybackNetworking and upstream buffering. These are source differences, not proof of the TV throughput root cause. Compare TV logs on the same legal test URL, network, profile and engine; measure actual network bytes separately from cached bytes. Direct player logs only URL preservation and header count, not credentials or URL.

Remaining: physical TV/phone acceptance; native-side structured request and progress return; true player selection/settings and account/profile identity ownership; throughput measurements and fixes; UI redesign after playback acceptance. No change to the baseline branch.
