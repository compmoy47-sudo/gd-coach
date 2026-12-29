# GD Chaos Mod

A Windows Geode mod for Geometry Dash 2.2091 / Geode 6.0.0.

Version 0.3.4 contains **2,125 distinct effect recipes**: 125 standalone effects and 2,000 unique five-system Mayhem combinations. Each recipe has five intensity presets; intensity tiers are not counted as separate effects.

Effect selection is uniform across every enabled preset; rarity labels remain descriptive and do not alter probability. Consecutive repeats are allowed.

Mayhem combinations are generated from five independent behavior lanes: speed, camera, player appearance, input timing and screen treatment. Version 0.3.4 validates cached player pointers before using them, preventing stale-player access when Geometry Dash replaces a player object. It uses a transparent overlay container to prevent permanent black-screen rendering after effect cleanup. It also prioritizes pending button releases when the delayed-input queue reaches its limit, with a forced release fallback on the next game tick.

Player appearance changes are visual only and do not alter collision hitboxes. Fake obstacles and HUD elements are overlays, not physical objects.
