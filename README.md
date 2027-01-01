# Segitiga Terbang 3D

Game 3D terbang di atas langit: kendalikan segitiga, kumpulkan bintang, dan hindari awan petir serta burung. Dibuat dengan C++17 dan [raylib](https://www.raylib.com/).

## Cara menjalankan

Butuh kartu grafis dengan OpenGL 3.3, compiler C++, CMake 3.16+, dan internet saat build pertama (raylib diunduh otomatis).

```bash
cmake -S . -B build
cmake --build build --config Release
```

Lalu jalankan:

- Linux / macOS / MinGW: `./build/segitiga_terbang`
- Windows (Visual Studio): `build\Release\segitiga_terbang.exe`

Di Ubuntu/Debian, pasang dulu:

```bash
sudo apt install build-essential cmake libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

## Kontrol

- Panah atau `WASD`: terbang
- `Spasi` / `Enter`: mulai, main lagi
- `P`: jeda / lanjut (otomatis jeda saat jendela tidak aktif)
- `Esc`: keluar

## Aturan

- Kamu punya 3 nyawa. Menabrak awan petir atau burung mengurangi satu nyawa dan menghapus kombo.
- Bintang bernilai 10 poin dikali kombo. Kombo naik tiap 5 bintang yang diambil tanpa tertabrak, maksimal x5.
- Perisai menahan satu tabrakan.
- Bertahan hidup memberi 2 poin per detik. Kecepatan terus naik sampai detik ke-90.
- Skor terbaik disimpan di `skor_tertinggi.txt` di sebelah file programnya.

## Kode

- `permainan.hpp`: aturan permainan, tanpa grafis
- `model.hpp`: model 3D dan shader, semuanya dibuat lewat kode
- `main.cpp`: kamera, tampilan, suara, dan input
- `tes.cpp`: tes otomatis, jalankan dengan `ctest --test-dir build -C Release`
