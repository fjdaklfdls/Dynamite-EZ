# Android 1.1.0-alpha.20 and iOS 1.2.0

Compared with iOS 1.2.0 (59.8). The iOS source was only read. "Had" means alpha.18 already did it. "New" and "Fixed" came with alpha.19 unless the row names alpha.20. Neither version bundles a Dynamix chart pack.

| Area | Android | Notes and remaining differences |
| --- | --- | --- |
| Quick song selection | Fixed in alpha.20 | The last tapped or picked song wins on both. Android applies the same rule to its own build of the game. A Browse pick also cancels a category change that is still loading, even if that song was already highlighted. |
| Navigation in Single Play | Had, extended | Level, Browse, Custom, Practice, Auto Offset and More adapt to the width. More holds the rest. Android Back closes sheets, Browse and Ranking, and pauses a modified round. It works in the running game since alpha.20. |
| Browse sources | New | EDTA-gif, Dynamite-Explode, Dynamite-Explode-QQ, QQ-exp, Extras, added repositories and Local, with counts. A Dynamix group appears only for songs you imported yourself with that source label. Always visible on large screens, in Sort & filter on small ones. |
| Search, status and sorting | New layout | Combine with source and favorites. Library and store each remember their own. |
| Favorites | New | Per song, all difficulties, same star before and after installing. |
| Best accuracy | New | From the saved high score's hits, raised by later full Normal rounds. Practice, Custom, Auto and unfinished rounds excluded. |
| Chart Store | Had, extended | 1,790 listings, installed state, credits, cover retry. New switch for covers. |
| GitHub sources | New | Add, refresh and remove up to eight. `Charts` folder or `charts-v1` release. Android caches their covers on disk. |
| Import and export | Had | Android keeps its document picker, Full repository ZIP, Scan & Fix and export with optional notes. |
| Auto Offset detector | New version | Same matching code and state rules as iOS. Older automatic results are refreshed once. Explicit choices and zeros are kept. |
| Background library check | New | Resumes after a restart, skips finished charts, waits for scrolling and play. Android pauses at moderate heat, and has no reading before Android 10. |
| Manual offset choices | Had | Per difficulty and per search range. |
| Speed and offset in Practice and Custom | Fixed | The game's 200 ms allowance no longer shifts them. They follow MediaPlayer's position. Global calibration stays in real milliseconds, chart offsets scale with speed. |
| Practice and Custom | Had | Loops, seeking, pitch, scroll, window and Dynamite or Dynamix judging. |
| Original scores | Had | Five save and upload guards. Normal play untouched. |
| Note width | New | Same range, steps and rules as iOS. Android fixes the width once when a chart loads. It also widens the light under a held note and the note-wide hit beam. Tutorials, online rooms and assessments stay at 1.00×. The slider is in More at every size. iOS adds a Width button and a preview bar on iPad. |
| Ranking without an answer | Fixed | Both keep the score and the exit. iOS shows a message instead of opening the panel in offline play, and gives up after 8 s online. Android opens the empty panel, at once without a connection or after 2.5 s, and Back returns. Late records still appear. Alpha.20 hides the game's sample row in that panel. |
| Adaptive layouts | Had, fixed | Resizable window, cutouts, FPS counter placement. New: single-line labels shrink to their width. |
| Covers and scrolling | Had, extended | Loading waits for scrolling. New small copies of large covers in memory. |
| Camera refit and long credits | Had | Same behavior through Android's own player. |
| Frame rate choice and FPS counter | Android only here | Uses Android display modes. |
| 32-bit player | Limited | Development target only. No note width, Auto Offset or alternate judging. |
