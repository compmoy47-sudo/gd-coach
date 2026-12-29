# GD Chaos Mod v0.3.4

Windows Geode mod for Geometry Dash 2.2091 / Geode 6.0.0.

## Random selection

Every enabled preset has the same probability of being selected, including Mayhem combinations and all five intensity tiers. Common, Uncommon, Rare, Epic and Cursed labels remain, but they no longer change drop rates. Consecutive repeats are possible, as with a true random draw.

## Effect library

- **2,125 unique effect recipes**: 125 standalone effects plus 2,000 generated Mayhem combinations.
- **10,625 intensity presets**: five strength tiers per unique recipe. Tiers are not counted as additional effects.
- Every Mayhem recipe combines five independently selected behavior lanes: speed, camera, player appearance, input timing and screen treatment. The 2,000 recipe signatures are unique; no duplicate five-part recipe is generated.
- Events are timed and followed by a short random break. Rarity labels are descriptive only; they do not affect selection probability.

## Mayhem combinations

Each Mayhem event runs five things at once: a speed pattern, a camera pattern, a player-sprite transformation, an input rule and a screen treatment. This creates different compound events rather than merely renaming one effect or multiplying its strength.

Examples include gear-shift speed + orbit camera + mirror player + echo input + matrix grid, or heartbeat speed + recoil camera + chroma player + delayed input + hazard frame.

## Reliability work

- Uses a transparent `CCLayer` as the overlay container; cleanup opacity no longer turns an empty full-screen layer into an opaque black rectangle. The parent still cascades opacity to child decorations.

- Validates cached player-object pointers against the current PlayLayer players before reading or restoring them, discarding stale snapshots if Geometry Dash replaces a player object.
- Tracks injected held inputs per player and button; releases every injected hold when an event ends, Chaos is disabled, the level resets, or the level exits.
- Keeps delayed input events ordered and caps the pending queue.
- When the queue is full, drops a synthetic press before a release; if no press can be removed, schedules a forced release on the next game tick.
- Consumes the matching physical release for suppressed clicks, including when the effect ends before the key/button is released.
- Uses bounded speed, zoom, player-scale and overlay values so a random recipe cannot push these values to an invalid range.
- Selects every enabled preset uniformly; Mayhem has no extra category weight.
- Cleaned up duplicate event labels and redundant player-scale restoration.

## Important limits

- Player transforms change sprite presentation, not Geometry Dash collision hitboxes.
- Fake portals, fake spikes/blocks, coins, checkpoints and HUD messages are screen overlays only; they do not create real collision geometry or alter the level.
- The new Mayhem overlays use slow movement and subdued tint animation rather than rapid full-screen flashing.

## Controls

- Chaos starts automatically when a playable level begins. Disable **Start Chaos automatically** in Geode settings to opt out.
- Use **TOGGLE CHAOS** in the pause menu to stop or restart it.
- Disable individual categories in Geode mod settings. **Mayhem combo events** has its own switch.

## Build

The C++ source is stored compressed at `src/main.cpp.gz.b64`; GitHub Actions restores it, builds the Windows package, and uploads an installable `.geode` artifact.
