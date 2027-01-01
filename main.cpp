// Animasi segitiga terbang di atas langit (C++17 + raylib)
#include "raylib.h"

#include <cmath>
#include <deque>
#include <vector>

constexpr int LEBAR = 960;
constexpr int TINGGI = 540;

float acak(float min, float maks) {
    return min + (maks - min) * GetRandomValue(0, 10000) / 10000.0f;
}

struct Awan {
    float x, y, skala, kecepatan;
    Color terang, bayangan;

    void update(float dt) {
        x -= kecepatan * dt;
        if (x < -130 * skala) x = LEBAR + 130 * skala;  // muncul lagi dari kanan
    }

    void gambar() const {
        struct Bulatan { float x, y, r; };
        static const Bulatan bentuk[] = {
            {-75, 12, 26}, {-40, -4, 38}, {5, -20, 50}, {50, -2, 38}, {82, 14, 24}};
        // Bayangan digambar dulu, lalu bagian terang sedikit di atasnya.
        for (const auto& b : bentuk)
            DrawCircleV({x + b.x * skala, y + (b.y + 9) * skala}, b.r * skala, bayangan);
        for (const auto& b : bentuk)
            DrawCircleV({x + b.x * skala, y + b.y * skala}, b.r * skala * 0.95f, terang);
    }
};

// Lautan awan di bawah, supaya segitiga terasa terbang tinggi.
void gambarLautanAwan(float waktu, float dasar, float kecepatan, float radius, Color warna) {
    const float jarak = radius * 1.1f;
    const float geser = waktu * kecepatan;
    const int awal = static_cast<int>(std::floor(geser / jarak)) - 2;
    const int jumlah = static_cast<int>(LEBAR / jarak) + 5;
    for (int i = awal; i < awal + jumlah; ++i) {
        const float r = radius * (1.0f + 0.25f * std::sin(i * 2.4f));
        DrawCircleV({i * jarak - geser, dasar + 12 * std::sin(i * 1.7f)}, r, warna);
    }
    DrawRectangle(0, static_cast<int>(dasar), LEBAR, TINGGI, warna);
}

Vector2 posisiSegitiga(float t) {
    return {LEBAR * 0.5f + 190 * std::sin(t * 0.55f),
            TINGGI * 0.42f + 75 * std::sin(t * 1.3f) + 18 * std::sin(t * 2.9f)};
}

void gambarSegitiga(Vector2 pusat, float sudut) {
    auto putar = [&](float x, float y) -> Vector2 {
        return {pusat.x + x * std::cos(sudut) - y * std::sin(sudut),
                pusat.y + x * std::sin(sudut) + y * std::cos(sudut)};
    };
    const Vector2 hidung = putar(52, 0);
    const Vector2 atas = putar(-36, -36);
    const Vector2 bawah = putar(-36, 36);
    const Vector2 tengah = putar(-36, 0);

    // Dua warna membuat segitiga tampak punya sisi terang dan gelap.
    DrawTriangle(hidung, atas, tengah, Color{255, 112, 67, 255});
    DrawTriangle(hidung, tengah, bawah, Color{216, 67, 42, 255});
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LEBAR, TINGGI, "Segitiga Terbang");
    SetTargetFPS(60);

    std::vector<Awan> awan;
    for (int i = 0; i < 5; ++i)  // awan jauh: kecil dan lambat
        awan.push_back({i * 230.0f + acak(-50, 50), acak(60, 300), acak(0.35f, 0.5f),
                        acak(25, 40), Color{205, 231, 250, 255}, Color{178, 215, 243, 255}});
    for (int i = 0; i < 3; ++i)  // awan dekat: besar dan cepat
        awan.push_back({i * 400.0f + acak(-60, 60), acak(90, 360), acak(0.8f, 1.1f),
                        acak(90, 130), Color{255, 255, 255, 255}, Color{205, 224, 242, 255}});

    std::deque<Vector2> jejak;
    float waktu = 0;
    bool jeda = false;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) jeda = !jeda;

        if (!jeda) {
            const float dt = std::fmin(GetFrameTime(), 0.05f);
            waktu += dt;
            for (auto& a : awan) a.update(dt);
            for (auto& p : jejak) p.x -= 260 * dt;  // jejak tertinggal di belakang
            const Vector2 p = posisiSegitiga(waktu);
            jejak.push_front({p.x - 30, p.y});
            if (jejak.size() > 55) jejak.pop_back();
        }

        // Hidung segitiga mengikuti arah geraknya.
        const Vector2 pos = posisiSegitiga(waktu);
        const Vector2 depan = posisiSegitiga(waktu + 0.02f);
        const float sudut = std::atan2((depan.y - pos.y) / 0.02f, 260.0f);

        BeginDrawing();
        DrawRectangleGradientV(0, 0, LEBAR, TINGGI, Color{45, 125, 210, 255},
                               Color{190, 228, 250, 255});

        DrawCircleGradient(800, 95, 150, Color{255, 244, 190, 170}, Color{255, 244, 190, 0});
        DrawCircle(800, 95, 42, Color{255, 236, 150, 255});

        for (const auto& a : awan) a.gambar();
        gambarLautanAwan(waktu, 500, 60, 48, Color{214, 232, 248, 255});

        for (size_t i = 1; i < jejak.size(); ++i) {
            const float sisa = 1.0f - static_cast<float>(i) / jejak.size();
            DrawLineEx(jejak[i - 1], jejak[i], 2 + 12 * sisa, Fade(Color{255, 183, 120, 255}, 0.75f * sisa));
        }
        gambarSegitiga(pos, sudut);

        gambarLautanAwan(waktu, 530, 150, 42, WHITE);
        EndDrawing();
    }

    CloseWindow();
}
