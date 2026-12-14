# Dynamite EZ Android 1.1.0-alpha.3 · Frame rate

Choose **Single Play → More → Frame rate**. Auto chooses the highest evenly paced rate available up to 120 fps. The other limits are 60, 90 and 120 fps. The choice is saved across launches, applies immediately and is shared by normal, Practice and Custom play. The menu shows the requested target. Display modes, power management and actual game load determine the delivered frame rate.

## At the same 60 fps

On **Rainbow Socialism, NORMAL 0, AUTO** the EZ process used **10.5% less CPU time per second** than the supplied QQ ARM64 build 81, a difference of 5.51 percentage points of one virtual core. This is the result of two paired runs on a PC emulator. The four-core virtual device, ARM64 translation and host scheduling differ from a real Android phone. With one chart and two runs per build, the size of the difference is uncertain.

| App in run order | CPU window (s) | CPU, one core | FPS | p95 interval (ms) | Gaps over 25 ms |
|---|---:|---:|---:|---:|---:|
| QQ ARM64 · first pair | 90.44 | 51.58% | 59.97 | 20.03 | 6 / 5421 |
| EZ · first pair | 90.42 | 46.36% | 60.00 | 20.05 | 2 / 5421 |
| EZ · second pair | 90.43 | 48.09% | 59.99 | 19.88 | 5 / 5422 |
| QQ ARM64 · second pair | 90.47 | 53.90% | 59.92 | 20.14 | 13 / 5420 |
| **QQ ARM64 combined** | 180.91 | 52.74% | 59.95 | 20.09 | 19 / 10841 |
| **EZ combined** | 180.85 | 47.23% | 59.99 | 19.95 | 7 / 10843 |

- Both APKs ran offline in the same Android 15 x86-64 emulator on four virtual cores with ARM64 translation, host GPU rendering on an RTX 4070 and audio output muted. The virtual display offered 120 Hz. The original delivered 60 fps by default. EZ used the new 60 fps setting. Both Unity surfaces measured 1600 × 900. EZ had 48 extra display pixels for the Android status bar outside the game view.
- Each run used the same one-song library and the same opening section with 1.00× playback, normal Single Play and AUTO. This difficulty has 2,213 note events. We sampled three consecutive windows of roughly 30 seconds per run, then reversed the order of the two apps in the second pair. The samples exclude loading and results. The screenshots at the end of all four samples showed 2,062 Perfect and a score of 931,766. These were partial chart runs.
- CPU is the change in app user and system CPU time divided by elapsed Android uptime, multiplied by 100. A result of 100% means one virtual core. This excludes the Windows emulator process, Android system services in other processes and GPU time. Combined results divide the totals for the relevant runs. There is no estimate of power savings or physical phone utilization.
- FPS is the number of frame intervals divided by their total duration. We used the Unity SurfaceView presentation timestamps from SurfaceFlinger. Each interval connects successive distinct timestamps within a single sample. A repeated picture can still count as a presentation. CPU windows include the small margins before and after the first and last presentation.

## Frame-rate control checks

The 60 fps selection survived restarting the app. Choosing 90 on this 120 Hz-only display showed a 60 fps fallback. Explicitly selecting 120 delivered **118.75 fps** over a separate 15.17 s sample on the same chart. The selector tests passed 26 rate combinations and three mode choices. The renderer tests compared 22,032 decisions with the supplied player and found no mismatches. [Earlier tests](TESTING-alpha2.md) include 60, 90 and 120 Hz emulator displays, Practice, Custom and a longer full-chart run on alpha.2.

The matched CPU and 120 fps samples used the alpha.3 benchmark build listed below. Afterwards, a PC cold start exposed an empty `explode_config.json` file. With that file present, the game failed to initialize ExplodeConfig and the library appeared empty even after a successful ZIP import. The final APK sets only a zero-byte regular file aside before starting Unity. Replaying the failure regenerated the same 335-byte defaults and left the song index unchanged. Tests also cover a missing file, a directory, repeated recovery and nonempty files. The only non-signature APK change after benchmarking was the startup guard in classes2.dex.

The EZ APK uses the previous signing certificate and application ID. Apart from signatures, the only APK entries changed since alpha.2 are the Android manifest and EZ's classes2.dex. The renderer, audio engine, chart timing and judgment code did not change with this control.

- Delivered EZ alpha.3 APK SHA-256 `85773677458cd31037de818af1b0d323de8463333880e91ba747ac4d04a8d5df`
- EZ alpha.3 benchmark APK SHA-256 `9491d3afcc507ca7d83bce69c82f07e628c15c6c466870dc99706e94369fddbd`
- Original QQ build 81 APK SHA-256 `b0d07c70898860326f233108baea4aee31d2c2b5a4636f3ec19f0aa567511aa2`

## Rechecking locally

From the extracted source directory, run the following commands with Python 3, JDK 17 and the Android SDK tools available. The renderer test also uses the Python package `unicorn`. The last command needs a connected, authorized device playing a chart and access to SurfaceFlinger latency data.

```text
python android/tests/verify_measurements.py
javac --release 8 -d check android/java/FrameTarget.java android/tests/FrameTargetTest.java
java -cp check org.dynamiteez.android.FrameTargetTest
javac --release 8 -d check android/java/StartupConfig.java android/tests/StartupConfigTest.java
java -cp check org.dynamiteez.android.StartupConfigTest
python android/tests/test_renderer.py INPUT.apk Dynamite-EZ-Android-arm64.apk
python android/tests/frames.py DEVICE_SERIAL run.csv --seconds 60
```

The 60 fps paired runs and the separate 120 fps check are in `android/tests/alpha3`. Each summary row records the CPU time and elapsed window used in the calculation. The CSV files with timestamps allow recalculation of all frame statistics. Earlier measurements remain in `android/tests/alpha2` and `android/tests/measurements`.

Before general release, test an ARM64 phone with a 120 Hz display in regular and battery-saving modes. Check multi-touch, audio sync at 0.5×, 1× and 2×, and sustained play after warm-up. The minimum Android version in the manifest is 8.0. Real support on older hardware remains unverified. The previous ARM64 player had an illegal instruction on the Android 11 emulator's translator.
