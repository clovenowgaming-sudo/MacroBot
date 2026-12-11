#include "MacroBot.hpp"
#include "Replay.hpp"

#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

class $modify(MBRecordGJBGL, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool p1) {
        GJBaseGameLayer::handleButton(down, button, p1);

        MacroBot* mgr = MacroBot::get();
        if (mgr->state != kRecording || !mgr->currentReplay) return;

        bool p2 = !p1 && m_levelSettings->m_twoPlayerMode && m_gameState.m_isDualMode;
        mgr->currentReplay->addInput(m_gameState.m_currentProgress - 1, button, p2, down);
    }
};

class $modify(MBRecordPlayLayer, PlayLayer) {
    bool init(GJGameLevel* lvl, bool useReplay, bool dontCreateObjects) {
        MacroBot* mgr = MacroBot::get();

        if (mgr->state == kRecording) {
            mgr->createNewReplay(lvl);
        }

        return PlayLayer::init(lvl, useReplay, dontCreateObjects);
    }

    void resetLevel() {
        PlayLayer::resetLevel();

        MacroBot* mgr = MacroBot::get();
        if (mgr->state != kRecording || !mgr->currentReplay) return;

        mgr->currentReplay->purgeAfter(m_gameState.m_currentProgress);
        mgr->currentReplay->addInput(m_gameState.m_currentProgress, static_cast<int>(PlayerButton::Jump), false, false);
        m_player1->m_isDashing = false;

        if (m_gameState.m_isDualMode && m_levelSettings->m_twoPlayerMode) {
            mgr->currentReplay->addInput(m_gameState.m_currentProgress, static_cast<int>(PlayerButton::Jump), true, false);
            m_player2->m_isDashing = false;
        }
    }

    void levelComplete() {
        MacroBot* mgr = MacroBot::get();
        if (mgr->state == kRecording && mgr->currentReplay) {
            auto res = mgr->currentReplay->saveToFile(mgr->currentReplay->fileName);
            if (res.isErr()) {
                log::error("Gagal nyimpen replay: {}", res.unwrapErr());
            }
        }
        PlayLayer::levelComplete();
    }

    void onExit() {
        MacroBot* mgr = MacroBot::get();
        if (mgr->state == kRecording && mgr->currentReplay) {
            auto res = mgr->currentReplay->saveToFile(mgr->currentReplay->fileName);
            if (res.isErr()) {
                log::error("Gagal nyimpen replay: {}", res.unwrapErr());
            }
        }
        PlayLayer::onExit();
    }
};
