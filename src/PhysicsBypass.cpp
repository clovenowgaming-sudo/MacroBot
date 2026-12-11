#include "MacroBot.hpp"
#include <cmath>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

class $modify(MBRenderPlayLayer, PlayLayer) {
    void updateVisibility(float dt) {
        if (MacroBot::get()->disableRender) return;
        PlayLayer::updateVisibility(dt);
    }
};

// Speedhack "global" (audio, animasi non-physics) lewat scheduler
class $modify(MBScheduler, CCScheduler) {
    void update(float dt) {
        MacroBot* mgr = MacroBot::get();
        CCScheduler::update(dt * mgr->speed);
    }
};

// Jalanin physics beberapa kali per frame render biar bisa TPS tinggi (240/360/dst)
// tanpa bikin dunia render tiap sub-tick (disableRender) -> ini yang bikin speedhack/TPS
// custom tetep ringan walau TPS-nya digedein.
class $modify(MBPhysicsGJBGL, GJBaseGameLayer) {
    void update(float dt) {
        MacroBot* mgr = MacroBot::get();

        mgr->tickAccumulator += dt;
        float newDelta = 1.f / static_cast<float>(mgr->tps);

        if (mgr->frameAdvance) {
            mgr->tickAccumulator = 0;
            if (!mgr->doAdvance) return;
            mgr->doAdvance = false;
            GJBaseGameLayer::update(newDelta);
            return;
        }

        if (mgr->tickAccumulator >= newDelta) {
            int times = static_cast<int>(std::floor(mgr->tickAccumulator / newDelta));
            mgr->tickAccumulator -= newDelta * times;

            mgr->disableRender = true;
            for (int i = 0; i < times - 1; i++) {
                GJBaseGameLayer::update(newDelta);
            }
            mgr->disableRender = false;
            GJBaseGameLayer::update(newDelta);
        }
    }

    float getModifiedDelta(float dt) {
        GJBaseGameLayer::getModifiedDelta(dt);

        MacroBot* mgr = MacroBot::get();
        return 1.f / static_cast<float>(mgr->tps);
    }
};
