# GD Chaos Mod

A Windows Geode mod for Geometry Dash 2.2091 / Geode 6.0.0.

## What is implemented

- 125 event presets: 25 effect systems, each with five intensity tiers.
- Timed event loop: a random event runs for 7–12 seconds, followed by a short random break.
- Weighted rarity: Common, Uncommon, Rare, Epic and Cursed.
- Category switches in Geode settings: Speed, Input, Camera, Player, Visual and Obstruction.
- In-game event banner and countdown.
- Pause-menu toggle to enable/disable Chaos during a level.
- No network connection or API keys required.

The presets are distinct intensity variants of the implemented effect systems, not 125 unrelated engine hooks. Visual obstructions are overlays and do not create collision objects. Player sprite transforms do not change the collision hitbox. Input, game speed and camera events modify live gameplay state.

## Effect systems

- Time-warp speed-up and slow-down; oscillating and randomized speed.
- Inverted input, delayed input, randomized input jitter, dropped clicks, cooldown and automatic jump pulses.
- Native camera shake, camera angle changes, zoom oscillation and camera drift.
- Player scale changes, spin, fade/blink and positional jitter.
- Full-screen colour tint, darkness, pulsing flash, scanlines, fake obstacles and misleading HUD messages.

## Controls

- Chaos starts automatically by default when a playable level opens. Disable **Start Chaos automatically** in Geode mod settings to opt out.
- Open the pause menu and press **TOGGLE CHAOS** to start or stop it manually.
- Disable any event category in Geode mod settings.

## Build

This folder is the standalone Geode project.

Geode's official build action builds the Windows package on pushes to the `chaos-mod` branch. The workflow uploads the installable `.geode` file as an Actions artifact.
