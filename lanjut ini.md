# Lanjutan Project: MacroBot (GD macro bot)

## Konteks request awal
User minta: tool bot GD yang bisa record/replay macro sesuai TPS, ada speedhack, ada fitur trajectory yang RINGAN di hp kentang (xdBot-nya lag), format replay pake `.gdr2` (GDReplayFormat v2), source code dasar pake `zBot` (FigmentBoy), target **Geode 6.1.0** + **GD 2.2091 android64**.

User kasih 2 file upload:
- `zBot-main.zip` (source zBot asli, dipakai sebagai basis)
- `GDReplayFormat-gdr2.zip` (library gdr2, divendor langsung ke project, bukan CPM fetch)

## Status: SUDAH DIBUAT (source lengkap, BELUM di-compile/test di CI)
Project jadi dengan nama **MacroBot** (id mod: `vinz.macrobot`), lokasi kerja: `/home/claude/work/MacroBot/`.

File yang sudah dibuat:
- `mod.json` (geode 6.1.0, gd android 2.2091)
- `CMakeLists.txt` (vendor `libs/GDReplayFormat` lokal + CPM `gd-imgui-cocos` buat menu)
- `libs/GDReplayFormat/` (copy header gdr2 dari upload user + CMakeLists sendiri)
- `src/MacroBot.hpp` — state global (state record/playback, tps, speed/speedhack, trajectory config+konstanta fisika approx)
- `src/Replay.hpp` — wrapper `gdr::Replay` buat simpan/load file `.gdr2`
- `src/RecordManager.cpp` — hook `handleButton`, `resetLevel`, `levelComplete`, `onExit` buat rekam input
- `src/PlaybackManager.cpp` — hook `processCommands`/`resetLevel` buat muter macro
- `src/PhysicsBypass.cpp` — speedhack + TPS custom (multi-tick per frame, skip render buat sub-tick)
- `src/SpeedhackAudio.cpp` — pitch FMOD ikut speed
- `src/Trajectory.hpp/.cpp` — trajectory RINGAN: cuma aktif di mode ship/ufo/wave (gravitasi+dorongan doang, gak butuh collision), hitung pakai kinematika matematis (bukan re-simulate engine), redraw cuma tiap N tick (configurable), ada preset kualitas Hemat/Normal/Halus
- `src/GUI.cpp/.hpp` — menu ImGui "glass style" (touch friendly), berisi panel state/speed/trajectory/replay save-load
- `src/Main.cpp` — keybind listener (toggle menu, frame advance)
- `about.md`, `README.md` (bahasa Indonesia, penjelasan cara build & pakai)
- `.github/workflows/build.yml` — build otomatis Android64 via `geode-sdk/geode-build-action`

## Update: trajectory udah dibikin collision-aware
Trajectory sekarang cek tabrakan ke object Solid/Hazard di sekitar player (AABB sederhana), pakai cache object (`TrajectoryManager::nearbyObjects`, refresh tiap `trajObjectRefreshInterval` tick) biar gak scan semua object level tiap gambar ulang. Toggle "Collision-aware" di menu bisa dimatiin buat balik ke mode math murni (paling ringan).

**PENTING - bagian paling rawan error compile:** fungsi `TrajectoryManager::isCollidable()` di `src/Trajectory.cpp` pakai `obj->m_objectType` dan enum `GameObjectType::Solid / InvertedSolid / Hazard`. Ini ditulis berdasarkan pola umum binding GD, TAPI belum divalidasi langsung ke binding resmi Geode buat GD 2.2091. Kalau CI error di bagian ini:
- Cek nama field/enum yang bener di `GameObject.hpp` hasil generate Geode SDK (biasanya di `$GEODE_SDK/.../Geode/binding/GameObject.hpp` atau sejenisnya pas CI jalan, errornya bakal nunjuk persis).
- Ganti nama enum/field di `isCollidable()` sesuai yang bener, logic lainnya (AABB check, cache, dll) gak perlu diubah.

Aku UDAH cek manual sintaks (brace/paren/bracket balance, include yang kepake) pake script Python di semua file `src/*.cpp` dan `*.hpp` - semua lolos. TAPI ini BUKAN compile test beneran karena sandbox ini gak ada akses internet buat download Geode SDK + header GD asli, jadi nama binding/symbol (`m_objectType`, `m_isBird`, `m_isDart`, dst) belum tervalidasi ke compiler sungguhan. Compile test yang valid cuma lewat GitHub Actions CI (`.github/workflows/build.yml`) yang udah disiapin.

## Belum dikerjakan / langkah selanjutnya
1. **Belum pernah di-compile beneran** (lihat catatan di atas) — kemungkinan besar error pertama ada di `isCollidable()` (nama enum GameObjectType) atau nama field PlayerObject (`m_isBird`, `m_isDart`, `m_platformerXVelocity`). Pola kerja: push → lihat error CI → fix → push lagi.
2. Belum dites apakah `gd-imgui-cocos` commit hash `b93f08ccef778a53ebba09b20c347f6a63980119` kompatibel sama Geode 6.1.0 (dipilih karena udah kepake di project VBot/uvBot user sebelumnya, tapi itu geode versi beda — mungkin perlu commit/versi lebih baru).
3. Belum ada icon/logo custom (pakai default Geode).
4. Trajectory collision-aware baru scope ship/ufo/wave, pakai AABB kotak-vs-kotak (bukan slope-aware, bukan replika exact collision engine GD). Kalau user mau trajectory cube/ball juga, perlu desain beda lagi (butuh tau kapan kaki nyentuh lantai).
5. Belum dibikinin repo GitHub-nya — kalau user minta "bikin repo & push", tinggal zip folder `/home/claude/work/MacroBot` terus push pakai `gh` + `git` (pola yang sama kayak project-project lain di memory user).

## File project
Seluruh source ada di artifact zip yang sudah/akan dikirim ke user di chat ini (`MacroBot.zip`). Kalau lanjut di sesi/akun lain, minta user upload ulang zip itu supaya AI penerus punya source lengkapnya.
