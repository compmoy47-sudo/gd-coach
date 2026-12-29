## v0.3.4
- Removed category and rarity weighting from effect selection: every enabled preset, including every Mayhem combination and intensity tier, now has the same probability.
- Kept rarity tier names and labels (Common through Cursed); rarity is descriptive and no longer changes drop chance.
- Removed the consecutive-repeat exclusion so selection remains a true uniform random draw.

## v0.3.3
- Fixed the permanent black-screen bug: the overlay container is now a transparent `CCLayer`, not a full-screen black `CCLayerColor` whose opacity was raised during cleanup.
- Preserved cascade opacity for child overlay effects.

## v0.3.2
- Added player-pointer identity checks before applying or restoring cached player snapshots; stale snapshots are discarded safely when GD replaces a player object.
- Synchronized the CMake project version with the Geode package version.

## v0.3.1
- Prioritized input-release events when the delayed-input queue reaches capacity.
- Added a forced-release fallback on the next game tick if a release cannot be queued.
- Prevented queue overflow from evicting an older release event and leaving a synthetic hold active.
- Cleaned duplicate event labels and redundant player-scale restoration.

## v0.3.0
- Added 2,000 unique five-system Mayhem recipes, bringing the library to 2,125 distinct effect recipes.
- Added 10,000 Mayhem intensity presets; 10,625 intensity presets total. Strength tiers are not counted as separate effects.
- Added a dedicated Mayhem category switch and five concurrent behavior lanes per recipe.
- Rebalanced event choice by category so the expanded catalog does not overwhelm the original standalone effects.
- Fixed held-input cleanup for both players and all supported buttons.
- Preserved suppressed button releases across event boundaries, capped the delayed-input queue and tightened effect cleanup.

## v0.2.0
- Added 100 genuinely distinct effect mechanics (125 total systems).
- Added five intensity tiers per mechanic.
- Added speed, input, camera, player, visual and fake HUD/obstruction effects.
- Improved Cocos2d compatibility and opacity handling for visual overlays.

## v0.1.0
- Initial Chaos Mod implementation.
- 125 timed event presets across 25 effect systems.
- Weighted rarity, category settings, event countdown and pause-menu toggle.
