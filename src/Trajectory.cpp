#include "Trajectory.hpp"
#include "MacroBot.hpp"

#include <algorithm>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

void TrajectoryManager::setup(GJBaseGameLayer* bgl) {
    if (drawNode) return;

    drawNode = CCDrawNode::create();
    drawNode->setZOrder(1000);
    if (bgl->m_objectLayer) {
        bgl->m_objectLayer->addChild(drawNode);
    }
    tickCounter = 0;
    objectRefreshCounter = 0;
    nearbyObjects.clear();
}

void TrajectoryManager::teardown() {
    if (drawNode) {
        drawNode->removeFromParentAndCleanup(true);
        drawNode = nullptr;
    }
    nearbyObjects.clear();
}

void TrajectoryManager::tick(GJBaseGameLayer* bgl) {
    MacroBot* mgr = MacroBot::get();

    if (!mgr->trajectoryEnabled || !drawNode) {
        if (drawNode) drawNode->clear();
        return;
    }

    tickCounter++;
    if (tickCounter < mgr->trajRecalcInterval) return;
    tickCounter = 0;

    recalc(bgl);
}

// true = object ini dianggap bisa "nabrak" (solid block / hazard), jadi
// dipakai buat berhentiin garis trajectory. Dekorasi dan trigger dilewatin.
bool TrajectoryManager::isCollidable(GameObject* obj) {
    if (!obj) return false;

    // Pendekatan pragmatis: pakai m_objectType kalau bindingnya ada
    // (Solid/Hazard). Kalau nama enum-nya beda di GD 2.2091, ini bagian
    // yang perlu disesuaikan pas ketemu error compile.
    switch (obj->m_objectType) {
        case GameObjectType::Solid:
        case GameObjectType::InvertedSolid:
        case GameObjectType::Hazard:
            return true;
        default:
            break;
    }

    return false;
}

void TrajectoryManager::refreshNearbyObjects(GJBaseGameLayer* bgl, CCPoint const& origin) {
    nearbyObjects.clear();
    if (!bgl->m_objectLayer) return;

    MacroBot* mgr = MacroBot::get();
    float range = mgr->trajLookaheadRange;

    CCRect searchRect(
        origin.x - 64.f, origin.y - range,
        range + 128.f, range * 2.f
    );

    auto* children = bgl->m_objectLayer->getChildren();
    if (!children) return;

    CCObject* child;
    CCARRAY_FOREACH(children, child) {
        auto* obj = typeinfo_cast<GameObject*>(child);
        if (!obj) continue;
        if (!isCollidable(obj)) continue;

        // filter kasar pake bounding box dulu biar murah, baru disimpen
        if (searchRect.intersectsRect(obj->boundingBox())) {
            nearbyObjects.push_back(obj);
        }
    }
}

void TrajectoryManager::recalc(GJBaseGameLayer* bgl) {
    MacroBot* mgr = MacroBot::get();
    drawNode->clear();

    auto* player = bgl->m_player1;
    if (!player) return;

    bool flightMode = player->m_isShip || player->m_isBird || player->m_isDart;
    if (!flightMode) return;

    CCPoint start = player->getPosition();

    if (mgr->trajCollisionAware) {
        objectRefreshCounter++;
        if (objectRefreshCounter >= mgr->trajObjectRefreshInterval || nearbyObjects.empty()) {
            objectRefreshCounter = 0;
            refreshNearbyObjects(bgl, start);
        }
    } else {
        nearbyObjects.clear();
    }

    int steps = mgr->trajStepsAhead;
    switch (mgr->trajectoryQuality) {
        case kTrajLow: steps = std::min(steps, 16); break;
        case kTrajMedium: steps = std::min(steps, 32); break;
        case kTrajHigh: break;
    }

    float dir = player->m_isUpsideDown ? -1.f : 1.f;
    float dt = 1.f / static_cast<float>(mgr->tps);
    float speedX = player->m_platformerXVelocity > 0.01f ? player->m_platformerXVelocity : 311.58f;

    // ukuran kira-kira player buat cek tabrakan (setengah lebar/tinggi hitbox)
    const float playerHalf = 15.f;

    auto hitsSomething = [&](CCPoint const& p) -> bool {
        if (!mgr->trajCollisionAware) return false;

        CCRect playerRect(p.x - playerHalf, p.y - playerHalf, playerHalf * 2.f, playerHalf * 2.f);
        for (auto* obj : nearbyObjects) {
            if (!obj) continue;
            if (playerRect.intersectsRect(obj->boundingBox())) {
                return true;
            }
        }
        return false;
    };

    auto simulate = [&](bool held, ccColor4F color, ccColor4F blockedColor) {
        CCPoint pos = start;
        float vy = 0.f;
        std::vector<CCPoint> pts;
        pts.reserve(steps);

        bool blocked = false;
        for (int i = 0; i < steps; i++) {
            float accel = held ? mgr->trajHoldAccel : -mgr->trajGravity;
            vy += accel * dir * dt * 60.f;
            vy = std::clamp(vy, -mgr->trajMaxFall, mgr->trajMaxRise);

            pos.x += speedX * dt;
            pos.y += vy * dt * 60.f;

            pts.push_back(pos);

            if (hitsSomething(pos)) {
                blocked = true;
                break;
            }
        }

        for (size_t i = 1; i < pts.size(); i++) {
            drawNode->drawSegment(pts[i - 1], pts[i], 2.0f, color);
        }

        // tandain titik tabrakan (kalau ada) pake kotak kecil warna beda
        if (blocked && !pts.empty()) {
            CCPoint hit = pts.back();
            float s = 6.f;
            drawNode->drawSegment({hit.x - s, hit.y - s}, {hit.x + s, hit.y + s}, 3.f, blockedColor);
            drawNode->drawSegment({hit.x - s, hit.y + s}, {hit.x + s, hit.y - s}, 3.f, blockedColor);
        }
    };

    // hijau = kalo tombol terus ditahan, merah = kalo tombol dilepas sekarang
    // titik X oranye nandain prediksi bakal nabrak di situ
    simulate(true, {0.2f, 1.f, 0.3f, 0.85f}, {1.f, 0.6f, 0.0f, 1.f});
    simulate(false, {1.f, 0.25f, 0.2f, 0.85f}, {1.f, 0.6f, 0.0f, 1.f});
}

class $modify(TBPlayLayer, PlayLayer) {
    bool init(GJGameLevel* lvl, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(lvl, useReplay, dontCreateObjects)) return false;
        TrajectoryManager::get()->setup(this);
        return true;
    }

    void onExit() {
        TrajectoryManager::get()->teardown();
        PlayLayer::onExit();
    }
};

class $modify(TBGJBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);

        // Cuma proses pas ini tick asli yang bakal dirender (bukan sub-tick
        // internal dari speedhack/TPS custom), biar gak dihitung berkali-kali
        // tiap frame pas TPS lagi digedein.
        if (!MacroBot::get()->disableRender) {
            TrajectoryManager::get()->tick(this);
        }
    }
};
