# Android 1.1.0-alpha.6 verification

Tested the ARM64 build in two isolated Android 15 emulators with ARM translation and muted host audio. The final APK installed over an existing test library with the same signing certificate as alpha.5. The native libraries, player data, bundled catalog, and original game code match alpha.5. The changes are in the manifest and Android overlay.

## Import and migration checks

- Built a local ZIP64 test archive with the repository folder layout from all 6,666 pinned assets. Verified each file's SHA-256 and size. The archive contained only the chart assets and was 8,410,363,014 bytes. Android Files and **Full repository ZIP** installed 1,510 songs and 2,136 charts from a blank library. Repeating the import found all 1,510 already present. A final clean import on the packaged APK and the independent host importer produced the same 568,511-byte index with SHA-256 `e2d5061aaff884d515eb9222157e02a1d56fde857748c545b952fbf451b1da35`.
- The offline Store marked the installed songs on the visible page, including the original GIGA 2041 level. Adding a loose copy of Rainbow Socialism and rescanning reported one existing song with no extra row or changed index bytes.
- In a separate three-song test index, Scan & Fix restored Rainbow Socialism NORMAL 0 and GIGA 15 from two −1 values. The result matched the original index byte for byte. An early build reported a read failure on an additional loose copy during the first scan. A repeat scan succeeded. The final build verifies matching local files before decoding duplicates.
- Tested mixed flat, wrapped, split-folder, explicit chart-list and numeric dictionary layouts and three nested ZIPs. Eight complete songs imported. A missing soundtrack stayed separate from the adjacent song. Enabling placeholders added exactly the two incomplete songs and still rejected a zero-width note. A corrupt inner ZIP and a 101-song ordinary ZIP left the library unchanged. A subsequent valid ZIP worked.
- Saved two songs through Android Files. The archive passed CRC checks, omitted notes by default and preserved aliased previews. Reimporting found both songs already installed.
- Imported TRICKL4SH 220 GIGA 15 alongside the full library and pressed Home during the post-write refresh. The same app process returned to Browse and completed the update. Practice loaded 1,497 events. Backgrounding immediately during Resume returned to the pause controls. Resuming and pausing again advanced from 5.00 to 7.45 seconds. Three interrupted seeks on Helios also recovered.

The source archive was rebuilt in a separate directory. All 41 ZIP entries in the two APKs matched byte for byte. Build timestamps differ, so use the checksum supplied with the tested APK.

## Repeatable checks

From the source root, set JAVA_HOME to JDK 17, ANDROID_HOME to the SDK with Android 35, and JSON_JAR to an org.json runtime JAR. Run the following command.

```powershell
python android/tests/import_tests.py
```

The host tests cover input validation, partial indexes, archive rollback, a repeated scan with 100 existing songs and one new song, ambiguous levels, BOM and CRLF preservation, Store duplicates in both directions, export consent and metadata, abandoned staging cleanup, concurrent changes, and the 10,000-row boundary with a duplicate ID. They also run the existing Store status, configuration, display and frame-target checks. The XML adapter, simulated graphics bounds and identity RNX codec under android/tests/host are excluded from the APK. Android testing uses the real player codec and media framework.

Physical phones, audible sync, every third-party archive writer and every Android file provider remain unverified. The full-archive test used a local reconstruction of the pinned content. It did not require a live GitHub download. Earlier reports below apply to the versions named in their headings.

# Android 1.1.0-alpha.5 verification

Tested in a separate Android 15 emulator. The native engine, Unity game, catalog and game assets are byte-identical to alpha.4. This build changes the Android interface and manifest. Physical phone testing remains open.

