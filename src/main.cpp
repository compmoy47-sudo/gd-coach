#include <Geode/Geode.hpp>

using namespace geode::prelude;

// Stage 1 foundation: keep the entry point deliberately small.
// Gameplay hooks and UI are added in separate modules so they can be
// tested independently and do not interfere with the game's core loop.
$on_mod(Loaded) {
    log::info("GD Coach v{} loaded.", Mod::get()->getVersion().toString());
}
