#include "MacroBot.hpp"
#include "GUI.hpp"

#include <Geode/modify/LoadingLayer.hpp>

using namespace geode::prelude;

$on_game(Loaded) {
    MacroBot* mgr = MacroBot::get();

    listenForKeybindSettingPresses("gui_toggle", [](Keybind const&, bool down, bool, double) {
        if (!down || ImGui::GetIO().WantCaptureKeyboard) return;

        GUI* gui = GUI::get();
        gui->visible = !gui->visible;

        auto* pl = PlayLayer::get();
        if (!gui->visible && pl && !pl->m_isPaused) {
            PlatformToolbox::hideCursor();
        }
    });

    listenForKeybindSettingPresses("frame_advance_toggle", [mgr](Keybind const&, bool down, bool, double) {
        if (down && !ImGui::GetIO().WantCaptureKeyboard) {
            mgr->frameAdvance = !mgr->frameAdvance;
        }
    });

    listenForKeybindSettingPresses("frame_advance_step", [mgr](Keybind const&, bool down, bool, double) {
        if (down && !ImGui::GetIO().WantCaptureKeyboard) {
            mgr->doAdvance = true;
        }
    });
}
