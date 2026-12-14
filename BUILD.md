# Building Dynamite EZ

For installation packages and platform requirements, see [Downloads](README.en.md) or [下载与安装](README.md).

## Android ARM64

The [Android directory](android/) contains the Java overlay, native bridge, build scripts and tests for [1.1.0-alpha.6](https://github.com/fjdaklfdls/Dynamite-EZ/releases/tag/android-v1.1.0-alpha.6). The build shares `catalog.json`, `launch.h` and `timing.h` with the iOS project. Keep those files at the repository root.

- [Build the APK](android/README.md#rebuild) with the supported ARM64 player, Python 3.10+, JDK 17, SDK Platform 35, Build Tools 35.0.0 and NDK 27.2.12479018. The original player and signing keys are excluded from this repository.
- [Run the host tests](android/TESTING.md#repeatable-checks) with the JDK, Android SDK and an `org.json` runtime JAR. These tests use simulated media and XML adapters. Check audio sync and manual scoring on a physical device.
- [Download the packaged Android source](https://github.com/fjdaklfdls/Dynamite-EZ/releases/download/android-v1.1.0-alpha.6/Dynamite-EZ-Android-source.zip) to reproduce the prerelease from its original source archive.

## iOS and iPadOS

Players can [download the IPA](https://github.com/fjdaklfdls/Dynamite-EZ/releases/latest/download/Dynamite-EZ.ipa) or use the [offline patch](https://github.com/fjdaklfdls/Dynamite-EZ/releases/latest/download/Dynamite-EZ-Patch.zip).

### Build from source

Use Windows, Python 3.11 or newer and an LLVM installation that includes the Mach-O linker `ld64.lld.exe`. The release was built on Windows with Python 3.14. Keep your base IPA outside the source tree. The only supported input is the unmodified iOS 1.0.2 build 59 file named `Dynamite_filesharing.ipa`. Its SHA-256 is `2c2686dbc7b205298360bf71f8826168905b71f1c4c6c6cd81db0c142a92bd69`.

Run the following in PowerShell from the source folder. Adjust the two local paths as needed.

```powershell
python -m venv .venv
$python = '.\.venv\Scripts\python.exe'
& $python -m pip install ziglang==0.13.0 lief==1.0.0 unicorn==2.1.4 UnityPy==1.25.4
$env:DYNAMITE_DIR = 'C:\Dynamite'
$env:LD64_LLD = 'C:\Program Files\LLVM\bin\ld64.lld.exe'
& $python build.py
& $python make_patch.py "$env:DYNAMITE_DIR\Dynamite_filesharing.ipa" out
```

If the linker is on PATH, omit `LD64_LLD`. The default game folder is the current working directory. Leave Python assertions enabled. The builder verifies the silent startup variant and catalog, compiles the add-on for ARM64 and writes `Dynamite-EZ.ipa` into the game folder. It also writes a local `build.ipa`. Keep local build outputs out of source control. Never include player data or signing files in commits or releases.

The second command generates `out/Dynamite-EZ.html`. It combines the template, EZ plug-in and build-specific edits. Unchanged data comes from the player's file. The patched archive stores some members uncompressed. Its file size and hash differ from the development IPA. Generation verifies that every uncompressed member matches. The release IPA matches the offline patcher output. Sign the app and its frameworks before installing.

### Test

```powershell
& $python test_scores.py
& $python test_scroll.py
& $python test_repo.py
& $python test_library.py -v
& $python test_layout.py
& $python test_layout_transitions.py
foreach ($test in 'timing_test','launch_test','map_test') {
    & $python -m ziglang cc -O2 "$test.c" -o "$test.exe"
    if ($LASTEXITCODE) { throw "$test failed to compile" }
    & ".\$test.exe"
    if ($LASTEXITCODE) { throw "$test failed" }
}
node test_patch.mjs out/Dynamite-EZ.html "$env:DYNAMITE_DIR\Dynamite_filesharing.ipa"
```

- `test_scores.py` checks the compiled ARM64 score paths and timing comparisons at two load addresses, background dimming, repeated sort taps and Practice hold cleanup.
- `test_scroll.py` runs the compiled chart positioning method with simulated Unity field access. It checks the speed written by Custom and Practice across native speeds, song rates, scroll factors and judgment windows.
- `test_repo.py` exercises the ZIP64 reader. An optional path to a complete repository ZIP checks the actual entries.
- `test_library.py` uses a model of the index rules and synthetic fixtures. It checks shared audio, incomplete indexed songs, filenames and interrupted transactions. These are host tests. They cannot verify UIKit, Files providers or frame pacing.
- The layout tests use UnityPy to check the game canvas and emulate the compiled ARM64 layout methods with simulated UIKit calls. They check 21 landscape profiles, safe areas, touch targets, switching menus, reopening grids and moving the Practice markers. Check text legibility and gestures on real devices as well.
- The three C tests exercise timing, launch transitions, chart levels and bounds on converted note times.
- The last command uses Node 22+ to run the offline HTML engine against the base file, reject corrupt inputs and verify the output. Supply a third, unused filename to keep a test IPA.

### Device checks

Back up both apps before testing. On an iPhone and an iPad, open Browse, visit Chart Store, go back, close Browse and repeat. Confirm that covers retain their size and that search and sorting are usable. On a compact layout, check More, Sort & filter and Files. Verify the Practice timeline and Custom results strip stay clear of the gameplay controls. Try selecting two entries that share audio individually and together, including with a filter hiding one. Check the exported index, XML and notes. Scan a copy missing one indexed difficulty, then add it and scan again. Test cancellation during inspection and during a large move, then check that the old index and scores are intact. Also check Practice → Custom → results → Single Play, a normal round with Practice off, and a zero-cost retry. Record the device, iOS version, chart, and precise reproduction steps. Keep account details and save files private.
