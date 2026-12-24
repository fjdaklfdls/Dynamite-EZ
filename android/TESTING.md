# Android 1.1.0-alpha.20 · Song selection

ARM64 build 11020 for org.dynamiteez.android, based on alpha.19. Checked on a host PC and on an Android 15 emulator, which translates ARM64 code on an x86-64 PC. No physical phone or tablet was used. Sections below describe the versions in their headings. Several of those were local builds that were never published.

## Two songs switching back and forth

The game starts a new selection request in every frame until the tapped song is shown. After two frames each request highlights its own song again, so two quick taps can swap forever.

- **Reproduced on the emulator with alpha.19.** After two rows were tapped with two fingers, the untouched list kept switching between them in 16 screenshots over 7.6 s. It happened within the first 12 attempts.
- **Fixed in alpha.20.** 108 of the same taps, 36 of them on the released APK, came to rest with the highlighted song on screen. So did picks in Browse followed at once by a tap in the list, taps followed by a Browse pick, changes of order, and opening Options or Ranking.
- `test_selection.py` runs the player's own list, request and update code from the APK beside the original player. 42 single choices show the same song in the same frame. 180 quick tap patterns and 120 random bursts end on the last choice, with slow and missing covers, category changes, empty lists, and leaving and returning. The same test reproduces the loop in the original player and in alpha.19. Undoing any one of the seven changes to the player makes it fail.
- For up to about 0.2 s after a pick the game scrolls the list to the new row. A tap in that moment selects the row under the finger, which may have moved.

## Found on the emulator and fixed

- **Ranking without an answer** showed the game's sample row with an invented name and score. Alpha.19 looked for that row under the wrong field name, and its test used the same wrong name. The row is now hidden and **Not Played** remains. `test_ranking.py` compares the names and offsets with the player's own metadata.
- **Android Back** did not reach EZ in More, Browse, Practice or Custom, because the player consumes the key. EZ now takes it first on its own screens. `view_tests.py` covers every screen, work in progress, rounds, results and a canceled gesture. The test failed before the change.

## Also checked on the emulator

- Updates from alpha.9 to alpha.19 and from alpha.19 to this version. All 20 library files, including the song index and the game's settings file, stayed identical. The second update also left every saved preference unchanged.
- Ranking without a connection, closed with its arrow and with Android Back.
- Note width at 1.25× and Reset, Practice with seeking and Back, a full Custom round at 2.00× through the results page, the start and pause of a Normal round, and reopening the app.
- A missing and a damaged cover. Nothing crashed. Screen for screen, alpha.20 behaves like alpha.19 here. A damaged cover can block the songs picked next, as in the original player.

## Still to verify on a phone

- Frame rate, audio latency and offset feel. The emulator says nothing about them.
- Selection in a large library, and the older checks listed under alpha.19.
- Back with the on-screen keyboard open in Browse. It should close the keyboard first. The emulator tools replace the keyboard, so this could not be tried.
- Records that arrive in Ranking with a connection and an account. These are covered on the host only.
- An update of the public alpha.6 on a device. The signing certificate and package name match.

# Android 1.1.0-alpha.19 · iOS parity, note width and Ranking

Private ARM64 build 11019 for org.dynamiteez.android, based on alpha.18. All checks ran on a host PC. No phone, tablet or emulator was used and nothing was published. [PARITY.md](PARITY.md) lists each feature. Earlier sections below describe the versions named in their headings.

## Ranking

The iOS report also applied to Android. `test_ranking.py` runs the player's own panel, coroutines, wait condition and failed-request callback from the signed APK. After a failed request the wait never ends, the panel with the Back arrow never arrives and Back is ignored. With EZ's code working on the same objects, the test covers no connection, Android Back during the wait, a silent server, records that arrive late, reopening, and normal answers. With normal answers EZ changes no byte of the list. The screen test confirms that Android Back reaches EZ, the toolbar hides and returns, and the message appears once.

## Note width

`test_note_width.py` runs the 15 changed instructions from the signed APK beside the original player at two load addresses.

- At 1.00× every register, flag and vector lane the player uses is identical. The registers EZ borrows are proven unused afterwards.
- For all 39 settings, the drawn head, tail, both hold caps, rail offset, rail width, fill, collider and beam equal the player's own final value times the scale. That is after its minimum sizes and fixed gaps. The vertical inset is unchanged.
- 4,680 touches just inside and just outside both edges, for new touches, holds in progress and new holds or slides. The reach is scale × (half the width + 0.30). The center always counts. Position, width and every other stored note field are unchanged.
- The scale is read once when a chart loads. Defaults, invalid values, tutorials, online rooms and assessments give 1.00×.
- Saving, relaunch, Reset and invalid saved values are covered in `playback_tests.py` and on the real slider in `view_tests.py`.

## Screens

`view_tests.py` opens the production screens with Android 8.0 and 15 view classes at five sizes, from 568 × 320 to 1280 × 800. It checks 106 screens and 916 labels per version for clipped text, overlaps and controls off screen, and treats any logged app warning as a failure. This found two faults, both fixed here: **Best ACC** lost its percent sign on common phones, and long song titles were cut off on the Custom results fallback. The native game picture is not part of these tests.

## Library, store and offsets

