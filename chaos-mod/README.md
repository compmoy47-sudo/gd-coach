# GD Chaos Mod v0.3.0

Windows Geode mod for Geometry Dash 2.2091 / Geode 6.0.0.

## Effect library

- **2,125 unique effect recipes**: 125 standalone effects plus 2,000 generated Mayhem combinations.
- **10,625 intensity presets**: five strength tiers per unique recipe. Tiers are not counted as additional effects.
- Every Mayhem recipe combines five independently selected behavior lanes: speed, camera, player appearance, input timing and screen treatment. The 2,000 recipe signatures are unique; no duplicate five-part recipe is generated.
- Events are timed and followed by a short random break. Rarity weighting remains in place.

## Mayhem combinations

Each Mayhem event runs five things at once: a speed pattern, a camera pattern, a player-sprite transformation, an input rule and a screen treatment. This creates many different compound events rather than merely renaming one effect or multiplying its strength. Examples include gear-shift speed + orbit camera + mirror player + echo input + matrix grid, or heartbeat speed + recoil camera + chroma player + delayed input + hazard frame.

### Standalone effects

The original 125 effects remain available in the Speed, Input, Camera, Player, Visual and Obstruction categories. They include speed waves and stutters, inverted/delayed/dropped clicks, camera shakes and zoom patterns, player transforms, colour treatments, scanlines, fake portals and misleading HUD overlays.

## Reliability work

- Tracks injected held inputs per player and button, then releases every injected hold when an event ends, Chaos is disabled, the level resets, or the level exits.
- Keeps delayed input events ordered and caps the pending input queue to prevent runaway growth.
- Consumes the matching physical release for suppressed clicks, including when the effect ends before the key/button is released.
- Uses bounded speed, zoom, player-scale and overlay values so a random recipe cannot push these values to infinity or an invalid range.
- Balances event selection by category, so 2,000 Mayhem recipes do not drown out the original effects.

## Important limits

- Player transforms change the sprite presentation, not Geometry Dash collision hitboxes.
- Fake portals, fake spikes/blocks, coins, checkpoints and HUD messages are screen overlays only; they do not create real collision geometry or alter the level.
- The new Mayhem overlays use slow movement and subdued tint animation rather than rapid full-screen flashing.

## Controls

- Chaos starts automatically when a playable level begins. Disable **Start Chaos automatically** in Geode settings to opt out.
- Use **TOGGLE CHAOS** in the pause menu to stop or restart it.
- Disable individual categories in Geode mod settings. **Mayhem combo events** has its own switch.

## Build

The C++ source is stored compressed at `src/main.cpp.gz.b64`; GitHub Actions restores it, builds the Windows package, and uploads an installable `.geode` artifact.
