# Dynamite EZ for Android

[**Download ARM64 APK**](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.6/Dynamite-EZ-Android-arm64.apk) · [Release notes](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/android-v1.1.0-alpha.6) · [Checksums](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.6/SHA256SUMS.txt) · [简体中文](README.zh-CN.md)

**1.1.0-alpha.6 prerelease** · ARM64 · Android 8.0+ · OpenGL ES 3.0

Open the APK on your device, then go to **Offline → Single Play → Browse**. Choose **Chart Store** for downloads or **Files → Import ZIP** for local songs. A fresh installation can have an empty library.

[Updating](#updating-an-existing-android-test-build) · [Playing](#playing) · [Practice and Custom](#practice-and-custom) · [Chart files](#chart-files) · [Performance](#performance) · [Building](#rebuild) · [Tests](TESTING.md)

Dynamite EZ uses the supplied player’s original cube icon. Look for the **Dynamite EZ** name. The Android version is a separate app, with its own data, under org.dynamiteez.android. Keep your existing game and saves. The EZ test APK is signed locally. Future updates must use the same key. Uninstalling EZ can remove its data. Save a backup first. No Google or game account is required for Offline play.

## Updating an existing Android test build

Install `Dynamite-EZ-Android-arm64.apk` over the earlier Android test build and select **Update**. It uses the same package name and signing key. Keep the old installation and its library in place. The update does not read data from other apps.

If an interrupted write leaves the game's configuration file empty, EZ keeps a backup and lets the player regenerate its defaults. Nonempty settings, scores and the song index are left in place.

## Performance

Toggle **Single Play → More → FPS counter** to see the Unity frame rate in the upper-left corner. EZ uses the unused margin beside or above the game. When the screen has no room, it adds a slim strip above the game until you switch the counter off. The counter starts off and remembers your choice. It samples Unity twice a second. While Browse covers the game it can read 15 fps even while the Android grid is scrolling smoothly.

**Single Play → More → Frame rate** lets you choose **Auto, 60, 90 or 120 fps**. The highlighted choice is saved on this device for normal, Practice and Custom play. It applies immediately. The target shown in the menu is a request, and actual performance may vary. A stationary preview or hidden player may render less often.

Auto requests up to **120 fps** for gameplay. A manual choice sets an upper limit. On handsets with several refresh rates, enable high refresh for this game in Android if needed. EZ uses modes at the current resolution and whole-number refresh intervals. For example, a display offering only 120 Hz can run 60 fps evenly. A 90 fps preference on that display also targets 60 fps. If the device also exposes 90 Hz, EZ can request 90 fps. Android, the GPU, battery saving and thermal limits can reduce the delivered rate. No system setting is changed. Speed, timing windows and audio playback stay independent of the requested frame rate.

- The ARM64 renderer computes lane travel times once per frame and reuses the result for notes on the same lane. It skips repeated visibility checks and reuses a note’s Transform while updating its position. Normal play keeps the existing timing, scoring and effects.
- While Browse covers the playfield or a paused preview is idle, the background player can render at 15 fps. The Android controls still refresh independently. Closing Browse, dragging the playhead or resuming play restores the active target.
- After a fast scroll, the cover grid loads the visible titles first and fills in artwork when the rows settle. The Chart Store can reuse verified covers of installed repository songs and stores up to 64 MiB of verified cover data in its disposable cache. If art is unavailable, reconnect to the internet and tap **Retry covers**. Opening Practice or Custom reads only the selected song.

## Playing

1. Install the ARM64 test APK on a compatible Android device. Open **Dynamite EZ** and choose **Offline → Single Play**. A new installation can have an empty list.
2. Open **Browse → Chart Store**. Search by title, composer or charter. Tap a song and choose **Download**. The catalog is included. New downloads and covers that are not available locally require a connection to raw.githubusercontent.com. Each file is checked against the pinned byte count and SHA-256 before installation.
3. For local files, use **Browse → Files → Import ZIP**. The small-screen **More** menu also offers Import ZIP and Scan & Fix. Return to Browse to see covers, tap one to select it, then use the original difficulty picker. Starting through the game normally leaves normal scoring in place.
4. In **Options**, tap **+10%** beside BG Dim to reach **100%** for a black gameplay background. The setting survives a relaunch.
5. **Level** cycles through ascending, descending and game order on Single Play. The selected song stays selected. Use the outlined vertical slider for large jumps. Browse has separate title and level sorting and remembers the last grid position within a session.

**✓ Downloaded** on a Chart Store cover means the local library contains that catalog ID or an exact, unambiguous copy of all its assets. The comparison includes the music, cover, preview and every map, even if the difficulty order differs. Two official entries can share identical assets. Those retain their separate IDs. EZ leaves existing IDs and scores in place. It can reuse verified local artwork while offline. Tap a marked card to **Show in Single Play** when the chart is in your current list. Clear the game's filters if the chart is hidden.

## Practice and Custom

Select a song and difficulty first, with PP cost at zero. Tap **Practice** to load it paused. Use **Custom** to set values before playing a full song. These are explicit starts. Starting by tapping the song again uses normal mode. The original AUTO setting applies.

- Song speed spans 0.50–2.00×. Scroll spans 0.50–3.00× and scales the Single Play scroll setting. The window spans 50–200% of the selected timing rules. Scroll 1.00× and Window 100% keep the usual real-time scroll speed and timing as the song rate changes.
- Tap **Judge** in the Practice pause overlay or the Custom setup window to switch between **Dynamite** and **Dynamix**. Dynamite uses the fixed 65/165/250 ms thresholds. The Dynamix option uses BPM and difficulty to set the three timing thresholds. It leaves the game’s touch, hold and anti-spam logic in place. Each mode starts with Dynamite after restarting EZ.
- In Practice, drag blue A or red B to set a loop. Drag green to preview notes and use ±5 s for smaller jumps. **Restart A** always resets the attempt and plays from A, including when the green playhead is inside the loop. With no marker it starts at zero. **Resume** outside the loop goes to A. Adjusting or seeking resets the attempt. A straightforward pause and resume keeps judgments. Clear A–B returns to the full song.
- Custom opens the game’s full results page, with the song speed, scroll, timing rule, window and **Results are not saved** at the top. Retry keeps the Custom settings. Back restores regular play. If the native page cannot be opened, EZ has a compact summary as a fallback. Both modified modes disable Bleed and block score writes and submissions.
- This build leaves offsets at the game settings. The audio clock uses Android MediaPlayer and pitch-preserving playback. Verify latency on physical hardware before relying on timing.

## Chart files

- **Import ZIP** accepts multiple ZIPs, nested ZIPs, original indexed packs, and several songs in a folder. Keep matching names together, such as `Sun.mp3`, `Sun.jpg`, `Sun_G15.xml` and `Sun_M12.xml`. The same names with a final `.rnx` extension also work. Use a separate folder per song if names are generic. A song can use `Audio`, `Assets` and `Maps` subfolders.
- **Missing files** are reported. To supply a silent track or black cover for an incomplete song, select the placeholder checkbox. A missing preview reuses the music. Playable XML is required. If a pack has an index, keep each song’s referenced maps together. EZ skips incomplete indexed map sets and keeps their remaining maps out of loose discovery.
- **Explicit metadata** in `info.json` can use a numeric `difficulties` dictionary, a dictionary of map descriptions, or a `charts` array. Paths are relative to the song folder. Only listed charts are included when the manifest specifies a set. For example, this describes one difficulty with separate media folders.

```json
{
  "musicName": "Sun",
  "musicFile": "Audio/song.mp3",
  "cover": "Assets/cover.png",
  "charts": [{"difficulty": "TERA", "level": 18, "file": "Maps/high.xml"}]
}
```

- Limits across a normal selection are 100 songs, 160 MB compressed, 240 MB expanded including inner archives, 4,096 entries, three nested ZIP levels and 63 MB per asset. Valid songs can be added while broken songs are reported. Invalid archive structures abort the pending batch. The original input files are kept.
- For the complete [matching repository ZIP](https://github.com/EDTA-gif/dynamite-charts-repository/archive/00f957944b3c1a8187f240f50968443247beaa88.zip), use **Browse → Files → Full repository ZIP**. Allow 18 GB free, keep EZ in the foreground and leave the device awake. Only files matching the pinned catalog are installed. A full-size ZIP64 archive made from the matching chart files passed on both a host JVM and an Android 15 emulator using Android Files. Reimporting added zero duplicates. Physical device storage providers may behave differently.
- **Scan & Fix** checks loose songs in the app’s `files/Explode` directory and repairs existing `−1` levels when a chart hash identifies a single known grade. To migrate an original library, copy its song folders and matching `__rena_index_2` into a **new subfolder** of Explode. Keep the active EZ index intact. Scan again after adding more files. Loose scans can pass 100 songs. Each ZIP in a scan has the normal ZIP limits. A damaged nested ZIP rolls back its parent archive. Other packs can still be imported. Android may restrict access to app-specific folders. Use Import ZIP from Downloads in that case.
- **Browse → Files → Export songs** creates one indexed ZIP for up to 100 selected songs within the ordinary size limits. Choose fewer if prompted. Personal song notes are omitted by default. Select **Include song notes** if you want them in the saved ZIP. Scores and settings stay on the device.
- **Duplicate detection** uses the catalog checks described above and a content ID from the decoded music and ordered map hashes for loose imports. Renaming a cover alone does not make a different loose song. EZ keeps any duplicates already in your library. Back up your originals before migrating. Review the imported song and level list before deleting any source files.

## Rebuild

Use Python 3.10+, JDK 17, Android SDK Platform 35, Build Tools 35.0.0 and NDK 27.2.12479018. Set JAVA_HOME, ANDROID_HOME and ANDROID_NDK_HOME. Run the following from the repository root or the extracted [Android source ZIP](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.6/Dynamite-EZ-Android-source.zip). Keep `android/` next to `catalog.json`, `timing.h` and `launch.h`.

```powershell
python android/build.py "C:\path\to\Dynamite ARM64.apk.1" --out android/out --key-dir "$HOME\.dynamite-ez"
```

The output is `android/out/Dynamite-EZ-Android.apk`. Keep the key directory outside the repository and reuse it for updates to your own builds. A locally generated key cannot update an APK signed with a different key.

The supplied player is checked by SHA-256 before assembly. The selected ARM64 input is b0d07c70898860326f233108baea4aee31d2c2b5a4636f3ec19f0aa567511aa2. The older ARMv7 input c241cf7fea091c64f07e581845fd9d2c3900cfa6f2c0a0aeef65f62fa3120da5 is a benchmark and development alternative. The two architectures use different players and must be built separately. Keep the generated signing directory private. The source archive includes neither player nor signing material. The builder packages locally, signs, checks signatures and verifies ZIP alignment. For the ARM64 build it also assembles native/frame.S with the included NDK tools. The builder checks the input APK, player and assembled code against pinned hashes. The legacy ARMv7 development target omits the ARM64 renderer, native result screen, alternate timing and 100% dim changes. Use ARM64 for this release.

## Testing

See the [host test commands](TESTING.md#repeatable-checks) and [Android test report](TESTING.md) for coverage and limitations. The published APK was tested on Android 15 emulators. Audible sync and manual scoring still need checks on physical phones. `python android/tests/verify_measurements.py` recalculates the reported presentation intervals from local CSV files. The included tests are separate from the app. No device recordings, test charts or signing keys are required to install this APK.

## Credits

报波 (UP) modifies an existing version of Dynamite. The game credits include omegaPi, 北海若 and Little_C. See the original Credits in the game. The Android player supplied for this test was shared through QQ. Its repackager and optimization history are unverified. The [EDTA-gif chart repository](https://github.com/EDTA-gif/dynamite-charts-repository) provided the pinned catalog of 1,510 songs and 2,136 charts. The songs, charts and art have their respective authors.
