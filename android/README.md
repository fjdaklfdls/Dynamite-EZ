# Dynamite EZ for Android

To rebuild alpha.20, download the [matching source ZIP](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-source.zip). It includes the timing header used by this APK. The Android code on the main branch is from an earlier release.

[**Download ARM64 APK**](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-arm64.apk) · [Release notes](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/android-v1.1.0-alpha.20) · [Checksums](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/SHA256SUMS.txt) · [简体中文](README.zh-CN.md)

**1.1.0-alpha.20 prerelease** · ARM64 · Android 8.0+ · OpenGL ES 3.0

Only the original tutorial is bundled. There is no Dynamix chart pack. Download songs one at a time or import your own.

[Updating](#updating-an-existing-android-test-build) · [Selecting songs](#selecting-songs) · [Playing](#playing) · [Practice and Custom](#practice-and-custom) · [Chart files](#chart-files) · [Building](#rebuild) · [Tests](TESTING.md)

Dynamite EZ uses the supplied player’s original cube icon. Look for the **Dynamite EZ** name. The Android version is a separate app, with its own data, under org.dynamiteez.android. Keep your existing game and saves. The EZ test APK is signed locally. Future updates must use the same key. Uninstalling EZ can remove its data. Save a backup first. No Google or game account is required for Offline play.

## Updating an existing Android test build

Install Dynamite-EZ-Android-arm64.apk over the earlier Android test build and select **Update**. In the PC player, drag the APK onto the running emulator, wait for installation to finish, then reopen EZ. It uses the same package name and signing key. Keep the old installation and its library in place. The update does not read data from other apps.

If an interrupted write leaves the game's configuration file empty, EZ keeps a backup and lets the player regenerate its defaults. Nonempty settings, scores and the song index are left in place.

## Selecting songs

Tap songs as quickly as you like, in the list or as a cover in Browse. The last one you pick stays selected. Before alpha.20, two quick taps could leave Single Play switching between both songs until you left the screen. Tapping the song that is already highlighted still starts it.

**Android Back** closes EZ's menus and Browse and pauses a running Practice or Custom round. In Browse it hides the keyboard first. During a Normal round Back stays with the game.

If a song's cover file is missing or damaged, the game can keep showing the previous song. A damaged cover can also hold up the songs you pick next until you reopen Single Play. The original player does the same. Import that song again or replace its cover.

## Note width

Open **Single Play → More** and drag **Note width**. It runs from **0.10× to 2.00×** in 0.05× steps, with **−** and **+** for single steps and **Reset** for 1.00×. The setting is saved on the device and covers Normal, Practice and Custom. It applies from the next start.

Notes, both hold caps, the hold rails and the fill change width together. The touch area follows, including the small extra margin the game allows at each side, on the center and both side lanes. Note centers, thickness, hold lengths, timing windows and chart files stay the same. Normal scores are still saved at any width, as before. Tutorials, online rooms and assessments always use 1.00×. The older 32-bit player has no slider.

## Ranking

Tapping the game's own **Ranking** button slides the score, song list and top Back button away until the server answers. Without an answer, the original player could stay on an empty screen with no way out. EZ now opens the empty panel in that case, right away without a connection or after about 2.5 seconds with one. Your own row reads **Not Played** until records arrive. The panel’s arrow, or **Android Back** at any time, returns to your score and song. Records that arrive late still appear. EZ's own buttons hide while Ranking is open.

## Auto Offset

Select a song and difficulty in **Single Play → More → Auto Offset → Turn On**. The switch starts off. Some screens also have a shortcut beside Practice. Leave the selection in place for the first analysis. EZ uses the installed chart and music offline. It needs no microphone or taps.

- **Auto** shows the correction in milliseconds of the original song. It applies on the next start in Normal, Practice and Custom. If you start before analysis finishes, the running chart stays on its original timing.
- **Offset Review** shows a less certain estimate, for example **−58 ms**. It also applies automatically.
- **Low confidence** shows a best guess when the rhythm is ambiguous, the chart is short or the suggested correction exceeds ±80 ms. EZ applies this value on the next start. The standard search covers ±210 ms. Check it by ear, especially on songs with repeated beats.
- Tap a nonzero Review or Low confidence value and choose **Use 0 ms for this chart** to skip the correction for this difficulty. A label such as **−58 ms → 0 ms** shows your choice. Open the menu again to restore the estimate. **Reset default and analyze again** clears your choice.
- With Auto Offset on, EZ checks **every installed difficulty** in the background while Single Play or Browse is open. The menu shows the progress. Checking waits while you scroll, change songs or play, and while the device is hot (Android 10 or later). Finished results are saved, so later visits only look at new or changed songs.
- **Low confidence · 0 ms** leaves the timing alone. Open the menu to see if the best guess is close to zero or the track lacks a usable beat. **Unavailable** means the chart or audio could not be read.
- **Turn Off** bypasses all corrections and keeps the saved choices. Turning it back on restores them. Your global and per-chart manual offsets still apply.

**Extended Search (Beta)** starts off. If a song still sounds far out of sync, open Auto Offset, tap **Extended Search (Beta) · Off** to turn it on and wait for analysis to finish. This setting applies to all songs while Auto Offset is on. EZ searches up to ±420 ms and requires stronger evidence before using an estimate outside the standard range. A wider estimate always shows **Low confidence**. It can pick a neighboring beat. Turning the beta off restores the standard estimates and your saved choices for each chart, including zero. Each search keeps separate choices even after restarting the app.

The detector gives extra weight to simultaneous notes and a distinct ending hit. It checks for a busy outro or competing accents first. EZ rechecks estimates and No match results from builds before alpha.14 once as you select each chart. It preserves explicit choices, including saved zeros.

Positive values make notes arrive later. Use **Options** for device calibration. A global +40 ms always adds 40 ms of real time. In Practice and Custom, the manual **per-chart offset**, Auto Offset and the chart’s own timing follow song speed. A per-chart +40 ms adds 160 ms at 0.25×, 80 ms at 0.5×, 40 ms at 1× and 20 ms at 2×. Your saved values stay the same. Normal timing is unchanged.

## 自动偏移

在 **Single Play** 里选好歌曲和难度，点 **More → Auto Offset → Turn On**。默认关闭。首次开启后，请等分析完成再开始。EZ 会在本地读取谱面和音乐，无需麦克风或手动打点。结果适用于普通、练习和自定义模式，原有手动偏移仍然生效。

算法会参考同时按下的音符数量，并给结尾清晰、孤立的重拍更高权重。遇到尾奏仍有密集节拍的情况，会降低结尾的影响。选曲时会重新分析 alpha.14 之前的自动结果和原先显示 **No match** 的谱面，每张谱面只重新分析一次。之前手动保存的选择会保留。

正值让音符更晚到达判定线。请在 **Options** 中校准设备延迟，全局 +40 ms 在任何速度下都延后 40 ms。练习和自定义模式中，单谱手动偏移、自动偏移和谱面自带偏移都会随歌速调整。单谱 +40 ms 在 0.25×、0.5×、1×、2× 下分别延后 160、80、40、20 ms。已保存的数值和普通模式的判定时间不变。

**Offset Review** 会显示建议值，例如 **−58 ms**。谱面较短、节拍有歧义或推算值超出 ±80 ms 时，**Low confidence** 会显示最佳估计值，默认范围为 ±210 ms。自动偏移开启时，两类结果都会在下次开始游戏时自动生效。建议听一下节奏是否合适。

**Extended Search (Beta)** 为实验性扩展搜索，默认关闭。如果某首歌偏差很大，可以在 **Auto Offset** 菜单中点 **Extended Search (Beta) · Off** 开启并等待分析完成。自动偏移开启时，扩展搜索对所有歌曲生效。它会搜索 ±420 ms 的范围，只在有更强证据时才采用超出常规范围的结果。这类估计会显示 **Low confidence**，有可能误选相邻节拍。常规和扩展搜索分别保存每张谱面的分析结果和手动选择，包括选用 0 ms。关闭扩展搜索即可恢复原有选择，重启游戏后也会保留。

若感觉节奏不对，点非零的 **Offset Review** 或 **Low confidence**，选择 **Use 0 ms for this chart**，即可将该难度的额外偏移设为零，按钮会显示 **−58 ms → 0 ms**。再次打开菜单可以恢复建议值。重启游戏或关闭再开启自动偏移都不会丢失选择。**Reset default and analyze again** 会清除当前选择并重新分析。**Low confidence · 0 ms** 表示推算值接近零或没有可用的节拍，点开菜单可查看原因。**Unavailable** 表示读取失败，本次不会自动调整。

## Song length and progress

The progress bar uses song time. At 0.25×, a minute of music takes four minutes to play. Practice shows the source position, total and loop points. Custom ends at results. Practice repeats the selected range or the full song.

This build checks MP3 frames for incorrect durations in offline Single Play. For example, Aether Crest [1/2] and [2/2] should each last about 2 minutes 55 seconds at 1.00×. If Android reports a different length, preparing Practice or Custom can take longer while EZ makes a temporary WAV for seeking. Original library files stay in place.

## Display and search

Android can resize the EZ window in this build. The game keeps its original 16:9 playfield centered inside the available space. On a wider screen you can see strips at the sides. On a squarer screen you can see strips above and below. EZ requests a fresh camera fit when a resize settles and on return from the background. The FPS counter leaves the entire playfield at its original size. Long charter credits in Single Play shrink or wrap within their box. Extremely long credits may be clipped on this screen. The song data stays intact.

If the whole app still appears in a 4:3 box, check whether your device has a per-app aspect ratio setting for Dynamite EZ. Try the system default or full screen. For a report, include an uncropped screenshot, device model, Android version, EZ version, and whether the border surrounds the whole app or only the playfield.

Tap the search field in **Browse** or **Chart Store**. Results update as you type. Press Android Back to hide the keyboard and keep the current search. The field stays active when Android shows the side navigation buttons.

## Finding extra charts

1. Choose **Offline → Single Play → Browse → Chart Store**. All 1,790 entries are searchable. Use **Sort & filter → Source → Extras** for the 280 additional song versions or **EDTA-gif** for the original 1,510 entries. Large screens show the sources above the songs. Each community has its own entry.
2. Search Extras by song, composer, chart author, collection or ZIP stem. Numbers in brackets distinguish same-name variants. Tap the card to see the credited sources, difficulties and transfer size.
3. Tap **Download**. Only the selected song's files are fetched. A completed card displays **✓ Installed**. Open it again to **Show in Single Play**. Any active game filters still apply.

The app contains the two indexes and the original game's startup tutorial. No Store music, maps, full covers or thumbnail collections are bundled. Browsing loads small previews as needed. The store needs a connection to GitHub and release-assets.githubusercontent.com for Extras. Installed charts work without a connection. Choosing Offline in the game does not prevent Store downloads. When connectivity comes back, tap **Retry covers** or try **Download** again.

The [chart release](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/charts-v1) contains the shared Android and iOS data archive. Leave the large ZIP on GitHub. It is for the in-game downloader. **Import ZIP** accepts ordinary chart packages from your own files.

[Individual chart credits](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/charts-v1/Chart-Credits.csv) include the source collections **Dynamite-Explode**, **Dynamite-Explode-QQ** and **QQ-exp**. Entries found in two collections show both names. The Store checks each downloaded asset against the signed catalog's SHA-256 digest. Extras installs as Unranked. The music and ordered chart files determine the local identity. Earlier Extras installs remain available with their existing scores and settings.

### Your own GitHub sources

In Chart Store tap **Repos** and enter a public **owner/repository** or its GitHub address. The repository needs a `Charts` folder with the game's index, or a `charts-v1` release in the EZ Extras format. Add it again to refresh. You can keep up to eight. Removing a source leaves its installed songs and scores in place. Only add sources you trust. The two built-in catalogs stay pinned. Files from an added repository get the usual import checks, but there is no independent list of checksums for them.

### Favorites, sorting and accuracy

Tap the star on a song to keep it as a favorite on this device. Favorites cover every difficulty and stay with the song after you install it. **Sort & filter** combines sorting by title or difficulty, ranked or installed status, favorites and source. **×** clears the filters.

**Best ACC** under the options panel is your best accuracy for the selected song and difficulty. It starts from the hits saved with your high score. Later full Normal rounds can raise it even without a new high score. Practice, Custom, Auto and unfinished rounds never count.

## 下载社区谱面

进入 **Offline → Single Play → Browse → Chart Store**，点 **Sort & filter → Source → Extras**。按曲名、曲师、谱师或来源搜索。点封面查看难度、来源及下载大小。点 **Download** 仅下载选中的曲目。完成后点 **Show in Single Play** 回到选曲页。首次下载需要能连接 GitHub 和它的发布文件服务。已下载的谱面可离线游玩。无需手动下载或导入发布页的大 ZIP。

## Performance

Toggle **Single Play → More → FPS counter** to see the Unity frame rate in the upper-left corner. EZ uses the unused margin beside or above the game. At 16:9, a small stacked label occupies the outer HUD corner. If a notch leaves no space even there, the counter hides until the next suitable layout. The counter starts off and remembers your choice. It samples Unity twice a second. While Browse covers the game it can read 15 fps even while the Android grid is scrolling smoothly.

**Single Play → More → Frame rate** lets you choose **Auto, 60, 90 or 120 fps**. The highlighted choice is saved on this device for normal, Practice and Custom play. It applies immediately. The target shown in the menu is a request, and actual performance may vary. A stationary preview or hidden player may render less often.

Auto requests up to **120 fps** for gameplay. A manual choice sets an upper limit. On handsets with several refresh rates, enable high refresh for this game in Android if needed. EZ uses modes at the current resolution and whole-number refresh intervals. For example, a display offering only 120 Hz can run 60 fps evenly. A 90 fps preference on that display also targets 60 fps. If the device also exposes 90 Hz, EZ can request 90 fps. Android, the GPU, battery saving and thermal limits can reduce the delivered rate. No system setting is changed. Speed, timing windows and audio playback stay independent of the requested frame rate.

- The ARM64 renderer computes lane travel times once per frame and reuses the result for notes on the same lane. It skips repeated visibility checks and reuses a note’s Transform while updating its position. Normal play keeps the existing timing, scoring and effects.
- While Browse covers the playfield or a paused preview is idle, the background player can render at 15 fps. The Android controls still refresh independently. Closing Browse, dragging the playhead or resuming play restores the active target.
- After a fast scroll, the cover grid loads the visible titles first and fills in artwork when the rows settle. The Chart Store can reuse verified covers of installed repository songs and stores up to 64 MiB of verified cover data in its disposable cache. If art is unavailable, reconnect to the internet and tap **Retry covers**. Opening Practice or Custom reads only the selected song.

## Playing

1. Install the ARM64 test APK on a compatible Android device. Open **Dynamite EZ** and choose **Offline → Single Play**. A new installation can have an empty list.
2. Open **Browse → Chart Store**. Search by title, composer or charter. Tap a song and choose **Download**. The EDTA-gif songs and uncached covers require access to raw.githubusercontent.com. Each file is checked against the pinned byte count and SHA-256 before installation.
3. For local files, use **Browse → Files → Import ZIP**. The small-screen **More** menu also offers Import ZIP and Scan & Fix. Return to Browse to see covers, tap one to select it, then use the original difficulty picker. Starting through the game normally leaves normal scoring in place.
4. In **Options**, tap **+10%** beside BG Dim to reach **100%** for a black gameplay background. The setting survives a relaunch.
5. **Level** cycles through ascending, descending and game order on Single Play. The selected song stays selected. Use the outlined vertical slider for large jumps. Browse keeps its own sorting, filters and grid position for the library and the store within a session.

For EDTA-gif entries, **✓ Installed** means the local library contains that catalog ID or an exact, unambiguous copy of all its assets. The comparison includes the music, cover, preview and every map, even if the difficulty order differs. Two official entries can share identical assets. Those retain their separate IDs. EZ leaves existing IDs and scores in place. It can reuse verified local artwork while offline. Tap a marked card to **Show in Single Play** when the chart is in your current list. Clear the game's filters if the chart is hidden.

## Practice and Custom

Select a song and difficulty first, with PP cost at zero. Tap **Practice** to load it paused. Use **Custom** to set values before playing a full song. These are explicit starts. Starting by tapping the song again uses normal mode. The original AUTO setting applies.

- Song speed spans **0.25–2.00×** in 0.05× steps. Scroll spans 0.50–3.00× and scales the Single Play scroll setting. The window spans 50–200% of the selected timing rules. Scroll 1.00× and Window 100% keep the usual real-time scroll speed and timing as the song rate changes.
- **Keep pitch** starts ON in each mode. Tap it in the Practice pause controls or Custom setup. OFF makes the pitch follow speed. At 0.25× it drops two octaves, at 0.50× it drops one, and at 2.00× it rises one. Each mode keeps its choice separately for the current app session, including seeks, loops and retries.
- Tap **Judge** in the Practice pause overlay or the Custom setup window to switch between **Dynamite** and **Dynamix**. Dynamite uses the fixed 65/165/250 ms thresholds. The Dynamix option uses BPM and difficulty to set the three timing thresholds. It leaves the game’s touch, hold and anti-spam logic in place. Each mode starts with Dynamite after restarting EZ.
- In Practice, drag blue A or red B to set a loop. Drag green to preview notes and use ±5 s for smaller jumps. **Restart A** always resets the attempt and plays from A, including when the green playhead is inside the loop. With no marker it starts at zero. **Resume** outside the loop goes to A. Adjusting or seeking resets the attempt. A straightforward pause and resume keeps judgments. Clear A–B returns to the full song.
- Custom opens the game’s full results page, with the song speed, Keep pitch, scroll, timing rule, window, any changed note width and **Results are not saved** at the top. Retry keeps the Custom settings. Back restores regular play. If the native page cannot be opened, EZ has a compact summary as a fallback. Both modified modes disable Bleed and block score writes and submissions.
- The game’s offset settings still apply. Each start uses a fresh Android MediaPlayer. The chart waits for the new player to advance and follows its position. The game's fixed 200 ms start allowance now applies to Normal play only, where it belongs. A loop may have a short gap while it prepares. If a device rejects a speed or pitch setting, try another combination. These modes were tried on an Android 15 emulator. Verify sound and timing on physical hardware.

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

Use Python 3.10+ with lz4 4.4.5 (python -m pip install lz4==4.4.5), JDK 17, Android SDK Platform 35, Build Tools 35.0.0 and NDK 27.2.12479018. Set JAVA_HOME, ANDROID_HOME and ANDROID_NDK_HOME. Keep this android directory next to catalog.json, timing.h and launch.h.

```powershell
python android/build.py "C:\path\to\Dynamite ARM64.apk.1" --out build --key-dir "$HOME\.dynamite-ez"
```

The supplied player is checked by SHA-256 before assembly. The selected ARM64 input is b0d07c70898860326f233108baea4aee31d2c2b5a4636f3ec19f0aa567511aa2. The older ARMv7 input c241cf7fea091c64f07e581845fd9d2c3900cfa6f2c0a0aeef65f62fa3120da5 is a benchmark and development alternative. The two architectures use different players and must be built separately. Keep the generated signing directory private. The source archive includes neither player nor signing material. The builder packages locally, signs, checks signatures and verifies ZIP alignment. For the ARM64 build it also assembles native/frame.S, native/progress.S, native/width.S and native/selection.S with the included NDK tools. The builder checks the input APK, player and assembled code against pinned hashes. The legacy ARMv7 development target omits Auto Offset, the Normal progress fix, ARM64 renderer, native result screen, alternate timing and 100% dim changes. Use ARM64 for this release.

### Rebuilding the optional chart archive

The normal APK build uses android/store/index.json and the pinned charts-v1 release. No chart archives are needed for that build. To prepare a separate new version, supply the original ZIP directories, have FFmpeg with libmp3lame on PATH and use the commands below. The first step writes the data ZIP, a range index and a CSV inventory. The second stages only the release ZIP, public credits, catalog and checksums. Review the source labels, skip report and distribution permissions before hosting new content. These scripts do not upload anything.

~~~powershell
python android/prepare_store.py "path/to/chart-collections" "work/Extras"
python android/publish_catalog.py "work/Extras" "work/release"
~~~

Use a distinct release tag for a changed pack. Keep older downloads available to existing builds. Pass --extras with the new index directory and --extras-url with the permanent HTTPS archive URL, including the filename. The download service must support HTTP byte ranges and return the requested bytes unchanged. The APK builder includes only index metadata. Android rejects a server that sends a complete archive in response to a song request.

To test all extra songs on the host, set EZ_EXTRAS to the prepared directory containing index.json and extras.zip. Set JSON_JAR to an org.json runtime JAR and run python android/tests/import_tests.py. The chart archive is optional for the rest of the host tests.

## Testing

See [the test report](TESTING.md) for measurements at equal frame rates, the phone testing checklist and compatibility limits. `python android/tests/verify_measurements.py` recalculates the reported presentation intervals from local CSV files. The included tests are separate from the app. No device recordings, test charts or signing keys are required to install this APK. `view_tests.py` is optional. It opens the app's screens on Android's own view classes and needs a folder with Robolectric, as described in the script. [PARITY.md](PARITY.md) compares this build with the iOS version.

## Credits

报波 (UP) modifies an existing version of Dynamite. The game credits include omegaPi, 北海若 and Little_C. See the original Credits in the game. The Android player supplied for this test was shared through QQ. Its repackager and optimization history are unverified. The [EDTA-gif chart repository](https://github.com/EDTA-gif/dynamite-charts-repository) provided the pinned catalog of 1,510 songs and 2,136 charts. The songs, charts and art have their respective authors.