- `import_tests.py`: 1,510 catalog songs, 280 Extras with 377 maps, source labels, favorites, sorting, filters, repository parsing and limits, downloads, imports and exports. It also passes without the optional archive.
- `review_menu.py`: offset choices, the background library check with restart, changed files and heat, and accuracy records.
- `hybrid_test.c`, `estimator_path.py`, `transport_test.py`, `test_offset_clock.py`: detector, saved states, and offset and speed arithmetic.
- `test_engine.py`, `test_renderer.py`, `test_progress.py`, `test_startup.py`: score guards, unchanged rendering decisions, progress and the start of the signed library.

## Still to verify on a device

- Note width by eye and by touch at 0.10×, 0.50×, 1.50× and 2.00×, with chords, both side lanes, long holds and slides. Wide notes overlap in dense charts.
- Ranking in airplane mode, in the game's Offline mode with a connection, and signed in.
- Offset feel in Practice and Custom now that the 200 ms allowance is gone. Physical output latency was not measured.
- Scrolling with covers, the background check's effect on battery and heat, the keyboard in the GitHub sources sheet, and TalkBack.
- Adding a real GitHub repository. Its formats were tested with local data only.

# Android 1.1.0-alpha.18 · Private display tests

Version 11018. Based on private alpha.17 with the local scrolling changes. No update to the publicly available build.

## Verification scope

- The Android 15 display harness previously reproduced the original camera issue in both the stock ARM64 player and EZ. Opening a song at 1200 × 900 and widening it to 2000 × 900 left 1061 px between judgment lines instead of 1414. With a resize-triggered camera refit, all six view sizes and the reverse transition matched the expected dimensions. This was a temporary test package. The signed alpha.18 package was checked on the host, without a new emulator or physical phone installation.
- The compiled FPS layout test covers 435,060 combinations, including status bar insets, asymmetrical cutouts, full-screen and tablet layouts. The counter does not write a Unity margin. An additional 145,020 Practice layout checks cover timing controls and the native continue target.
- tests/test_credit.py reopens the original and rebuilt UnityFS bundles with UnityPy. Of 35 decompressed entries, only level5 changes. In that scene only the Noter parent width and the two matching text layers change. Both use best fit 11–18, wrap and vertical truncation. The label ends at x590, clear of score text around x610. Metadata and export do not change. Rerun with Python, UnityPy, lz4 and the original and rebuilt APK paths as arguments.
- tests/cover_motion.py replays a 539-song collection, flings, scrollbar drags and cancellation under delayed reads. The APK uses the guarded artwork queue for Browse and Store. The host replay does not measure actual rendering speed.
- Host regressions cover ARM64 startup, rendering, timing, score protection, offset preferences, playback, transport, imports and Store status. Run the test scripts with the Android SDK, NDK, JSON_JAR and JDK configuration in README.md. The root catalog contains 1,510 songs and Extras contains 280.
- Device follow-up should include actual window changes during gameplay, pauses and resume, touch input, the compact counter with a notch and long credits in multiple character sets. The complete signed APK has not been measured for latency, auto-fit font quality or physical-device behavior.

# Android 1.1.0-alpha.17 · Resizable landscape window

Private ARM64 build 11017 for org.dynamiteez.android. The Android activity now accepts window resizing. It still requests landscape and full-screen rendering, with separate safe insets for EZ controls. There is no fixed 4:3 ratio in the manifest. The result on the reporting player's device remains unconfirmed.

## Evidence

- The supplied ARM64 player, alpha.6 and alpha.16 each declared a non-resizable activity. The public alpha.6 also omitted the original full-surface Unity setting. This caused measurable shrinkage in earlier Android 15 captures. Alpha.9 restored that setting.
- Remeasuring the bottom judgment line in twelve saved frames at four resolutions confirmed the original and alpha.9 widths matched. At 1280 × 582 the original and alpha.9 both used 1034 px. Alpha.6 used 966 px, with 39 px of height lost at the top. The earlier captures establish a size difference. They do not reproduce a forced 4:3 window.
- The only APK payload change from alpha.16 is AndroidManifest.xml. The Unity engine and scene data, renderer, controls, game input and chart databases are unchanged. The native player still determines the playfield inside the window.
- Host checks include the compiled activity policy, update signature, clean rebuild, layout regressions, gameplay timing, score guards and library tests. To check an APK, set ANDROID_HOME and run `python android/tests/display_policy.py path/to/app.apk`.

## Still to verify on Android

Install as an update. With the FPS counter off, capture the title screen, Single Play and an active chart at the full display resolution. Try a wide phone, a 4:3 tablet and a resizable window. Check both landscape orientations, window changes, cutouts, the Browse keyboard, side-lane input and pause controls. Check the counter separately. No live Android test of this build has been performed.

# Android 1.1.0-alpha.16 · Extended Search (Beta)

Private ARM64 build 11016 for org.dynamiteez.android. All checks ran on a host PC. No installation or publication took place. Earlier sections below describe the versions named in their headings.

## Behavior

Extended Search starts off, including on upgrade from alpha.15. Auto Offset retains its existing switch, standard ±210 ms estimates and explicit choices. The beta has a separate preference and stores separate estimates, saved zeros and selected suggestions per chart. The Auto Offset switch controls both searches. Turning it off bypasses either search while leaving all manual offsets in place.

