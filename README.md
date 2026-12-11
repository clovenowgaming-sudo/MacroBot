# MacroBot

Mod Geode buat Geometry Dash: record/replay macro (.gdr2), speedhack+TPS custom, dan trajectory ringan khusus mode terbang (ship/ufo/wave). Target: **Geode 6.1.0**, **GD 2.2091 android64**.

## Struktur project
```
MacroBot/
├── mod.json
├── CMakeLists.txt
├── about.md
├── src/
│   ├── Main.cpp            # entry point + keybind
│   ├── MacroBot.hpp        # state global (record/playback/speed/trajectory)
│   ├── Replay.hpp          # wrapper gdr2 (.gdr2)
│   ├── RecordManager.cpp   # hook perekaman input
│   ├── PlaybackManager.cpp # hook pemutaran macro
│   ├── PhysicsBypass.cpp   # speedhack & TPS custom
│   ├── SpeedhackAudio.cpp  # pitch audio ikut speed
│   ├── Trajectory.hpp/.cpp # proyeksi lintasan ringan
│   └── GUI.hpp/.cpp        # menu ImGui (glass style, touch-friendly)
├── libs/GDReplayFormat/    # library gdr2 (divendor langsung dari file yang kamu kasih)
└── .github/workflows/build.yml
```

## Cara build (GitHub Actions, otomatis)
1. Push folder ini ke repo GitHub baru (atau suruh aku bikinin repo + push kalau Termux/MCP kamu connect ke GitHub).
2. Actions bakal otomatis jalan (workflow `build.yml`), ngedownload Geode SDK, compile buat **Android64**, terus upload hasil `.zip`/`.geode` sebagai artifact.
3. Download artifact-nya, install ke Geode di HP lewat Geode Loader (taro file `.geode` ke folder mods, atau pake fitur import mod di app Geode).

## Cara pakai di game
- Tekan tombol **B** (default, bisa diganti di Geode Mod Settings) buat buka/tutup menu MacroBot.
- **Record**: pilih mode Record sebelum masuk level, main seperti biasa, keluar level / selesai level buat auto-save.
- **Playback**: load file replay `.gdr2` dari menu (nama file tanpa ekstensi), atau lanjut dari replay yang baru direkam.
- **Speedhack**: atur slider speed (0.1x–8x), opsional audio ikut pitch.
- **Trajectory**: aktifkan pas lagi di mode ship/ufo/wave, pilih preset Hemat kalau HP kamu kentang. Kalau garisnya kerasa gak akurat, buka "Kalibrasi fisika" dan sesuaikan gravitasi/dorongan manual.

## Catatan soal performa trajectory
Lag di xdBot biasanya karena trajectory-nya re-simulate fisika penuh tiap frame render. Di MacroBot, trajectory dihitung pakai rumus matematika langsung (bukan simulasi engine), dan digambar ulang cuma tiap beberapa tick (diatur lewat "Interval recalc"), jadi beban CPU/GPU-nya jauh lebih kecil — cocok buat HP spek rendah.

## Lisensi / etika
Source dasar (zBot) EULA-nya ngizinin build & modifikasi di device sendiri, tapi gak boleh didistribusikan ulang sebagai build orang lain. Dipakai di sini cuma sebagai basis teknis buat tool pribadi kamu sendiri.
