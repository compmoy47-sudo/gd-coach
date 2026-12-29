# GD Low Latency v1.2.1

Standalone Geode mod for Geometry Dash 2.2091 on Windows (Geode 6.0.0).

## Latency profiles
- **Off:** no system or render changes.
- **Balanced:** registers the game thread with Windows MMCSS under the built-in Games task. Keeps VSync and the GPU queue behaviour unchanged.
- **VSync Off:** applies Games scheduling and requests swap interval 0 through WGL_EXT_swap_control. Does not force the GPU to finish every frame.
- **Lowest Latency:** VSync Off plus a GPU queue drain after scene submission. It attempts to stop the graphics driver from building a long queue of frames ahead of the display. This can reduce input-to-screen delay but may cause tearing, lower FPS, or uneven pacing if the GPU is already struggling.

The mod verifies that the driver reports swap interval 0 before enabling the GPU queue drain. If the driver refuses or overrides the request, the drain is skipped.

## Additional controls
- **Hide particle effects:** skip particle rendering to lower GPU load on effects-heavy levels. Particles disappear visually; physics and input are unchanged.
- **Windows Games scheduling (MMCSS):** registers the game's render thread with the built-in Games task. Windows MMCSS is designed to prioritize time-sensitive game/media work without starving lower-priority applications.
- **Optional 1 ms timer request:** off by default; enable only for testing. More frequent timer wakeups can increase scheduler activity and power use.
- **Diagnostics:** input callback-to-next-draw time, frame interval average/p95/worst, spikes, and time spent in the GPU queue drain. All diagnostics are off by default to keep the default hot path as lean as possible. They measure game-side timing, not physical mouse-to-screen latency.

## Safety
No input queues, sleeps, background threads, physics edits, game FPS-cap edits, registry edits, or real-time process priorities are used. The mod restores the previous VSync interval and removes MMCSS/timer requests when the profile is switched off. Windows also releases the process/thread registrations when Geometry Dash exits.

## Build
GitHub Actions builds an installable `.geode` artifact for Windows. See the Actions tab on the `low-latency` branch.
