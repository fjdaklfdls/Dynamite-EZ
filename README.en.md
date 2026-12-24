# Dynamite EZ

An unofficial modification of Dynamite for Android, iPhone and iPad. Loop a few bars, play a full song at your own speed, find songs by cover and bring your library across.

[简体中文](README.md) · [Report an issue](https://github.com/fjdaklfdls/Dynamite-EZ/issues) · [Build and test](BUILD.md)

| Platform | Download | Release and requirements |
| --- | --- | --- |
| iPhone / iPad | [**Download iOS v1.2.0 IPA**](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/v1.2.0/Dynamite-EZ.ipa) | [Release notes and checksums](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/v1.2.0) · iOS / iPadOS 14+ |
| Android | [**Download ARM64 APK**](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-arm64.apk) | [1.1.0-alpha.20 prerelease](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/android-v1.1.0-alpha.20) · Android 8.0+ · OpenGL ES 3.0 |

## Android

1. **Install or update.** Open the APK on your device. If you already have an EZ test build, back up your library and scores, then choose **Update**. Uninstalling can remove your saves.
2. **Add your first song.** Go to **Offline → Single Play → Browse**. An empty library is normal on first launch. Choose **Chart Store** to download a song or **Files → Import ZIP** to open a local pack.
3. **Play or practice.** Select a song and difficulty, set PP cost to zero and choose **Practice** for loops or **Custom** for a full song. Both modes leave scores unsaved. Find frame rate and the FPS counter under **Single Play → More**.

[Android guide and migration](android/README.md) · [Test report](android/TESTING.md) · [Android source](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/Dynamite-EZ-Android-source.zip) · [APK checksums](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.20/SHA256SUMS.txt)

## iPhone and iPad

[iOS 1.2.0 source](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/v1.2.0/Dynamite-EZ-iOS-source.zip) · [Release notes](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/v1.2.0)

Only the tutorial is bundled. There is no Dynamix chart pack. Download songs individually or import your own. In **Browse**, filter by source or star a favorite. **Single Play → Width** adjusts note width and touch areas together (0.10×–2.00×). On compact screens, look under **More**.

Turn off **Keep pitch** separately in Practice or Custom to let pitch follow song speed. Optional **Auto Offset** analyzes local charts in batches and saves the results. It applies low-confidence estimates too. You can choose 0 ms for any difficulty.

### Install

**Download the IPA above, then sign and install it.** You can skip the base game download and patching steps.

1. **Back up first.** Copy any existing Dynamite and EZ Documents folders to a safe place. To bring local high scores with you, follow the [empty-library migration](#keeping-local-best-scores-when-moving-to-an-empty-library) before adding any songs.
2. **Sign and install.** Connect your device to your computer, open a signing tool such as Sideloadly and select `Dynamite-EZ.ipa`. Sign the app and its embedded components. Keep the same signing account and bundle ID for future EZ updates. You can keep Dynamite installed separately.
3. **Open Single Play.** Try **Browse → Chart Store** or use **Import ZIP** to add a local chart. Practice and Custom results are unsaved.

<details>
<summary>Optional · Generate EZ locally from an existing Dynamite IPA</summary>

Skip this if you downloaded the ready-built IPA.

1. Extract [Dynamite-EZ-Patch.zip](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/v1.2.0/Dynamite-EZ-Patch.zip) on a computer. Open **Dynamite-EZ.html** in a current Chrome or Edge and select English.
2. Choose your unchanged **Dynamite_filesharing.ipa** from [EDTA-gif’s build 59 release](https://github.com/EDTA-gif/dynamite-charts-repository/releases/tag/Game_executable). Click **Build EZ IPA**, then **Save Dynamite-EZ.ipa**. Everything runs locally. The tool verifies both files.
3. Sign and install the saved IPA as described above.

</details>

### Credits

I’m 报波 (UP). I made **Dynamite EZ** by modifying [Dynamite for iOS 1.0.2 (build 59)](https://github.com/EDTA-gif/dynamite-charts-repository/releases/tag/Game_executable) from the [EDTA-gif chart repository](https://github.com/EDTA-gif/dynamite-charts-repository). This is my unofficial modification. The original developers did not work on EZ.

**Dynamite** was directed by omegaPi, programmed by omegaPi and 北海若, and maintained by Little_C. See the original game’s Credits for the full list.

I’m busy at the moment, so testing has been limited. I may continue development after January. [Bug reports](https://github.com/fjdaklfdls/Dynamite-EZ/issues), suggestions and [contributions](BUILD.md) are welcome.

### Controls

1. Open Single Play. EZ adapts to the available landscape space on iPhone and iPad. On smaller screens, **More** holds **Import ZIP** and **Scan & Fix**. On the narrowest screens it also holds Difficulty, Custom and Practice. Opening Options hides the EZ controls. The outlined vertical slider beside the song list spans the current list. Browse has a matching slider that follows search and filtering. Tap Difficulty (Level on compact screens) to sort the native song rows by their lowest level ascending, then highest level descending, then restore game order. Select a song and difficulty using the game controls.
2. Toggle **Practice**. Start the song as usual. On compact screens the timeline sits to the left of the settings panel. Press Start practice. Use Dynamite’s pause button to return to the controls.
3. Drag the green playhead or tap the center track to preview any point while paused. The settings disappear while dragging. You can also step five seconds in either direction. Seeking starts a new attempt and skips earlier notes, including holds that started before the new position.
4. To repeat a section, drag blue A above the track and red B below it. Moving either handle previews that boundary, then returns to green when you lift your finger. Keep the markers at least half a second apart. The bright portion marks the repeating section.
5. After pausing, use Dynamite’s top-center Continue control or the practice Resume button. Both start at green inside the loop. If green is before A or at or beyond B, both start at A. Moving green never clears the loop. Restart goes back to A. Clear resets both endpoints to the whole song and turns repeat off without moving green. Exit leaves the session. Practice disables bleed.

The native list keeps the selected song when you change difficulty order. Sort By ignores repeated taps while the list rebuilds. Background dimming can reach 100% in both settings panels. The EZ credit appears in the login screen’s Credits sequence.

### Custom mode

Select the song and difficulty in Single Play, then tap **Custom**. Adjust song speed (0.25×–2.00×), Scroll factor (0.25×–4.00×), judgment rules and timing window (25–200%). Scroll factor multiplies your Single Play speed. At 1.00× you keep your usual speed. The scroll and window settings are independent of song speed. Exit closes the settings. Start plays the full chart with the game's pause and continue controls. The original result screen shows the score, grade, judgment counts, performance graph and Back and Retry controls. The result strip shows all four settings, with the resulting scroll speed after the arrow. The setup window and result screen both say “Results are not saved.” If the native selection screen stays open during launch, choose Keep waiting while the chart loads. Use Cancel Custom only if you cancelled the game's launch.

If audio stops or remains stuck while starting, resume from the pause controls. EZ keeps the last valid chart position when the decoder resets. Interruption recovery preserves the attempt’s judgments. Manually seeking in Practice still starts a new attempt.

Both Custom and Practice offer Dynamite and Dynamix timing. Dynamite uses the game's fixed 65/165/250 ms thresholds. Dynamix uses the [documented timing windows](https://dynamixc4cat.fandom.com/wiki/Combo) based on the chart tempo and difficulty, rounded to milliseconds. The input processing and scoring still run in Dynamite. The two modes keep separate settings during an app session.

### Score protection

Practice and Custom require zero PP cost. Raising the cost on the song selection screen disarms Practice.

Practice displays live judgments and combo. Turning on Practice or starting Custom immediately blocks the game's local high-score update and both score upload paths. Protection stays on through loading, seeking, retries, song end and exit. EZ also holds the game’s NoSubmit flag through the native results page and restores the original value at song selection. If Practice was on before Custom, EZ restores that toggle when you return. Turn Practice off for normal scoring. Returning to Home or entering another mode releases the Single Play guard. An abandoned launch with no loading or play scene expires after 35 seconds. Custom results and Retry keep protection. Existing scores are left intact. If the score guard cannot be verified, EZ refuses to start the protected mode.

### Browse

Tap Browse for a grid of song covers. Each badge shows the highest numbered difficulty for that song. If two charts have the same level, the higher tier wins. The badge is informational. Tap a cover to close the grid and select the song in Single Play, where you can scroll, choose a difficulty, adjust options or start playing. Back closes the grid without changing the selection.

Search matches part of a song name regardless of case. On compact screens, open **Sort & filter** to change the order or choose a category. The menu button shows your sort choice. **Files** groups Import ZIP, Scan & Fix and Export. On wider screens these buttons appear in the toolbar, and All songs cycles through Ranked and Unranked. Tap Title or Difficulty twice to reverse the sort direction. The grid sorts difficulty by the displayed badge level in both directions. Default restores library order. Reopening Browse in the same app session restores the search, category, order and scroll position. Choosing a song hidden by the native list filter can clear that filter.

#### Moving a Dynamite library

1. Back up both libraries. Copy the old song folders or loose chart files to a new subfolder in **Files → On My iPhone or On My iPad → Dynamite EZ** (EZ’s Documents in computer file sharing). Keep the relative paths and include the matching __rena_index_2 file inside that subfolder if you have it. Leave EZ’s own index intact. See the [archive guide](https://github.com/EDTA-gif/dynamite-charts-repository/blob/main/Custom_Import_Tutorial_EN.md) for the file layout.
2. In Single Play, tap **Scan & Fix** (under **More** on smaller screens), review the totals, and choose **Fix & Add**. Check the songs and difficulties before removing any source copies. Allow space for both copies. A missing index can leave unrecognized chart levels unknown.

#### Keeping local best scores when moving to an empty library

This is a separate, manual transfer for the same iOS Dynamite build (59). Close both apps and back up both Documents folders first. Use Files or computer file sharing. Only use an empty EZ library with no scores. Keep the backup until you have checked the move.

Copy the contents of Dynamite’s Documents at the same relative paths to EZ’s Documents. Include `__rena_index_2`, every song folder it references and your own `__rena_mark_store_3` if present. Keep the files at the root, without an extra Documents wrapper. Never replace an existing library or score file. Reopen Offline → Single Play and check a known best for the same difficulty. If the score file is missing there are no records in it to transfer. Matching local data is required. Account scores and score merging are unsupported.

**Import ZIP**, **Scan & Fix** and **Export** leave scores separate. An in-place upgrade signed under the same application identity keeps the existing container. Back it up before updating.

#### Exporting songs

Open **Browse → Export** or **Browse → Files → Export**. Then tap one or more song covers to select them. Tap again to remove a selection. Search and sorting preserve your selections. Songs sharing audio are selected by their index ID. Conflicting or missing IDs are unavailable for export. Back cancels selection. Choose **Save ZIP** and pick a destination in Files. Each song includes the music, cover, preview and every indexed difficulty. If an original index has notes in its I? field, EZ asks before including them. They may contain links or personal details. Cancel if you do not want to include them. A verified archive entry without notes receives a source reference on import. A reference cannot supply missing individual credits. EZ leaves built-in demos and score records out. A large selection produces numbered, independent ZIPs. Import each part separately using **Import ZIP**. One song must fit the size limits on its own.

#### Chart Store

**Browse → Chart Store** lists 1,790 songs. The [EDTA-gif archive](https://github.com/EDTA-gif/dynamite-charts-repository/tree/00f957944b3c1a8187f240f50968443247beaa88/Charts) provides 1,510 songs with 2,136 charts. The [Extras collection](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/charts-v1) provides 280 more listings with 377 difficulty entries. Only the stock tutorial ships with the player.

The catalog works offline. **Covers ON** loads local art or downloads missing previews for visible cards. **Covers OFF** shows artist and charter labels. Confirm **Download** to fetch the chosen song and all its difficulties as unranked. EZ checks each file’s size and SHA-256 and validates the Extras charts before adding them. The original archive uses raw.githubusercontent.com. Extras uses github.com and release-assets.githubusercontent.com over HTTPS. Its server must support range requests. EZ downloads only the requested parts of the release archive.

### Import ZIP

#### The complete chart repository

Select the [matching repository ZIP](https://github.com/EDTA-gif/dynamite-charts-repository/archive/00f957944b3c1a8187f240f50968443247beaa88.zip) alone in Import ZIP. Check **1,510 songs · 2,136 charts** and choose **Import**. Keep the app in front. The 6,666 assets occupy 8.41 GB. Allow extra space for the source ZIP and the temporary copy that Files may make. A fresh device with the ZIP already present should have roughly 18 GB free for the copy and import.

The large ZIP reader follows the bundled snapshot, checks every asset's length, CRC and SHA-256, and reads one song at a time. It accepts single-volume ZIP64 Store or Deflate files up to 12 GB with one index, at most 30,000 entries and a central directory up to 16 MiB. Only the pinned songs enter the library. Extra files such as scores are ignored. For other large archives or a different snapshot, copy the extracted directory into a new subfolder in EZ’s Documents and use **Scan & Fix**. Regular ZIP limits below still apply to community packs.

#### Everyday chart packs

1. Tap **Import ZIP** in Single Play or Browse. On compact screens use **Single Play → More → Import ZIP** or **Browse → Files → Import ZIP**.
2. Choose one or more unopened ZIP files in Files. EZ hides its buttons and grid while Files and confirmation dialogs are open. Cancel, swipe down or tap the dimmed area outside Files to go back. Browse retains its search, filter, sort order and scroll position.
3. Review the title and difficulties or the pack totals. Tap **Import** to add the songs as local, unranked entries. If music or artwork is missing, choose **Import with placeholders** to generate a silent MP3 through the last note with a five-second margin and a black PNG where needed. **Import complete songs only** skips those entries in mixed packs. Missing previews use the song audio. The progress screen has a Cancel button. EZ checks the songs in temporary storage before updating the library. If a song fails validation, the pack is left out of the library. EZ leaves the source ZIP in place.
4. The first added song is selected in Single Play, clearing incompatible native filters if necessary. Tap **Done** to return to the previous page. **Show in Browse** displays songs from this ZIP, including matching songs already in the library. Tap a cover to select a song, or **This ZIP ×** to return to all songs. If the game could not refresh the library, reopen Single Play.

You can retry an interrupted import. EZ checks verified archive IDs against existing IDs, ignoring letter case. A complete match of every file to the bundled GitHub manifest retains the original song ID. Other imports receive a content ID. EZ takes the first 12 bytes of the SHA-256 digest for the decoded music and each XML, joins their lowercase hex strings in music-first, chart-list order, then applies the same digest truncation to that string. It checks the result against the library and this batch. Titles, covers and previews do not affect this fingerprint. When a verified archive song matches a previous local import byte for byte in the same order, EZ keeps the existing ID and skips the extra copy. Older local IDs can still appear as available in the store. Changing the chart data can create a separate entry. Replacing a generated silent track with the real MP3 creates a separate song. Check that it works before removing any unwanted copy with the game’s own controls. If an interrupted import left an unindexed song folder, EZ uses a fresh folder to preserve its contents. An import stops if the song index changes during preparation.

#### Scan & Fix

For charts already copied to Files → On My iPhone or On My iPad → Dynamite EZ, use **Scan & Fix** in Single Play or Browse. EZ looks in its Documents directory up to ten levels deep. Loose discovery skips hidden files and symbolic links. Explicit index entries can name hidden media files. Indexed files are excluded from loose discovery. It recognizes folders, same-name files and ZIPs. Review the totals and choose **Fix & Add**, a placeholder option or Cancel. EZ adds playable copies and leaves the source files in place, so allow room for both. Repeated scans can find the same originals. Scan & Fix skips unrelated ZIPs, malformed songs and ambiguous files, reports the number skipped and shows the first problem. A scan can include more than 100 loose songs within the overall file and size budgets. Read errors during staging, storage failures or a changing index can still cancel a batch. Explicit ZIP imports stay all-or-nothing for validation failures. Duplicate imports are skipped when the chart and music data match. This feature requires a readable index if one exists.

Scan reads nested **__rena_index_2** files, including a full original list with only some song folders present. Copy every difficulty of the songs you want. Missing folders are ignored. If an indexed song is missing a difficulty, its remaining charts stay reserved until you copy all its files and scan again. Without an index, EZ checks unknown levels against the bundled archive using each chart’s SHA-256. A known, unambiguous chart can recover its tier and level, even if its folder has been renamed. A changed or unknown chart may still need explicit difficulty data in the filename or manifest. For existing −1 entries, review the proposed count and confirm **Fix & Add** to update just the missing difficulty fields. The library keeps the same IDs, chart paths, and scores.

#### Supported packages

- Include ZIPs inside a ZIP, or mix them with song folders and flat sets such as `abc.xml`, `abc.mp3` and `abc.jpg`. For multiple difficulties with shared music use names such as `abc_H10.xml` and `abc_G15.xml`. Use a manifest when names are ambiguous.

- A song folder or ZIP root containing `info.json`, MP3 music, a PNG or JPEG cover and one or more playable CMap XML charts. A separate MP3 preview is optional. Without it, the music doubles as the preview. A multi-song ZIP can contain a folder per song.
- A pack containing `__rena_index_2` and the song folders you want to import, including the game's wrapped `.rnx` files. Indexes with a UTF-8 byte order mark are accepted. Metadata takes priority. The confirmation lists files it could not associate with that metadata.
- ZIPs without an index can mix song folders with and without a manifest. EZ looks for gameplay XML, an identifiable music MP3 and a cover. Use names such as `[G15] Title - Artist` for a single chart or `MEGA 12.xml` and `G15.xml` for multiple charts. A manifest gives more reliable titles and levels.
- Common subfolders such as `Audio`, `Assets`, `Maps` and `Charts` can hold a song’s files. Matching ignores case. When files share a name, include the specific relative path in the manifest.

The sample `info.json` layout below pairs the GIGA entry with `GIGA.xml`.

```json
{
  "musicName": "TRICKL4SH 220",
  "musicComposer": "Lite Show Magic",
  "noterName": "Syncable & Satkair",
  "musicFile": "music.mp3",
  "cover": "cover.png",
  "previewFile": "preview.mp3",
  "difficulties": { "GIGA": "15" }
}
```

For ordinary packs use standard ZIP32 with Store or Deflate and no password. Batch limits are 160 MB of selected ZIPs, 240 MB expanded across all layers, three nested ZIP levels, 128 archives, 2,048 entries, 100 songs and 32 charts per song. Individual media and XML limits also apply. The installer checks lane membership, unique note IDs per lane, note type, time, position, positive width and hold links, as well as audio and cover readability. Nested ZIPs and the files inside them both count against the expanded limit. Playability still depends on the game. For the community index format see the [archive import guide](https://github.com/EDTA-gif/dynamite-charts-repository/blob/main/Custom_Import_Tutorial_EN.md). For playable XML see the [DyNode export guide](https://dyn.iorinn.moe/guide/export.html).

### Timing

Leave Flow or Scroll factor at **1.00×** and Judgment or Window at **100%** for the usual settings. Keep flow and Keep timing start enabled in Practice, so you can change the song speed without multiplying or dividing either setting. Practice and Custom both use your Single Play speed as the baseline. For example, a Single Play speed of 1.30 and a Custom scroll factor of 1.50× give a scroll speed of 1.95.

Chart offsets stay in song milliseconds. The player calibration and native delay stay in real milliseconds as the song rate changes. Rendering and judgment read the same single-precision clock. Only Practice skips the trailing miss animation for a finished hold. Native hit effects and judgment remain in place.

In Practice both compensation switches start on. At 0.5× music and default settings, the target reading speed matches your Single Play speed and the real-time targets for Perfect and Good are ±65 and ±165 milliseconds. Turn off Keep timing for chart-relative windows (twice as long at half speed). Turn off Keep flow for movement proportional to music speed. Each slider multiplies the chosen baseline. The readout is a target calculated from the native thresholds. Actual input also depends on device latency, frame rate and Dynamite’s original gameplay logic.

### Implementation

For a local build, see [BUILD.md](BUILD.md). The iOS add-on uses Dynamite’s own play scene, note instances, button handling, effects and scoring display. It supplies a variable-rate audio track and maps the play clock and note timestamps to the same time scale. The display clock interpolates between audio reports, and the game requests up to 120 Hz during practice. iPadOS determines the actual refresh rate. The chart preview pauses judgment and moves the existing notes into their new positions. At Custom song end the audio completion callback protects against a zeroed playback position. EZ keeps PlayView alive while loading the native result scene and supplies a readable copy of the selected cover for the background effect. This is specific to build 59. Private app data and the game package are excluded from this source archive.
