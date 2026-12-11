#pragma once
#include <Geode/Geode.hpp>
#include <vector>

using namespace geode::prelude;

// TrajectoryManager menggambar perkiraan lintasan player ke depan, khusus mode
// terbang bebas (ship/ufo/wave/robot-jump), karena di mode itu geraknya cuma
// gravitasi + dorongan (gak kayak cube/ball yang butuh tau kapan nabrak lantai
// buat nge-reset lompatan).
//
// Dua lapis optimasi biar tetep enteng walau sekarang collision-aware:
// 1) Posisi dihitung pakai kinematika sederhana (bukan re-run seluruh game
//    engine tiap frame kayak beberapa mod lain yang bikin lag).
// 2) List object di sekitar player di-cache dan cuma di-refresh tiap
//    `trajObjectRefreshInterval` tick (bukan scan semua object di level tiap
//    kali gambar ulang). Pengecekan tabrakan sendiri cuma jalan terhadap
//    object-object yang udah di-cache itu (AABB sederhana, bukan collision
//    fisik presisi penuh kayak engine aslinya).
//
// Kalau mau paling ringan di hp kentang, matiin "Collision-aware" di menu -
// nanti baliknya ke mode math murni tanpa cek object sama sekali.
class TrajectoryManager {
public:
    static TrajectoryManager* get() {
        static TrajectoryManager* instance = new TrajectoryManager();
        return instance;
    }

    CCDrawNode* drawNode = nullptr;
    int tickCounter = 0;
    int objectRefreshCounter = 0;
    std::vector<CCNode*> nearbyObjects;

    void setup(GJBaseGameLayer* bgl);
    void teardown();
    void tick(GJBaseGameLayer* bgl);

private:
    void recalc(GJBaseGameLayer* bgl);
    void refreshNearbyObjects(GJBaseGameLayer* bgl, CCPoint const& origin);

    // true kalau sebuah object dianggap bisa "nabrak" (solid/hazard), bukan
    // dekorasi/trigger. Kalau binding GameObjectType di versi GD ini beda
    // nama, cuma bagian ini yang perlu disesuaikan.
    static bool isCollidable(GameObject* obj);
};
