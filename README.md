# GD Coach

GD Coach is a Windows Geode mod that records local Geometry Dash session statistics.

## Current implementation (v0.5.0)

- Tracks normal-mode attempts, deaths and level completions per level.
- Tracks practice level entries and deaths separately (configurable).
- Records the best progress percentage reached before a normal-mode death.
- Counts normal-mode deaths separately for Cube, Ship, Ball, UFO, Wave, Robot, Spider and Swing.
- Builds a local death map in 10% progress bands (0–9% through 90–100%).
- Shows a basic coaching insight based on the mode with the highest recorded death count.
- Persists statistics through Geode's local saved-value storage.
- Opens a redesigned two-column dashboard with seven clickable tabs: Overview, Analysis, Training, Death Map, Progress, Achievements and Settings.
- Practice statistics are kept separate from normal-mode statistics.

## Controls

- F6 — open the GD Coach session summary (change the key in Geode mod settings).
- Track gameplay sessions — master switch for collection.
- Track practice mode separately — include practice data in its own counters. The practice entry counter increments once when a level is entered in practice mode; checkpoint retries are not counted as separate entries.

## Privacy and accuracy

All statistics are stored locally through Geode. No gameplay data is sent to a server. Replay playback is excluded from collection.

The current best-progress value means the highest percentage at which a normal-mode death was recorded. It is not a historical level record and is not inferred from unobserved gameplay. The death map is a progress-band histogram, not a spatial level heatmap. Coaching insights are simple heuristics based on death totals, not an AI diagnosis. Mode-specific attempt counts, timing/consistency analysis, and adaptive training plans remain planned.

## Build

The GitHub Actions workflow builds the Windows Geode package, copies the installable `.geode` file to the artifact root as `GD-Coach.geode`, and uploads that file without nested build folders.


## v0.5.0 — scalable UI and Skill Check Finder

- Dashboard scaling from 80% to 120% using the `-` / `+` controls; the chosen scale is saved locally.
- New **Level Finder** tab opens Geometry Dash's native online search with Long and XL length filters.
- The finder highlights your current weakest recorded mode and gives a checklist for selecting a balanced level with broad mode coverage.
- Long/XL length is filtered by the game. Mode coverage and gameplay balance are not exposed in GD's search metadata, so those remain a review criterion rather than a falsely claimed automatic filter.


## v0.5.4 — actual gameplay mode scan

- Mode buttons now save the selected target mode and open a generic Long / XL, Easy–Insane search. They no longer search level titles for words like "Wave".
- When a downloaded level is entered, GD Coach decodes its object data and scans actual game-mode portal IDs.
- The Level Finder report estimates each mode's share from the horizontal distance between mode portals and reports whether the selected target mode is present.
- This is a structural estimate based on portal positions, not a frame-accurate gameplay classifier. Dual gameplay, teleport triggers, unusual object ordering and custom mechanics can affect the estimate.
