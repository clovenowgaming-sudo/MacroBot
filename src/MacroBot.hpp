#pragma once
#include <Geode/Geode.hpp>
#include "Replay.hpp"

using namespace geode::prelude;

enum MacroState {
    kIdle,
    kRecording,
    kPlayback
};

// Kualitas trajectory, dipilih manual biar lo bisa nurunin beban di hp kentang
enum TrajectoryQuality {
    kTrajLow = 0,    // dikit titik, update jarang -> paling ringan
    kTrajMedium = 1,
    kTrajHigh = 2    // lebih halus & panjang, tapi lebih berat
};

class MacroBot {
public:
    static MacroBot* get() {
        static MacroBot* instance = new MacroBot();
        return instance;
    }

    // --- record / playback ---
    MacroState state = kIdle;
    MacroReplay* currentReplay = nullptr;

    // --- tps / speedhack ---
    double tps = 240.0;
    double speed = 1.0;          // speedhack multiplier (1 = normal)
    bool speedhackAudio = true;

    // --- internal tick helper (dipakai PhysicsBypass) ---
    float tickAccumulator = 0.f;
    bool disableRender = false;
    bool ignoreInput = false;

    // --- frame advance ---
    bool frameAdvance = false;
    bool doAdvance = false;

    // --- trajectory ---
    bool trajectoryEnabled = false;
    TrajectoryQuality trajectoryQuality = kTrajMedium;
    // konstanta fisika kira-kira, bisa dikalibrasi manual lewat menu
    // (bukan hasil reverse-engineer exact, ini cuma approksimasi biar ringan & gampang di-tweak)
    float trajGravity = 0.958f;    // percepatan jatuh per tick (mode terbang)
    float trajHoldAccel = 1.92f;   // percepatan "naik" pas tombol ditahan (ship/ufo/wave)
    float trajMaxFall = 15.0f;     // batas kecepatan jatuh maksimum
    float trajMaxRise = 15.0f;     // batas kecepatan naik maksimum
    int trajStepsAhead = 40;       // berapa titik ke depan yang diproyeksikan

    // --- collision-aware ---
    bool trajCollisionAware = true;      // on = cek tabrakan ke block/hazard, off = murni math (paling ringan)
    int trajObjectRefreshInterval = 30;  // seberapa sering cache object sekitar di-refresh (tick)
    float trajLookaheadRange = 900.f;    // seberapa jauh (unit game) nyari object di sekitar player
    // berapa physics-tick sebelum trajectory dihitung ulang -> makin besar makin ringan
    int trajRecalcInterval = 4;

    void createNewReplay(GJGameLevel* level) {
        currentReplay = new MacroReplay();
        currentReplay->levelInfo.id = level->m_levelID;
        currentReplay->levelInfo.name = level->m_levelName;
        currentReplay->fileName = level->m_levelName;
        currentReplay->framerate = tps;
    }

    void playSound(bool p2, int button, bool down);
};
