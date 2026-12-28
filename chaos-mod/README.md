# GD Chaos Mod

Windows Geode mod for Geometry Dash 2.2091 / Geode 6.0.0.

## Effect count

- **125 genuinely different effect mechanics**: the original 25 plus 100 new ones.
- **625 presets total**: every mechanic has five intensity tiers. The five tiers do not count as separate mechanics.
- Effects run temporarily, followed by a short break before the next random event.
- Weighted rarity: Common, Uncommon, Rare, Epic and Cursed.

## 100 added mechanics

### Speed — 15

Speed Pulse, Speed Ladder, Metronome Speed, Heartbeat Speed, Ramp Up, Ramp Down, Double Pulse, Microbursts, Speed Hiccup, Speed Pendulum, Speed Stutter, Sawtooth Speed, Waveform Speed, Speed Steps, Fakeout Speed.

### Input — 20

Double Tap, Long Press, Short Tap, Random Release, Click Burst, First Click Only, Every Third Click, Click Echo, Delayed Release, Tap Window, Rapid Fire, Input Blackout, Uneven Delay, Charge Release, Repeating Click, Wrong Player, Rhythm Check, Hold Toggle, Late Press, Tiny Input Window.

### Camera — 20

Horizontal Sway, Vertical Bob, Camera Orbit, Diagonal Camera, Snap Zoom, Zoom Ladder, Zoom Breathing, Tilt Pulse, Camera Roll, Shake Pulse, Earthquake, Left Gravity Camera, Right Gravity Camera, Upward Camera, Downward Camera, X-Axis Wobble, Y-Axis Wobble, Zoom Tunnel, Camera Pendulum, Strobe Zoom.

### Player — 15

Mirror X, Mirror Y, Squash, Stretch, Player Bounce, Counter Spin, Player Wobble, Player Orbit, Side Slide, Zigzag Player, Player Color Shift, Blink Player, Player Lean, Tall Player, Wide Player.

### Visual — 20

Rainbow Wash, Red Alert, Blue Screen, Green Matrix, Whiteout, Blackout Pulse, Horizontal Bars, Vertical Bars, Grid Overlay, Checker Overlay, Sweep Scanner, Split Screen Line, Top Blind, Bottom Blind, Side Blinds, Vignette, Strobe, Pixel Noise, Fake Progress Bar, Border Flash.

### Fake obstructions / HUD — 10

Fake Portal, Fake Coin Trail, Fake Checkpoint, Fake Death Message, Fake Low Gravity, Fake 99%, Fake Finish Line, Fake Timer, Danger Zone, Fake Level Complete.

## Other features

- Six category switches in Geode settings: Speed, Input, Camera, Player, Visual and Obstruction.
- In-game effect banner and countdown.
- Pause-menu toggle to enable/disable Chaos during a level.
- No network connection or API keys.
- Temporary player, camera and time changes are restored when an event ends or the level is reset.
- Fake obstacles and fake HUD elements are visual overlays only: they do not create collision objects or alter real level geometry.

## Controls

- Chaos starts automatically by default when a playable level opens. Disable **Start Chaos automatically** in Geode mod settings to opt out.
- Open the pause menu and press **TOGGLE CHAOS** to start or stop it manually.
- Disable any event category in Geode mod settings.

## Build

The C++ source is stored in compressed form at `src/main.cpp.gz.b64`. GitHub Actions restores it, builds the Windows package, and uploads the installable `.geode` file.
