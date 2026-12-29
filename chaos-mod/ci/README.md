# Chaos Mod CI

The Windows package workflow restores the checked-in compressed source, verifies its SHA-256, applies compatibility and runtime-safety patches through `prepare-source.ps1`, compiles the Geode mod, and uploads both the audited source and installable `.geode` artifact.

The source-preparation script intentionally fails fast if any expected patch anchor changes. Player-pointer safety patches are idempotent: already-patched source is accepted, while unpatched source is upgraded with whitespace-tolerant anchors and validates the transformed source before building. Do not silently remove those checks when updating the source archive.
