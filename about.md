# MacroBot

Tool record/replay macro buat Geometry Dash, basis dari zBot (sumber terbuka, EULA zBot ngizinin build/modif sendiri di device sendiri), diadaptasi untuk Geode 6.1.0 + GD 2.2091 android64.

## Fitur
- **Record/Playback** input sesuai TPS yang dipilih (bukan cuma 240 default).
- **Format replay `.gdr2`** (GDReplayFormat versi 2), compact & extensible.
- **Speedhack** (kecepatan game + opsional pitch audio ikut).
- **Frame Advance** buat navigasi frame-by-frame pas practice.
- **Trajectory ringan & collision-aware** khusus mode terbang (ship/ufo/wave): nunjukin 2 garis proyeksi (tahan tombol vs lepas tombol), berhenti + nandain titik X kalau diprediksi nabrak block/hazard. Posisi dihitung pakai rumus kinematika sederhana (bukan re-simulate seluruh engine tiap frame), dan object di sekitar player di-cache (gak scan semua object level tiap gambar ulang) — jadi tetep ringan meski sekarang udah collision-aware. Ada 3 preset kualitas (Hemat/Normal/Halus), toggle collision-aware bisa dimatiin buat mode paling ringan, plus interval recalculation & cache yang bisa diatur manual.

## Keterbatasan trajectory (penting)
- Cuma aktif di mode ship/ufo/wave (murni gravitasi+dorongan), bukan cube/ball yang butuh tau kapan nyentuh lantai buat reset lompatan.
- Collision check-nya pakai AABB sederhana (kotak vs kotak) terhadap object bertipe Solid/Hazard, BUKAN replika persis sistem collision asli GD (gak ada slope-aware, gak proses trigger apapun).
- Konstanta fisikanya approksimasi dan bisa dikalibrasi manual lewat menu kalau kerasa kurang pas.
- Nama field `m_objectType`/`GameObjectType::Solid`/`Hazard` dipakai buat filter object — kalau pas compile ternyata namanya beda di binding GD 2.2091, itu bagian yang paling mungkin perlu disesuaikan (lihat `lanjut ini.md`).
