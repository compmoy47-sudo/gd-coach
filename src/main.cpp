#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("GD Coach v{} loaded.", Mod::get()->getVersion().toString());
}

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "open-menu",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) {
                return false;
            }

            auto trackingEnabled = Mod::get()->getSettingValue<bool>("track-sessions");
            auto message = trackingEnabled
                ? "GD Coach is loaded. Local session tracking is enabled. Detailed analytics are being added in stages."
                : "GD Coach is loaded. Session tracking is currently disabled in mod settings.";

            FLAlertLayer::create("GD Coach", message, "Close")->show();
            return true;
        }
    );
}
