# GD Coach

A Windows Geode mod for Geometry Dash focused on real, locally stored gameplay analytics and skill development.

## Development status

**Stage 1 — foundation:** repository, Geode metadata, CMake configuration, and Windows CI scaffold.

No gameplay statistics, analysis, or training features are claimed as implemented yet. They will be added only when backed by actual game events and persisted data.

## Planned modules

- Session and attempt tracking
- Per-mode analytics with explicit confidence/availability
- Evidence-based weakness detection
- Training plans derived from observed weaknesses
- Death distribution and progress history
- Achievement rules and configurable UI

## Build

The project uses the Geode SDK and CMake. The GitHub Actions workflow builds the Windows Geode package using the Geode SDK build action.

## Data and privacy

Player analytics are intended to remain local. The mod will not upload gameplay records or interfere with online submissions.