The beta compares the standard result with a wider peak up to ±420 ms. An outside peak must win by a margin, agree across at least three sections and pass the neighboring-bar comparison. A wider correction always carries a Low confidence label. Both searches apply corrections at the next start. A running attempt keeps its original snapshot.

## Host verification

- The C and Java tests cover all 841 guesses in the wider range, separate settings and defaults, stale callbacks, switching back and forth during a decode, resetting a choice and relaunch. A simulated menu exercised the production button handlers and checked vertical spacing at 5,501 layout scales. Actual Android fonts and touch behavior still need a device check.
- The production Java decoder loop and JNI detector processed synthetic stereo PCM16 supplied by test doubles. The beta matched ±256, ±320 and ±420 ms exactly on six irregular fixtures. In a deliberately repetitive test, a −420 ms shift produced +62 ms in both searches because most beats were 482 ms apart. Use the beta with care on repetitive music. These tests do not measure accuracy on real songs.
- The signed Normal clock ran 10,092 ARM64 frames and 30,276 local offset reads at two load addresses. Its unresolved marker moved from 256 to 512, keeping +256 ms stable during play. A separate host probe ran 14,400 Practice and Custom clock checks in the signed package with live and seek samples, 36 rates, four judgment windows and ten offset combinations. Field access and the Auto Offset response were simulated. The global Options offset still uses real time.
- ARM64 probes covered five score guards, eight timing sites, invalid song identities and excluded modes. Playback tests covered 1,296 rate transitions, 144 pitch, speed and mode combinations, 48,600 clock samples, loops, retries and progress. Import tests passed with and without the optional archive of 280 extra songs and 377 maps.
- APK v2/v3 signatures, package ID, signing identity, 16 KiB alignment and all 42 APK entry contents were checked against a clean source rebuild. Compared with alpha.15, only the manifest, overlay DEX and two ARM64 libraries changed outside the signature files. The only two bytes changed in libil2cpp.so encode the new Normal timing marker.

## Device follow-up

Try a chart with a known large offset. Verify that the beta starts off, compare results with it on and off, save a zero in one search and reopen EZ. Check the same difficulty in Normal, Practice and Custom after a retry, seek and loop. Check timing by ear using the same audio output. Speaker, Bluetooth and display latency remain unmeasured.

# Android 1.1.0-alpha.15 · Per-chart offsets at different song speeds

Private ARM64 build 11015 for org.dynamiteez.android. The changes are confined to Practice and Custom. No song data, settings or scores are migrated. The installed player's library and timing settings remain in its own storage. The following sections for earlier versions describe those builds.

## What changed

The game stores the manual offset for each chart in DynamiteExtraOffset. Alpha.14 applied that value to the fixed real-time delay. In alpha.15, the authored timing, automatic estimate and manual per-chart value all use source-song milliseconds. Only the global Options calibration and the original 200 ms baseline stay fixed in real time. The timeCur value sent to Unity includes a compensating addition because Unity then subtracts the stored chart offset in CurrentTimeMillis. Previews, jumps and playback use the same clock. The original Normal path stays at 1×. The detector, its ±210 ms search range and saved estimates are unchanged.

## Verification

The checks ran on a PC with simulated inputs. They do not measure Android speaker, display or touch latency. No APK was installed or published.

- A local ARM64 comparison executed the offset reads, seek and live clock writes from the signed alpha.14 and alpha.15 packages and the game's CurrentTimeMillis. Stubs supplied field access, Auto Offset results and thread storage. The 8,640 writer and reader checks per build used all 36 speeds, four judgment windows and six offset combinations, including backward jumps. A +40 ms per-chart adjustment in alpha.14 added 40 ms at every speed. In alpha.15 it added 160, 80, 40 and 20 ms at 0.25×, 0.5×, 1× and 2× respectively. The global +40 ms adjustment always added 40 ms on both builds.
- From the extracted source, use the build environment and test commands below. The ARM64 transport test covers 170,748 window, flow and offset cases and checks manual, global and automatic adjustments independently. The hybrid test varies speed, window and lock settings. The signed Normal clock test now checks 15,156 reads of the game's own CurrentTimeMillis with −40, 0 and +40 ms local adjustments across 5,052 frames and two load addresses.
- Playback tests cover 1,296 speed transitions, 144 speed, pitch and mode combinations, 48,600 synthetic clock samples, Practice loop and seek, Aether Crest progress and Custom retry. The remaining tests cover the existing estimator, menu and saved choices, Unity initialization, judgments and score protection, renderer, Store imports and repeated imports. All 280 extra songs and 377 maps passed the optional local archive check.
- The signed package and clean source rebuild use the same package ID and signing certificate as alpha.14. Only the manifest and libez.so changed outside the signature files. All 42 APK entries match the clean rebuild by content. ZIP timestamps may differ.

## Hardware follow-up

Try a known song with the same output device throughout. Set a nonzero offset for that chart, leave Options at zero and compare 0.5×, 1× and 2× in Practice and Custom, including a seek and a loop. Then reset the chart adjustment and repeat with the same value in Options. Verify that only the chart adjustment changes with speed. Check Normal once at 1× and return both controls to their original values.

# Android 1.1.0-alpha.14 · Ending hits, chords and Best Guess

Private build 11014 for org.dynamiteez.android, ARM64. The checks below ran on the host. No installation or publication. Physical Android playback, device-specific MP3 trimming, font rendering, touch targets and session transitions still need a device check.

