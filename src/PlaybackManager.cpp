#include "MacroBot.hpp"
#include "Replay.hpp"

#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

namespace {
    size_t g_inputIndex = 0;
    size_t g_soundIndex = 0;
}

class $modify(MBPlaybackGJBGL, GJBaseGameLayer) {
    void processCommands(float delta, bool isHalfTick, bool isLastTick) {
        if (!MacroBot::get()->ignoreInput) {
            GJBaseGameLayer::processCommands(delta, isHalfTick, isLastTick);
        }

        MacroBot* mgr = MacroBot::get();
        if (mgr->state != kPlayback || !mgr->currentReplay) return;

        auto& inputs = mgr->currentReplay->inputs;

        while (g_inputIndex < inputs.size() &&
               inputs[g_inputIndex].frame < static_cast<uint64_t>(m_gameState.m_currentProgress)) {
            auto& input = inputs[g_inputIndex++];
            GJBaseGameLayer::handleButton(input.down, input.button, !input.player2);
        }

        // klik "preview" buat suara klik dimainin dikit lebih awal, kayak di zBot asli
        int offset = static_cast<int>(mgr->currentReplay->framerate * 0.1);

        while (g_soundIndex < inputs.size() &&
               inputs[g_soundIndex].frame < static_cast<uint64_t>(m_gameState.m_currentProgress) + offset) {
            auto& click = inputs[g_soundIndex++];
            mgr->playSound(click.player2, click.button, click.down);
        }
    }
};

class $modify(MBPlaybackPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();

        MacroBot* mgr = MacroBot::get();
        if (mgr->state != kPlayback || !mgr->currentReplay) return;

        mgr->tps = mgr->currentReplay->framerate;

        g_inputIndex = 0;
        g_soundIndex = 0;

        auto& inputs = mgr->currentReplay->inputs;
        while (g_inputIndex < inputs.size() &&
               inputs[g_inputIndex].frame < static_cast<uint64_t>(m_gameState.m_currentProgress)) {
            g_inputIndex++;
        }
        g_soundIndex = g_inputIndex;
    }
};
