#include "MacroBot.hpp"
#include <Geode/modify/FMODAudioEngine.hpp>

using namespace geode::prelude;

class $modify(MBAudioEngine, FMODAudioEngine) {
    struct Fields {
        float lastPitch = 1.f;
    };

    void update(float delta) {
        FMODAudioEngine::update(delta);

        MacroBot* mgr = MacroBot::get();
        float pitch = mgr->speedhackAudio ? static_cast<float>(mgr->speed) : 1.f;
        if (pitch == m_fields->lastPitch) return;
        m_fields->lastPitch = pitch;

        FMOD::ChannelGroup* group = nullptr;
        if (m_system && m_system->getMasterChannelGroup(&group) == FMOD_OK && group) {
            group->setPitch(pitch);
        }
    }
};

void MacroBot::playSound(bool p2, int button, bool down) {
    // placeholder ringan: biarin FMOD/engine game sendiri yang mainin klik normal.
    // Kalau nanti mau nambahin custom click sound pack, taro logic-nya di sini.
}