## Android behavior

The existing Auto Offset switch starts off. Enabling it applies all estimates on the next start for that difficulty. Auto and Offset Review corrections remain within ±80 ms. A low-confidence Best Guess can range from −210 ms to +210 ms. The player can save zero for a specific Review or nonzero Best Guess, restore its original value, or clear the saved choice and measure again. When the track has no usable beat, the menu explains why the Low confidence value stays at zero. Decoder failure displays Unavailable and can be retried.

A worker reads the selected CMap and music through the game's local library. MediaExtractor and MediaCodec supply up to five minutes of mono or stereo 16-bit PCM. The temporary MP3 is removed after analysis. No playback, microphone, network or taps are used. The Java reader keeps simultaneous note heads from each lane and omits hold tails. The native estimator groups nearby events, counts up to four voices within 2 ms, and looks for a distinct last attack that fades without another comparable hit. Closely spaced rolls, dense chains and busy endings receive less weight. A truncated song cannot get the closing-hit boost. Clear matches still require at least 40 distinct attacks over eight seconds. Shorter charts can yield Best Guess.

The preference key combines the music and chart paths, file sizes and modification times. Explicit choices from earlier versions remain active. Older automatic results, unanswered Review values and previous No match entries are rechecked once per chart. A replacement with identical size and timestamp may need Analyze again. A cancelled request or stale file identity cannot overwrite a saved choice.

Normal snapshots the correction on the first running Unity clock update for the scene. Practice and Custom snapshot it at attempt initialization. Unrelated modes, missing rows and mismatched songs use zero. Manual offsets and score protections are unchanged. Source-time corrections scale with song speed. Device delays remain in real milliseconds.

## Host checks

Use the README build environment plus Python with Zig 0.13 (ziglang), Unicorn and pyelftools. Set JSON_JAR to an org.json runtime JAR. The commands below assume the source archive root. The new tests and all existing suites were run on the working sources and on a fresh extraction of the rebuilt package.

- `cc -O2 -UNDEBUG -std=c11 -I android/native -I . android/tests/hybrid_test.c -lm -o hybrid_test`, then run hybrid_test. Keep assertions enabled. Zig cc can define NDEBUG at -O2. Checks cover sample rates, shuffled chords, hold tails, one-note boundaries, ambiguity, drift, silence, malformed inputs, all 421 low-confidence values, migration, repeated explicit choices and speed scaling.
- `python android/tests/estimator_path.py` compiles the production Java and JNI/C sources for the host. Test doubles supply opposite-polarity, 8 kHz stereo PCM16 using alternating direct and heap buffers at nonzero byte offsets. A periodic +35 ms rhythm, a 12-event −38 ms song, ±104 ms and ±210 ms cases, an ordinary −35 ms song, a zero estimate and silence all passed. Alpha.13 returned No match for the periodic, 12-event and ±104 ms examples.
- `python android/tests/import_tests.py` checks CMap extraction, 161 old automatic values, 160 old Review values, legacy No match, 640 explicit Review changes, 421 Best Guess values, 840 explicit Best Guess changes, cancellation, stale replies and file replacement. The same test covers library, startup, frame targets and 72,510 FPS layouts. Runs include one with EZ_EXTRAS pointing to the private 280-song pack and one without it.
- `python android/tests/review_menu.py` exercises toolbar, More and menu callbacks with simulated views and settings. Checks include signed labels, saved zeros, toggling, relaunch, substitution of a different difficulty, neutral zero, reset and late replies. A separate font-width estimate covered two toolbar widths, five bold fonts and 17 density settings.
- `python android/tests/test_startup.py CANDIDATE.apk` checks the ARM64 bridge at two load addresses, deferred startup, JNI exports, two difficulty snapshots sharing music, ±210 accepted, ±211 rejected, mismatched IDs and excluded modes.
- `python android/tests/test_offset_clock.py CANDIDATE.apk` checks all 421 corrections with and without a callback, at two load addresses, for 5,052 Normal frame checks. It covers new scenes, snapshot stability and manual delay.
- `python android/tests/transport_test.py` covers 170,748 window and flow combinations on ARM64 with additional checks at the ±210 ms limits. `python android/tests/playback_tests.py` covers 144 speed/mode/pitch combinations, 1,296 speed transitions, 48,600 synthetic clock samples and 145,020 Practice and Custom layouts.
- `python android/tests/song_length_test.py`, `python android/tests/test_progress.py CANDIDATE.apk`, `python android/tests/test_engine.py ORIGINAL.apk CANDIDATE.apk`, `python android/tests/test_renderer.py ORIGINAL.apk CANDIDATE.apk` and `python android/tests/verify_measurements.py` check song endings, score guards, dimming, 22,032 renderer comparisons and earlier timing measurements. No new frame-rate measurements were taken.

## Cross-platform comparison

A separate local run compared the Android PCM16 path and the matching iOS C core using the same decoded audio normalized to floats. Their encoded outcomes agreed on all 409 cases. Android feed blocks varied among 1,024, 1,931 and 4,096 frames. The reference used 4,096 frames. The 67 original chart pairs produced 30 Auto, 19 Review and 18 Best Guess values. Each of the 132 deliberate ±40 ms changes was recovered within 4 ms, with 102 exact. Helios gave +47 ms, Hemisphere +27 ms and Aether Crest [1/2] −58 ms on the PC-decoded material.

