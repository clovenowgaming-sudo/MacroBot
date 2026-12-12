#include "GUI.hpp"
#include "MacroBot.hpp"
#include "Replay.hpp"

#include <Geode/modify/LoadingLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

static char g_replayName[32] = "macro1";
static char g_statusMsg[160] = "";

void GUI::renderStatePanel() {
    MacroBot* mgr = MacroBot::get();

    ImGui::TextColored(ImVec4(1.f, 0.78f, 0.17f, 1.f), "MacroBot");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "v" MOD_VERSION);

    ImGui::Separator();

    int state = static_cast<int>(mgr->state);
    ImGui::RadioButton("Idle", &state, kIdle);
    ImGui::SameLine();
    if (ImGui::RadioButton("Record", &state, kRecording)) {
        if (PlayLayer::get() && !mgr->currentReplay) {
            mgr->createNewReplay(PlayLayer::get()->m_level);
        }
        if (PlayLayer::get() && mgr->currentReplay) {
            mgr->currentReplay->purgeAfter(PlayLayer::get()->m_gameState.m_currentProgress);
        }
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Playback", &state, kPlayback)) {
        if (!mgr->currentReplay) state = kIdle;
    }
    mgr->state = static_cast<MacroState>(state);

    if (mgr->currentReplay) {
        ImGui::Text("Replay: %s", mgr->currentReplay->fileName.c_str());
        ImGui::Text("TPS rekaman: %.0f", mgr->currentReplay->framerate);
        ImGui::Text("Jumlah input: %d", static_cast<int>(mgr->currentReplay->inputs.size()));
    } else {
        ImGui::TextDisabled("Belum ada replay aktif");
    }
}

void GUI::renderSpeedPanel() {
    MacroBot* mgr = MacroBot::get();
    ImGui::Separator();
    ImGui::Text("TPS & Speedhack");

    static float tempTps = static_cast<float>(mgr->tps);
    ImGui::InputFloat("TPS##tps", &tempTps, 1.0f, 10.0f, "%.0f");
    if (ImGui::Button("Terapkan TPS")) {
        if (mgr->state != kRecording && mgr->state != kPlayback) {
            mgr->tps = tempTps;
        }
    }

    static float tempSpeed = 1.f;
    ImGui::SliderFloat("Speedhack##speed", &tempSpeed, 0.1f, 8.0f, "%.2fx");
    ImGui::SameLine();
    if (ImGui::Button("Set")) mgr->speed = tempSpeed;

    ImGui::Checkbox("Pitch audio ikut speed", &mgr->speedhackAudio);
    ImGui::Checkbox("Frame Advance", &mgr->frameAdvance);
}

void GUI::renderTrajectoryPanel() {
    MacroBot* mgr = MacroBot::get();
    ImGui::Separator();
    ImGui::Text("Trajectory (ship/ufo/wave)");

    ImGui::Checkbox("Aktifkan Trajectory", &mgr->trajectoryEnabled);
    ImGui::Checkbox("Collision-aware (deteksi block/hazard)", &mgr->trajCollisionAware);
    ImGui::TextDisabled("Matiin ini kalo masih berat -> balik ke mode math murni (paling ringan)");

    int quality = static_cast<int>(mgr->trajectoryQuality);
    ImGui::RadioButton("Hemat (hp kentang)", &quality, kTrajLow);
    ImGui::SameLine();
    ImGui::RadioButton("Normal", &quality, kTrajMedium);
    ImGui::SameLine();
    ImGui::RadioButton("Halus", &quality, kTrajHigh);
    mgr->trajectoryQuality = static_cast<TrajectoryQuality>(quality);

    ImGui::SliderInt("Interval recalc (tick)", &mgr->trajRecalcInterval, 1, 12);
    ImGui::TextDisabled("Makin gede interval = makin ringan, tapi garisnya makin 'telat' update");

    if (ImGui::TreeNode("Kalibrasi fisika (opsional)")) {
        ImGui::SliderFloat("Gravitasi", &mgr->trajGravity, 0.1f, 3.0f);
        ImGui::SliderFloat("Dorongan tahan", &mgr->trajHoldAccel, 0.1f, 4.0f);
        ImGui::SliderFloat("Batas jatuh", &mgr->trajMaxFall, 1.0f, 30.0f);
        ImGui::SliderFloat("Batas naik", &mgr->trajMaxRise, 1.0f, 30.0f);
        ImGui::SliderInt("Jarak proyeksi (titik)", &mgr->trajStepsAhead, 5, 80);
        ImGui::SliderInt("Refresh cache object (tick)", &mgr->trajObjectRefreshInterval, 5, 120);
        ImGui::SliderFloat("Radius cari object", &mgr->trajLookaheadRange, 200.f, 2000.f);
        ImGui::TextDisabled("Cache object dipake biar gak scan semua object level tiap gambar ulang");
        ImGui::TreePop();
    }
}