- Chart Store marked the indexed Helios TERA 18 and left the separate GIGA 15 download available. The second card gained its badge immediately after a successful download. Both badges survived restarting. Searching offline worked. An attempted offline download failed and stayed unmarked.
- Removing Rainbow Socialism from the test index removed the badge even with its art still cached. A verified indexed ZIP import through Android Files restored the badge. Sorting by level moved it to the correct card. **Show in Single Play** selected the corresponding local chart.
- Checked the upper-left FPS counter at 1600 × 900, 1600 × 948, 1600 × 1200 and 2000 × 900. Checked the song list, store header, Practice timer and gameplay. At 1600 × 948, Android reserved 48 pixels for the status bar. With the counter enabled, EZ reserved a further 36 pixels above Unity. Switching it off returned Unity to the full 1600 × 900 area. A full 2.00× Helios TERA 18 Custom AUTO run reached the native 1,000,000 result with the counter above the UI.
- The layout calculation passed 72,510 synthetic width, height and density combinations. The Java index checks covered an empty library, different IDs sharing a title, mixed case, duplicate detection, removal and all 1,510 catalog IDs. Frame target and empty-config regression tests passed.

Run these checks from the source archive after building. Use a JDK 17, Android SDK 35, and an org.json runtime JAR specified in JSON_JAR.

```powershell
$cp = "check;build/overlay.jar;build/stub.jar;$env:JSON_JAR;$env:ANDROID_HOME/platforms/android-35/android.jar"
javac --release 8 -encoding UTF-8 -classpath $cp -d check android/tests/FpsLayoutTest.java android/tests/StoreStatusTest.java
java -cp $cp org.dynamiteez.android.FpsLayoutTest
java -cp $cp org.dynamiteez.android.StoreStatusTest catalog.json
```

# Android 1.1.0-alpha.4 verification

The supplied Dynamite ARM64 build 81 and the signed EZ APK ran in a dedicated Android 15 x86-64 emulator using ARM64 translation, host GPU rendering and four virtual cores. A physical Android phone was unavailable. No public build was updated.

## Gameplay

- I reproduced the missing toolbar by pausing normal Helios and returning to the list on alpha.3. The previous check treated an old playback flag and audio object as proof of an active song. On alpha.4 the controls reappeared after pause and exit, after a completed normal AUTO round, and after Custom results. The settings panel still hides the toolbar.
- Options reached 100% BG Dim and kept it through a fresh start. The artwork went fully black in play. The notes, effects and HUD remained visible.
- On Helios TERA 18 I set A near 23.96 s, moved the preview near 68.22 s and pressed Restart A. Playback began at 23.96 s. Dynamix at 188 BPM used 59/152/234 ms. Switching back to Dynamite returned to 65/165/250 ms. These are the underlying timing thresholds before the user's percentage scaling. The port changes timing only.
- More toggled a bottom-right counter that survived relaunch. It reads the change in Unity frame count over elapsed time. The game renders less often with an idle menu covering the chart. This readout and the requested cap are distinct.
- Full Helios TERA 18 Custom at 2.00× song, 1.25× scroll, Dynamix and 100% window reached the original game results scene. With AUTO off and no taps the page showed 1,919 misses. With AUTO on the page showed 1,000,000, 1,919 Perfect and 1,919 combo. Native Retry repeated the full round at the same settings and earned the same AUTO result. Back returned to the list. No new mark file appeared. The original mark write, best score and submission calls were also tested separately in emulation. No online submission was attempted. A positive, manually played score on a real phone remains untested.
- The first eight Chart Store images displayed online, then after an offline cold start. An uncached page showed Retry covers offline. Restoring connectivity and tapping Retry covers populated that same page. New covers still need raw.githubusercontent.com. Corrupt cached data is checked against the catalog before use.
- One development build crashed during Unity initialization. The app now waits for startup and checks the managed core image before accessing the domain. All six subsequent test launches reached the EZ runtime and had a live, unmuted audio track with recent nonzero output in the primary Android mixer at 13 seconds. This checks the guest audio path. Intermittent loss of sound was not reproduced.

## CPU and frame pacing

Rainbow Socialism NORMAL 0, 2,213 note events, normal mode with native AUTO, 1.00× scroll, 60% BG Dim. Both players targeted 60 fps on a 120 Hz virtual display. EZ's counter was off. Both libraries held the same two songs. Each run sampled about 90 s of the opening, omitting launch and results. Each ended at 2,062 Perfect and 931,766 points. The extra Android status area on EZ reduces its game viewport slightly. Both players were tested offline in a hidden emulator with host audio disabled.