Of 210 deliberately mismatched pairings, 209 returned Best Guess and one returned Review. Weak guesses can be wrong and will apply with Auto Offset enabled. Verify by ear and select Use 0 ms for this chart if necessary. Relative shift recovery cannot establish the correct absolute offset. This test cannot measure Bluetooth, speaker or touch latency. No chart media are included in the source archive.

The signed package passed v2/v3 signature and 16 KiB ZIP alignment checks. It uses the same Android package and signing certificate as alpha.13, with a newer version code. Outside signing files only AndroidManifest.xml, classes2.dex and libez.so changed. A clean rebuild matched each APK entry by content. ZIP timestamps may differ.

## Suggested hardware checks

1. Update over alpha.13. Verify that an existing explicit zero and previously saved suggestion remain in place and that a former No match reanalyzes once.
2. Tap a low-confidence nonzero estimate, save zero, switch difficulties and restart. Confirm the arrow to zero, then restore the original estimate.
3. Try Normal, Practice and Custom at different speeds. Pause, seek, loop and retry. Confirm the running chart never changes timing mid-attempt and only Normal saves scores.
4. Try a chart with a silent placeholder and a file with a decoder error. Check for a neutral zero and a retriable Unavailable, respectively.

# Android 1.1.0-alpha.11 · Song progress

Private ARM64 build 11011 for org.dynamiteez.android. Local host tests only. No install, device run, publication or changes to existing data. Older sections describe previous builds.

## What the evidence shows

Both Aether Crest entries use the same 2,796,152-byte track, SHA-256 859ac61774a3ef6816231dbfb05ca06594ce65eb890daf93d00c557a113bc435. The Info frame advertises 64 kbps. The music uses 128 kbps. Dividing the file size by the first bitrate gives about 349.5 seconds. FFmpeg decoded 174.707 seconds, with the last [1/2] note at about 172.17 seconds before offsets. A 349.5-second total puts the bar near halfway at the end. Android devices may already parse this track correctly. We reproduced the calculation and injected the wrong duration in tests. Actual Unity and Android decoder readings on the reporting device are unknown.

## Android changes

- Normal Single Play and AUTO keep Unity's decoding and result flow. Build 81 reads AudioSource.time and AudioClip.length for the bar. TimeControlSystem separately tests AudioSource.isPlaying and starts the end animation. The ARM64 addition checks the game's temporary file after set_clip and before deletion. If Unity overstates a complete stream by more than 200 ms, the bar and total use the duration of all encoded frames, 174.759 s for Aether Crest. If the unpaused source clock reaches that upper bound while the clip is overlong, EZ calls AudioSource.Stop and lets the existing end check proceed. There is no wall timer or last-note cutoff. Short estimates, ordinary durations, unreadable paths, incomplete scans and non-Single Play modes keep the stock behavior. The override resets on every clip load.
- Practice and Custom count complete frames, account for Info/Xing and recognized LAME or Lavc delay and padding, and keep source time independent of speed and pitch. If the MediaPlayer probe differs by more than 200 ms, a worker tries MediaExtractor and MediaCodec to make a seekable 16-bit PCM cache of up to 256 MiB. An unsupported format, bad length or insufficient space falls back to the temporary MP3 with measured timing. In this fallback, an advancing Android media clock more than 250 ms past a verified length can finish an overlong track. Vendor-specific seek accuracy may still vary.
- A seek immediately before EOF stays inside the song. A missed completion callback can recover only after verified final-frame progress, a grace period and a stopped MediaPlayer. A mid-song stall still goes to pause for retry. Custom keeps the final sample through Back or backgrounding. Practice repeats. The normal score logic, special-mode save guards, offsets and timing rules stay in place.

## Host checks

Run from the extracted source root using the README build environment and Python Unicorn. Set EZ_EXTRAS to the optional private chart archive directory for the complete scanner and Store runs.

- `python android/tests/song_length_test.py` executed the NDK-built parser on ARM64 with constant and variable bitrate, MPEG 1/2/2.5, padding, tags and corrupt input. All 280 Extras listings covered 263 distinct full tracks. A separate FFmpeg decode comparison on the host found a maximum difference of 32 ms for the 261 recognized streams. Butterfly Specimen has leading data after ID3. Sphalerite has an unexpected tail. Both retain the player estimate. No media is in the source archive.
- `python android/tests/test_progress.py CANDIDATE.apk` executed the signed APK's ARM64 load, bar, total and end branches at two load addresses with controlled Unity calls. Checked accurate and inflated lengths, early natural stop, advancing beyond real audio, reload and missing callback registration.
- `python android/tests/playback_tests.py` used controlled framework and Unity callbacks against the production Java. Passed all 144 Practice/Custom, speed and pitch combinations from 0.25× to 2.00×, 1,296 transitions, 48,600 clock samples and 145,020 control layouts. Also covered PCM cache selection and data, seeks, EOF, loops, retries and interruption. Android codec calls were simulated.
- `python android/tests/transport_test.py` passed 170,748 offset, window and scroll cases, 1,296 reset decisions and 60/90/120 Hz clocks. `python android/tests/test_engine.py ORIGINAL.apk CANDIDATE.apk` and `python android/tests/test_renderer.py ORIGINAL.apk CANDIDATE.apk` passed eight timing sites, five score guards, four engine calls, dim and 22,032 renderer comparisons.
- `python android/tests/import_tests.py` covered import, library, Store, startup and frame targets with and without Extras. All 280 optional listings and 377 maps passed. `python android/tests/verify_measurements.py` rechecked prior measurements. No new frame rate measurements were taken.
- APK v2 and v3 signatures and 16 KiB ZIP alignment passed. The application ID and signing certificate match alpha.10, with a higher version code. Changes in the package are confined to the manifest, overlay DEX, libez.so, libil2cpp.so and signature records. The stock DEX, libunity.so, game media, all other assets and both Store catalogs are byte-identical to alpha.10.