void GUI::renderReplayPanel() {
    MacroBot* mgr = MacroBot::get();
    ImGui::Separator();
    ImGui::Text("Simpan / Buka Replay (.gdr2)");

    ImGui::InputText("Nama file##replayname", g_replayName, sizeof(g_replayName));

    if (ImGui::Button("Simpan sekarang")) {
        if (mgr->currentReplay) {
            auto res = mgr->currentReplay->saveToFile(g_replayName);
            snprintf(g_statusMsg, sizeof(g_statusMsg), res.isOk()
                ? "Tersimpan: %s.gdr2" : "Gagal simpan: %s", g_replayName);
        } else {
            snprintf(g_statusMsg, sizeof(g_statusMsg), "Gak ada replay aktif buat disimpan");
        }
    }

    ImGui::SameLine();

    if (ImGui::Button("Buka replay")) {
        auto res = MacroReplay::loadFromFile(g_replayName);
        if (res.isOk()) {
            mgr->currentReplay = std::move(res).unwrap();
            mgr->state = kPlayback;
            snprintf(g_statusMsg, sizeof(g_statusMsg), "Replay '%s' dimuat", g_replayName);
        } else {
            snprintf(g_statusMsg, sizeof(g_statusMsg), "%s", res.unwrapErr().c_str());
        }
    }

    if (ImGui::Button("Buka folder replays")) {
        // openFolder minta asp::fs::PathView, replaysDir() balikin std::filesystem::path
        // (karena dipakai juga sama gdr2), jadi di-convert dulu di sini
        utils::file::openFolder(asp::fs::Path::fromStdPath(MacroReplay::replaysDir()));
    }

    if (g_statusMsg[0] != '\0') {
        ImGui::TextWrapped("%s", g_statusMsg);
    }
}

void GUI::renderer() {
    if (!visible) return;

    PlatformToolbox::showCursor();

    ImGui::SetNextWindowSize(ImVec2(340, 520), ImGuiCond_Once);
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Once);
    ImGui::Begin("MacroBot", &visible, ImGuiWindowFlags_NoCollapse);

    renderStatePanel();
    renderSpeedPanel();
    renderTrajectoryPanel();
    renderReplayPanel();

    ImGui::End();
}

void GUI::setup() {
    ImGuiStyle* style = &ImGui::GetStyle();
    style->WindowRounding = 8.0f;
    style->FrameRounding = 5.0f;
    style->GrabRounding = 4.0f;
    style->WindowPadding = ImVec2(14, 14);
    style->ItemSpacing = ImVec2(10, 8);

    // tema "glass" gelap semi-transparan, enak dipake jari di layar sentuh
    style->Colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.07f, 0.09f, 0.85f);
    style->Colors[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.14f, 0.18f, 0.85f);
    style->Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.22f, 0.22f, 0.27f, 0.9f);
    style->Colors[ImGuiCol_Button] = ImVec4(0.18f, 0.18f, 0.24f, 0.9f);
    style->Colors[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.28f, 0.36f, 0.95f);
    style->Colors[ImGuiCol_ButtonActive] = ImVec4(0.35f, 0.35f, 0.45f, 1.0f);
    style->Colors[ImGuiCol_CheckMark] = ImVec4(0.3f, 0.85f, 1.0f, 1.0f);
    style->Colors[ImGuiCol_SliderGrab] = ImVec4(0.3f, 0.85f, 1.0f, 1.0f);
    style->Colors[ImGuiCol_Text] = ImVec4(0.92f, 0.92f, 0.95f, 1.0f);
}

class $modify(MBLoadingLayer, LoadingLayer) {
    bool init(bool fromReload) {
        ImGuiCocos::get().setup([] {
            GUI::get()->setup();
        }).draw([] {
            GUI::get()->renderer();
        });

        return LoadingLayer::init(fromReload);
    }
};

// Keybind doang gak cukup di HP (gak ada keyboard fisik), jadi nambahin
// tombol fisik di pause menu buat toggle menu MacroBot - biar bisa dipake
// tanpa keyboard, sama kayak icon-icon mod lain yang nongol di pause menu.
class $modify(MBPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto* spr = ButtonSprite::create("Bot", "bigFont.fnt", "GJ_button_04.png", 0.9f);
        spr->setScale(0.65f);

        auto* btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(MBPauseLayer::onToggleMacroBot)
        );
        btn->setID("macrobot-toggle-button"_spr);

        auto* menu = CCMenu::create();
        menu->addChild(btn);
        menu->setContentSize(btn->getContentSize());
        menu->setAnchorPoint({0.5f, 0.5f});
        menu->setID("macrobot-toggle-menu"_spr);

        // taro di pojok kiri-bawah area pause menu, area yang biasanya kosong
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width * 0.5f - 200.f, winSize.height * 0.5f - 130.f});

        this->addChild(menu, 100);
    }

    void onToggleMacroBot(CCObject*) {
        GUI* gui = GUI::get();
        gui->visible = !gui->visible;
    }
};
