# GD Low Latency

Standalone Geode mod for Geometry Dash 2.2091 on Windows (Geode 6.0.0).

## Real latency controls
- **Lowest Latency profile:** requests VSync interval 0 through WGL_EXT_swap_control, then calls `glFinish()` after the scene has been submitted. This attempts to stop the graphics driver from building a long queue of frames ahead of the display. It can reduce input-to-screen delay, but can also reduce FPS or cause uneven pacing when the GPU is already struggling.
- **Windows Games scheduling:** registers the game's render thread with MMCSS under the built-in Games task. Windows MMCSS is designed to give time-sensitive multimedia/game work prioritized CPU access without using real-time priority.
- **1 ms timer request:** asks Windows for finer timer wakeups while an active tuning profile is selected.
- **Optional particle reduction:** skips particle rendering to lower GPU load on effects-heavy levels. Visual particle effects disappear, but game physics and input are untouched.

## Profiles
- **Off:** no system or render changes.
- **Balanced:** keeps the game's VSync and GPU queue behaviour unchanged.
- **Lowest Latency:** disables VSync where the driver exposes WGL_EXT_swap_control and drains the GPU queue after each frame.
- **Performance:** applies Windows game-thread scheduling and timer tuning without the GPU queue drain or VSync override.

## Diagnostics
- Frame interval average, p95 and worst frame.
- Time from registered game input callback to the next draw start. This is not physical mouse-to-screen latency.
- Time spent waiting in `glFinish()`, a useful clue about outstanding GPU work, not a direct display-latency measurement.

No background threads, input queues, sleeps, physics edits, FPS-cap edits, registry edits, or real-time process priorities are used. Windows changes are reverted when the profile is switched off or the mod unloads.

## Build
GitHub Actions builds an installable `.geode` artifact for Windows. See the Actions tab on the `low-latency` branch.