| Run in order | CPU as % of one vCPU | Presented fps | p95 interval | Gaps over 25 ms |
| --- | ---: | ---: | ---: | ---: |
| EZ A | 70.74 | 59.94 | 20.45 ms | 7 |
| Build 81 A | 65.72 | 58.19 | 21.37 ms | 163 |
| Build 81 B | 91.03 | 51.27 | 33.77 ms | 829 |
| EZ B | 81.81 | 49.87 | 33.84 ms | 961 |

Android process user plus system CPU time divided by Android uptime averaged 76.27% of one vCPU for EZ and 78.38% for build 81. SurfaceFlinger presentation timestamps for Unity averaged 54.91 and 54.73 fps respectively. The paired CPU difference reversed direction and the frame rates varied substantially. Both fell short of 60 during the second pair. These data cannot establish a reliable CPU saving at equal delivered fps. The measurement excludes the Windows emulator process, other Android services and GPU time. It provides no battery or real-phone performance estimate. Historical [alpha.3 tests](TESTING-alpha3.md) used a separate session.

## Matching renderer work

The four inputs were Rainbow Socialism NORMAL and GIGA and Helios TERA and GIGA. For each chart, the dense-frame model picks the earliest maximum number of visible positions, including both ends of active holds. It uses the same time, 1.00× velocity, synthetic sprite counts and 120 Hz time step as the prior iOS benchmark. The two passes execute the actual ARM64 code with fixed replies for external engine services. The counts here sum executed instructions across the four peak frames, with no timing conversion.

| Code scope | Manual, original → EZ | AUTO, original → EZ |
| --- | ---: | ---: |
| Android renderer loop | 600,829 → 407,144 (−32.24%) | 699,379 → 538,590 (−22.99%) |
| iOS renderer loop, prior R2 measurements | 563,090 → 367,679 (−34.70%) | 666,015 → 535,452 (−19.60%) |
| Android loop and modeled Unity calls | 652,349 → 445,486 (−31.71%) | 915,969 → 655,660 (−28.42%) |

The older iOS player does more work per engine call. Android already passes native object pointers and color values directly in many of those calls. This update removes one repeated transform lookup per visible position and shortens four initialized Unity calls. Cold, missing and destroyed objects use their original paths. The loop comparison is the most comparable cross-platform measure. The broader counts depend on each engine's wrapper implementations and the native service boundary. They exclude GPU work and operating-system scheduling.

The full modeled sweep matched the original app, alpha.3 and alpha.4 across 128 frames. It checks ordered effects, position updates, visibility and note state. There were also 22,032 matching renderer decisions across nine terminal paths. Tests at two load addresses exercised eight timing sites, five save/upload guards, the four engine wrappers and BG Dim. Frame target and empty-config recovery tests passed.

## Reproducing checks

Use the ARM64 player specified in the README. Install Python Unicorn for instruction-level checks. In the source archive run the following commands.

```powershell
python android/tests/verify_measurements.py
python android/tests/test_engine.py INPUT.apk Dynamite-EZ-Android-arm64.apk
python android/tests/test_renderer.py INPUT.apk Dynamite-EZ-Android-arm64.apk
python android/tests/dense.py INPUT.apk Dynamite-EZ-Android-arm64.apk song.xml --sweep
javac --release 8 -d check android/java/FrameTarget.java android/java/StartupConfig.java android/tests/FrameTargetTest.java android/tests/StartupConfigTest.java
java -cp check org.dynamiteez.android.FrameTargetTest
java -cp check org.dynamiteez.android.StartupConfigTest
```

The dense test accepts one or more locally supplied plain CMap XMLs or note arrays. Pass --previous with alpha.3 to include that comparison. Per-chart counts and frame intervals are in android/tests/alpha4. The APK and test chart files are omitted from the source archive.
