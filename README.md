# Segitiga Terbang

Animasi segitiga terbang di atas langit, dibuat dengan C++17 dan [raylib](https://www.raylib.com/).

## Cara menjalankan

Butuh compiler C++, CMake 3.16+, dan internet saat build pertama (raylib diunduh otomatis).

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

- `Spasi`: jeda / lanjut
- `Esc`: keluar
