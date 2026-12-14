# Dynamite EZ Android 1.1.0-alpha.2 · Performance check

This is a private ARM64 test APK. It requests up to 120 fps on compatible displays at the active resolution. A 120 Hz display provides about 8.33 ms per frame. [Android controls the actual refresh rate](https://developer.android.com/media/optimize/performance/frame-rate). Frame timing varies with device load, power settings and temperature.

## What was measured

All new device measurements used the Android 15 x86-64 emulator with ARM64 translation, host graphics on an RTX 4070, a 1600 × 900 landscape surface, muted output and the same offline library of 1,510 songs. EZ did not change resolution or remove effects. The 60 Hz fallback check had a slightly smaller game viewport due to Android letterboxing. Both 120 Hz comparison runs had matching viewports. These numbers describe virtual devices. They do not establish touch latency, audio sync, battery life or sustained performance on a phone.

The dense benchmark was **Rainbow Socialism, NORMAL 0**. It has 2,213 note events, more than its GIGA 15 chart. Normal and Custom were tested at 1.00× on AUTO. Practice was timed separately on AUTO after dragging the preview. Each row below uses unique presentation timestamps reported by Android's SurfaceFlinger for the Unity game surface. A presented frame can contain the same artwork as the previous one. The numbers measure delivery to the compositor.

## High refresh and fallback results

| Screen | Scenario | Seconds | FPS | p95 frame time | Gaps over 25 ms |
|---|---|---:|---:|---:|---:|
| 120 Hz | alpha.1 normal AUTO | 30.02 | 60.00 | 18.52 ms | 0 / 1801 |
| 120 Hz | alpha.2 normal AUTO | 30.18 | 119.70 | 10.81 ms | 0 / 3612 |
| 120 Hz | alpha.2 Custom AUTO | 103.34 | 119.84 | 10.78 ms | 0 / 12384 |
| 120 Hz | alpha.2 Practice AUTO | 30.08 | 119.96 | 11.06 ms | 0 / 3609 |
| 120 Hz | alpha.2 Helios TERA 18, no touch input | 30.09 | 119.90 | 10.66 ms | 1 / 3608 |
| 90 Hz | alpha.2 normal AUTO | 30.04 | 89.99 | 13.34 ms | 0 / 2703 |
| 60 Hz | alpha.2 normal AUTO | 30.02 | 60.00 | 18.78 ms | 0 / 1801 |

These runs used four virtual cores. For the 120 Hz control the alpha.1 version code alone was raised so it could install over the candidate. All game and overlay payloads matched alpha.1, with changes limited to the manifest and signature files. This control is marked `alpha.1*` in the CSV. On this display Android delivered 60 Hz to the control and 120 Hz to alpha.2. The normal-play process used 46.49% and 79.53% of one virtual core respectively, equivalent to about 7.75 and 6.64 ms of CPU time per delivered frame. These are single samples. Higher sustained refresh can increase power consumption.

The entire 110.58 s Custom chart ran from start to finish. The timing window above excludes loading and the result transition. AUTO returned **1,000,000, 2,213 Perfect, 0 Good, 0 Miss, max combo 2,213**. Both the normal score file and song index had the same SHA-256 before and after the run. This checks that AUTO path. It cannot validate human input or every save path.

During fast Practice scrubs the high-refresh emulator delivered 106.48 fps across a 7.88 s observation window that also included brief pauses. The preview then settled to 15 fps while idle. Backgrounding during playback paused the chart at 41.57 s. After reopening and tapping Resume, Unity restored 120 fps and delivered 119.79 fps over another 8.5 s.

## Library and preview work

The paired 60 Hz library trials used two virtual cores. The first alpha.2 measurement used the same native renderer and frame-rate controls as the delivered APK, before the last Java change to keep only the latest pending preview request. The CSV marks those runs as **alpha.2-rc**. For the same repeated cover-grid swipes, process CPU time fell from 99.31% to 37.67% of one virtual core. Under an opaque Browse panel it fell from 51.32% to 27.20%. During a stationary Practice pause it fell from 37.03% to 24.41%. The Android controls remain independent while Unity idles at 15 fps. Large gaps on the Android UI layer include intentional pauses between gestures.

The original rapid seek trial on the alpha.2 candidate dropped to 31.26 fps with a 337 ms maximum gap. EZ now replaces pending seek requests with the latest absolute position. A repeat on the signed build measured 55.19 fps, with a 72 ms maximum gap. The playhead landed at 6.19 s and resumed there. This stress case can still stutter. Sorting 1,510 entries also still hitches. Six rapid order taps produced a worst gap of about 182 ms in the candidate.

Results varied with host load. In the 60 Hz candidate tests, the three Custom windows combined averaged 59.93 fps and used 53.87% of a virtual core. The earlier release averaged 59.95 fps and used 45.15%. Other CPU samples varied in both directions. These trials support lower overhead in Browse and pauses, with no general gameplay CPU saving established.

## Build and behavior checks

- Android and Unity both requested 120 fps on the 120 Hz display. The display service confirmed the switch. The app leaves Android settings alone and only requests matching-resolution modes. A Java test covers 13 combinations, including 59.94 Hz, 90 Hz, 119.88 Hz and fixed 144 Hz.
- The renderer change is limited to 233 changed bytes in seven small spans of the pinned ARM64 player. It reuses per-frame lane travel calculations and avoids redundant visibility work. An ARM64 instruction test compared the original and optimized paths for 22,032 synthetic combinations covering timing boundaries, lane directions, hold states, manual play and AUTO. All decisions matched across nine terminal paths.
- The signed APK SHA-256 is `586bf0b35a8fda733556f70f32eda5f604f9027cd5370f3fafb12f822af28b19`. The installed package hash matched it on the emulator. The Android package retains the alpha.1 app ID and signing certificate. It installed over the earlier test build without uninstalling. The APK signer and 16 KB ZIP alignment checks passed. The app requests INTERNET for downloads. No private signing key or test controller is packaged.
- The source bundle includes the builder, device timing CSVs and tests. Rebuilding from this bundle with the same input, tools and key reproduced the APK entry payloads. ZIP timestamps and signing envelopes may differ between builds.
- The game APK supplied through QQ is required to rebuild. It uses Unity 6000.3.2f1. Its original author and optimization history are unverified. The ARMv7 alternative and ARM64 player previously ran under different emulator configurations. Their historical results cannot isolate architecture as a cause.

## Rechecking locally

From the extracted source directory, run the following commands with Python 3, JDK 17 and the Android SDK tools available. The renderer test also uses the Python package `unicorn`. The last command needs a connected, authorized device playing a chart and access to SurfaceFlinger latency data.

```text
python android/tests/verify_measurements.py
javac --release 8 -d check android/java/FrameTarget.java android/tests/FrameTargetTest.java
java -cp check org.dynamiteez.android.FrameTargetTest
python android/tests/test_renderer.py INPUT.apk Dynamite-EZ-Android-arm64.apk
python android/tests/frames.py DEVICE_SERIAL run.csv --seconds 60
```

The source folder `android/tests/measurements` contains historical comparisons. `android/tests/alpha2` contains the new runs and process CPU samples. CPU percentages use app user and system CPU time divided by the measurement window. They exclude the emulator host and GPU. The elapsed presentation samples start at the first new timestamp and end at the last, which makes them slightly shorter than the CPU window.

Before general release, test an ARM64 phone with a 120 Hz display in regular and battery-saving modes. Check multi-touch, audio sync at 0.5×, 1× and 2×, and sustained play after warm-up. The minimum Android version in the manifest is 8.0. Real support on older hardware remains unverified. The previous ARM64 player had an illegal instruction on the Android 11 emulator's translator.