## Device verification still needed

Update over alpha.10 on an ARM64 Android device. Check existing songs, scores, offsets and settings. Play Aether Crest [1/2] and [2/2] through the end in Normal and AUTO, then a control track, and check saved results. In Custom try 0.25×, 1.00×, 1.35× and 2.00× with both pitch choices and Retry. Confirm a single results transition with no saved score. In Practice seek near 87.35 and 172 seconds, set A–B near the end, clear it and confirm full-song repeat. Check pitch by ear, progress against audio, pause/Continue, near-end Back and interruptions on hardware. Android playback, graphics, real audio quality and data retention remain unverified.

# Android 1.1.0-alpha.10 · Playback timing and pitch

Private ARM64 candidate for org.dynamiteez.android, version code 11010. Host checks only. The alpha.9 archive, its extracted test copy and the active source matched byte for byte across 131 files before the changes. Earlier test reports below describe their original builds.

## What changed

In the alpha.9 Java code a speed change between the Unity job and its UI reply could start the chart at 1.35× and the player at 0.50×. A host harness reproduced this ordering. It also delivered a simulated old seek callback to a replacement listener and injected a 110 s sample after a 52 s seek. Alpha.9 accepted both. Such a forward jump can pin the monotonic chart clock until the song catches up. These controlled inputs demonstrate code paths. They do not establish how often a phone returns stale data or measure the iPad timing effect on Android.

