#pragma once
#include <Geode/Geode.hpp>
#include <gdr/gdr.hpp>
#include <filesystem>
#include <algorithm>
#include <utility>

using namespace geode::prelude;

struct MacroInput : gdr::Input<> {
    MacroInput() = default;
    MacroInput(uint64_t frame, uint8_t button, bool player2, bool down)
        : Input(frame, button, player2, down) {}
};

class MacroReplay : public gdr::Replay<MacroReplay, MacroInput> {
public:
    std::string fileName;

    MacroReplay() : Replay("MacroBot", 1) {}

    // Geode v6 ganti Mod::getSaveDir() jadi asp::fs::Path (bukan
    // std::filesystem::path lagi). gdr2 (library pihak ketiga yang kita
    // vendor) masih minta std::filesystem::path, jadi kita jembatanin lewat
    // Path::toStdPath() di satu titik ini aja - sisanya kode tetep pakai
    // std::filesystem::path seperti biasa.
    static std::filesystem::path replaysDir() {
        asp::fs::Path dir = Mod::get()->getSaveDir() / "replays";

        if (asp::fs::createDirAll(dir).isErr()) {
            log::warn("Gagal bikin folder replays (mungkin udah ada, aman diabaikan)");
        }

        return dir.toStdPath();
    }

    // Catatan: ekstensi .gdr2 dipakai sesuai rekomendasi resmi GDReplayFormat
    // buat bedain dari file .gdr lama (format v1).
    geode::Result<> saveToFile(std::string const& name) {
        fileName = name;

        if (auto* acc = GJAccountManager::get()) {
            author = acc->m_username;
        }

        if (!inputs.empty()) {
            sortInputs();
            duration = static_cast<float>(inputs.back().frame / framerate);
        }

        auto path = replaysDir() / (name + ".gdr2");
        auto res = exportData(path);
        if (res.isErr()) {
            return geode::Err(res.unwrapErr());
        }
        return geode::Ok();
    }

    static geode::Result<MacroReplay*> loadFromFile(std::string const& name) {
        auto path = replaysDir() / (name + ".gdr2");
        if (!std::filesystem::exists(path)) {
            // kalau user udah nulis sendiri nama + ekstensinya
            auto alt = replaysDir() / name;
            if (!std::filesystem::exists(alt)) {
                return geode::Err("File replay '" + name + "' gak ketemu di folder replays");
            }
            path = alt;
        }

        auto res = MacroReplay::importData(path);
        if (res.isErr()) {
            return geode::Err(res.unwrapErr());
        }

        auto* replay = new MacroReplay(std::move(res).unwrap());
        replay->fileName = name;
        return geode::Ok(replay);
    }

    void purgeAfter(uint64_t frame) {
        inputs.erase(std::remove_if(inputs.begin(), inputs.end(), [frame](MacroInput const& in) {
            return in.frame >= frame;
        }), inputs.end());
    }

    void addInput(uint64_t frame, int button, bool player2, bool down) {
        inputs.emplace_back(frame, static_cast<uint8_t>(button), player2, down);
    }
};
