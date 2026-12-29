# GD Low Latency

Lightweight Geode 6 mod for Geometry Dash 2.2091 (Windows).

## v1 features
- Input callback interval diagnostics (registered game callbacks, not physical end-to-end latency).
- Frame-time average, p95, worst-frame and approximate FPS reporting.
- Frame spike warnings above 25 ms.
- Low-overhead operation: no custom per-frame overlay, disk writes, or gameplay changes.
- Periodic reports in the Geode log.

## Limits
A Geode mod cannot directly measure physical mouse-switch-to-photon latency. That requires external hardware or a high-speed camera. Input callback intervals are not the same as input latency. This mod does not change physics, game speed, polling rate, VSync, or display settings; guessed changes can make things worse.

GitHub Actions builds an installable .geode artifact.


Build target: `low-latency` branch. Install the generated artifact from the Actions run named `Build GD Low Latency`.