Practice and Custom now freeze the requested controls together. A fresh player is configured before asynchronous preparation because [setting a positive speed on a prepared Android player](https://developer.android.com/reference/android/media/MediaPlayer#setPlaybackParams(android.media.PlaybackParams)) can start it. The player seeks using SEEK_CLOSEST and waits for the matching Unity reply. All playback calls run on the UI looper. A separate duration probe stays on the worker. Only the active player can supply samples or signal completion. The chart waits for progress, rejects backwards or implausibly distant positions and accounts for delivery time to Unity. A missing setup callback after 10 seconds or a stalled clock after 2 seconds returns to pause for retry. Neither watchdog adds a startup delay.

Both modes offer 36 speeds from 0.25× through 2.00×. The [PlaybackParams](https://developer.android.com/reference/android/media/PlaybackParams) pitch factor is 1 with Keep pitch ON and equals the song speed with it OFF. Each mode defaults to ON independently for the session. EZ requests failure on unsupported combinations and checks the reported speed and pitch when the clock advances. The pitch choice alone does not rebuild judgments. A plain resume preserves the attempt. A seek, changed timing settings, Restart A, a loop or Retry rebuilds it. Practice retains its original repeat behavior. Custom retains its results tail and protects completion through backgrounding.

## Host verification

Run from the source archive root with the build environment in README.md. The ARM64 tests use Python Unicorn. The library suite needs JSON_JAR and optionally EZ_EXTRAS.

- `python android/tests/playback_tests.py` compiled the production Java code and used controlled Android, UI and Unity callbacks. All 1,296 previous/target speed pairs and all 144 mode, pitch and speed combinations passed. Checks covered preparation, canceled and duplicate callbacks, stale and repeated samples, resume, A–B, both EOF paths, retries, unsupported settings, stalls, 48,600 simulated position samples at 60/90/120 Hz and 145,020 layout cases. Geometry checks cover control bounds and spacing. They do not render Android fonts.
- `python android/tests/transport_test.py` executed the NDK-compiled ARM64 settings, reset and clock helpers. All 1,296 speed reset decisions and 170,748 combinations of song speed, window, scroll and offsets passed. The 200 ms baseline, chart and manual offset math, judgment thresholds and window/scroll ranges are unchanged.
- `python android/tests/import_tests.py` passed with and without the local Extras archive. All 280 listings and 377 maps passed repeat-install, integrity and ownership checks. Download validation, library recovery, frame targets and the existing 72,510 FPS placements passed. `python android/tests/verify_measurements.py` rechecked the archived frame summaries.
- `python android/tests/test_engine.py ORIGINAL.apk CANDIDATE.apk` and `python android/tests/test_renderer.py ORIGINAL.apk CANDIDATE.apk` checked eight timing sites, five score guards, four engine calls, 100% dim and 22,032 renderer decisions. The earlier search and playfield fixes remain in place.
- The candidate has the same application ID and signing certificate as alpha.9, with a higher version code. Signature verification and 16 KiB ZIP alignment passed. Only the manifest, overlay DEX, libez.so and signature entries changed from alpha.9. The original DEX, Unity libraries, normal game assets and both catalogs match. The source ZIP excludes the player, output binaries, signing files and chart archives.

## Checks still needed on Android

1. Install over alpha.9 without uninstalling. Check the existing library, offsets, scores, Store, keyboard and playfield. Confirm normal Single Play still works.
2. On Hemisphere TERA 14, compare a fresh start near 52 seconds with repeated pauses, scrubs, speed changes, Restart A and short A–B loops. Try 0.25×, 0.50×, 1.00×, 1.35× and 2.00× in both pitch modes. Check for pre-seek audio, early note movement, jumps and loop gaps.
3. Compare pitch by ear or with a recorded tone. With Keep pitch OFF, a 440 Hz tone should become 110 Hz at 0.25×, 220 Hz at 0.50× and 880 Hz at 2.00×. Check stability, latency and artifacts on real hardware. No Android audio was captured or heard during host tests.
4. Check pause and Continue with a live combo. Background during a seek and near the final note. Confirm Custom reaches results once, shows pitch and the save warning, keeps its settings on Retry and leaves saved scores untouched. Check controls and text on narrow displays with FPS on and off.

# Android 1.1.0-alpha.9 · Playfield and search

Local ARM64 test build. The public Android download is unchanged.

## Gameplay measurements

The EZ Android manifest omitted the original player's `unity.render-outside-safearea=true`. The top system bar occupied part of Unity's surface even with the FPS counter disabled. Restoring the original setting lets Unity use the full display again. EZ controls continue to respect their own system insets.

The table shows pixels between the centers of the left and right judgment lines after the opening animation. All captures use normal Single Play on Helios TERA 18, with the FPS counter off. Original means the unmodified ARM64 player used to build EZ. Measurements come from Android 15 emulators with ARM64 translation.

| Display | Density | Original | Public alpha.6 | Local alpha.9 | Original and alpha.9 canvas |
|---|---:|---:|---:|---:|---:|
| 1280 × 582 | 260 | 914 | 854 | 914 | 1034 × 582 |
| 2400 × 1080 | 440 | 1697 | 1593 | 1697 | 1920 × 1080 |
| 1600 × 900 | 320 | 1414 | 1339 | 1414 | 1600 × 900 |
| 1920 × 1200 | 320 | 1697 | 1697 | 1697 | 1920 × 1080 |

The bottom line and both side lines matched the original at all four sizes. On the tablet, the old canvas was displaced downward by 24 px. The supplied 1280 × 582 reference shows a different chart and approximately 920 px between lines, with a similar 1034 × 582 canvas. Alpha.8 reproduced the alpha.6 size on the 1280 × 582 profile.

The optional upper-left FPS counter still reserves space on displays without a suitable margin. At 1600 × 900 with the counter enabled, the surface was 1600 × 864 with 1358 px between lines. Switch it off for the largest field. The counter used the existing side margin at 1280 × 582 on alpha.6.

## Search regression

With three-button navigation, the keyboard exposes the side navigation bar. In alpha.6 that inset triggered a rebuild of the whole catalog. The app dismissed the keyboard and replaced the active EditText. Alpha.9 repositions the existing container during editing to preserve the input connection, selection and composing text.

- Tested Browse and Chart Store with Android's three-button and gesture navigation. Open, type Helios, check filtering, dismiss, reopen and clear all passed.
- Tested Chart Store with the FPS counter on at 1600 × 900. Tapping the Gboard keys for helios returned both installed versions. The keyboard stayed visible until the Search key was pressed. The query and results remained visible.
- Regression script for an emulator with Helios in a blank Browse or Store search field and a software keyboard enabled — `python android/tests/search_ime.py --serial emulator-5554`. Use the device's actual serial.
- Import, download validation, duplicate detection, recovery, Extras (280 listings and 377 maps), 26 frame target cases and 72,510 counter layout checks passed. The original DEX, Unity and native libraries, catalog and game assets match alpha.8. Only the manifest, EZ Java bytecode and signature files differ in the APK.

Physical phones, vendor keyboards, cutouts and Chinese IME composition are unverified. Some emulator cold starts stalled at the intro or needed a return from Home after changing the emulated resolution. A system bar also lingered over one launch until returning from Home. These observations have not been confirmed on a phone.

# Android 1.1.0-alpha.8 · Downloadable Extras

The 88,325,265-byte local ARM64 APK embeds catalog metadata. Its only stock chart content is BuiltInSets/001, the original tutorial. The original player's libraries, engine assets, primary DEX and EDTA-gif catalog are unchanged from alpha.6. The app now checks Android's network state to report offline downloads promptly. Android and iOS use the same [public chart archive](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/charts-v1).

## Collection and credits

- The three source folders contained 302 ZIP filenames. A single package contained two manifests. There were 280 distinct song versions, 20 duplicate records, and three unreadable packages. The resulting catalog lists 377 difficulties and 371 distinct XML charts. Music and ordered XML content determine each ID. Titles alone never establish ownership.
- **Dynamite-Explode** supplied 114 versions, **Dynamite-Explode-QQ** supplied 80 and **QQ-exp** supplied 96. Ten versions are credited to two sources. The [public credits](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/charts-v1/Chart-Credits.csv) include missing credits as an em dash. The private import report identifies the original ZIPs.
- **LEVATEiN** and **天狗の落とし文** were HTML access-denied pages. **From Nought MEGA 13** ended in the middle of its preview, before the XML. The intact MEGA 14 version is available.
- **428 Dance Showcase** and **nyabo.exe [1/2]** have unknown GIGA levels. The generator used 17 explicit hashes to recognize manifest-less archives. It used the available MP3 in Over Time, converted one Ogg song and one MP4 preview to MP3 and one WebP cover to PNG. It adjusted 36 negative widths from −0.04 to 0.04 across ANDORXOR, Emptiness and Factorder. This may change the hit area or appearance of those notes. The card and credits sheet identify adjustments.
- The public audio copies omit embedded authoring paths. Their MPEG frames are unchanged. Three identities changed when music metadata was cleaned. The Store recognizes their previous IDs, leaving the original scores in place. The local ZIPs were read only.

## Android and host tests

- GitHub returned the same SHA-256 for all four release files as the local staging directory. The remote supports HTTPS 206 responses. The hosted ZIP is 1,967,840,130 bytes. The app refuses HTTP 200 responses before reading a full body. Tests cover bad lengths, wrong or missing Content-Range, content encodings, unexpected redirect destinations and truncated transfers.
- The host test used the same ranges as the app to install 280 songs and 377 difficulties, check all output bytes and repeat with zero new rows or payload requests. An altered asset was rejected without committing an entry. The simulated codec is an identity function. Existing import, rollback, status, startup and FPS tests also passed.
- Tested upgrades and live downloads in an isolated Android 15 emulator with muted host audio. The installed index was byte-identical after each app update. Granat displayed both credits and downloaded 4.8 MB. Falsum Atlantis [2/3] installed with a 20.4 MB cover, marking only the selected version. With data and Wi-Fi disabled it opened in Practice and the clock advanced to 2.87 seconds before pausing.
- The first test build took about 30 seconds to report an offline failure. The final build reported offline status promptly. Reconnecting and retrying added the selected song. The existing index remained an exact prefix of the resulting index.
- Separate instrumentation validated all 1,333 archive members in a local copy with the final Android code. Android parsed 371 maps, opened 433 audio files and decoded 529 images including cover previews, with zero errors. A second run downloaded one complete song and its thumbnail from GitHub. The test app, QA archive and all instrumentation remain outside the APK.
- Limitations include no physical Android phone, listening test, continuous performance measurement or complete playthrough of every song in this update.

## Historical alpha.7 checks

The private ARM64 build includes an offline snapshot of the extra collection. The original 1,510-song GitHub catalog, Unity libraries and native overlay match alpha.6. GitHub access is still needed for remote downloads. The tests below ran with audio output muted.

## Collection

- Found 221 ZIP filenames. 219 contained charts. One held two manifests. Ten duplicate song records matched the music and ordered chart bytes. The result has 210 Store listings across 196 titles and 284 difficulty selections. Different revisions can share a map, giving 278 distinct XML files.
- The two unusable files, **[H8,M11,G14]LEVATEiN.zip** and **[T15]天狗の落とし文.zip**, are access-denied HTML pages. The private CSV lists included, duplicate and skipped files by relative path.
- **428 Dance Showcase** and **nyabo.exe [1/2]** show GIGA with an unknown level. The supplied metadata did not provide the numeric difficulties.
- Converted the Ogg track in **Viola Illyria** and the MP4 preview in **フィールド：カエレズノチ** to MP3. Converted the WebP in **Like Asian Spirit [1/2]** to PNG. Adjusted 12 negative XML widths in **Emptiness** and three in **Factorder** from −0.04 to 0.04 for the existing positive-width check. This can affect the appearance or hit area of those notes. These edits apply only to the packaged copies. The detail panel identifies adjusted entries.

## Android checks

- Installed over an existing three-song test library in a disposable Android 15 emulator. The ZIP alignment and APK signature passed. The library index was byte-identical before and after each app update. All 802 extra payloads in the final signed APK matched their indexed lengths and SHA-256 digests.
- With mobile data and Wi-Fi disabled, checked the Store at 1,600 × 900. The All, Extras and GitHub filters distinguish songs that share names. Search worked by title and ZIP stem. The final layout showed two full rows of titles.
- Six songs installed through the Android UI across the initial and final layout passes. The original index remained an exact prefix. The appended IDs and titles matched the catalog. The tested selections included both levels of **Beyond the Eternity**, **Emptiness**, the converted **Viola Illyria** and a ZIP stem search for **Las13**. Installing **Aether Crest [2/2]** marked only the chosen version as downloaded. Show in Single Play selected the correct song. Practice advanced to 3.89 seconds before pausing and exiting. Search, the source filter and the check mark persisted on return.
- A separate read-only Android instrumentation APK used the final app's bundled data. The Android XML validator accepted all 278 distinct maps. MediaPlayer opened 327 distinct music and preview files and returned positive durations. BitmapFactory decoded all 197 distinct covers. The test APK is excluded from the user build.
- The host importer installed all 210 entries without substitutes, checked every output and repeated the whole import without changing the index. A modified audio asset was rejected. Host tests replace the game codec with an identity function. The existing import, export, rollback, ownership, startup, FPS and layout tests passed, including 72,510 counter placements.
- No physical phone, listening test, complete playthrough of every chart or fresh live GitHub download was part of this check.

## Earlier Android 1.1.0-alpha.6 verification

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
