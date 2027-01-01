// Segitiga Terbang: tampilan, suara, dan input (C++17 + raylib).
// Aturan permainannya ada di permainan.hpp.
#include "permainan.hpp"
#include "raylib.h"

#include <deque>
#include <string>

const Color ORANYE{255, 112, 67, 255};
const Color MERAH{216, 67, 42, 255};
const Color KUNING{255, 214, 64, 255};
const Color BIRU_TUA{24, 62, 112, 255};
const Color BIRU_PERISAI{90, 220, 255, 255};

enum class Layar { Menu, Main, Jeda, Kalah };

float acak(float min, float maks) {
    return min + (maks - min) * GetRandomValue(0, 10000) / 10000.0f;
}

Vector2 vek(Titik t) { return {t.x, t.y}; }

void teksTengah(const std::string& teks, int y, int ukuran, Color warna) {
    DrawText(teks.c_str(), (LEBAR - MeasureText(teks.c_str(), ukuran)) / 2, y, ukuran, warna);
}

// ---------- Suara (dibuat lewat kode, tanpa file audio) ----------

struct Suara {
    Sound bintang{}, perisai{}, pecah{}, tabrak{}, kalah{};
    bool siap = false;

    // Nada yang meluncur dari frekuensi f0 ke f1 sambil mengecil.
    static Sound nada(float f0, float f1, float detik, float volume, bool kasar) {
        const int laju = 44100, n = static_cast<int>(detik * laju);
        std::vector<short> sampel(n);
        float fase = 0;
        for (int i = 0; i < n; ++i) {
            const float t = static_cast<float>(i) / n;
            fase += 2 * PI * (f0 + (f1 - f0) * t) / laju;
            float s = std::sin(fase);
            if (kasar) s = 0.5f * (s > 0 ? 1.0f : -1.0f) + 0.5f * acak(-1, 1);
            sampel[i] = static_cast<short>(s * volume * (1 - t) * 32000);
        }
        return LoadSoundFromWave(Wave{static_cast<unsigned>(n), laju, 16, 1, sampel.data()});
    }

    void muat() {
        InitAudioDevice();
        siap = IsAudioDeviceReady();
        if (!siap) return;  // tanpa perangkat audio, game tetap jalan
        bintang = nada(880, 1320, 0.14f, 0.35f, false);
        perisai = nada(440, 1100, 0.35f, 0.4f, false);
        pecah = nada(900, 300, 0.3f, 0.3f, false);
        tabrak = nada(220, 70, 0.35f, 0.35f, true);
        kalah = nada(320, 60, 0.9f, 0.4f, true);
    }

    void putar(const Sound& s, float tinggi = 1) const {
        if (!siap) return;
        SetSoundPitch(s, tinggi);
        PlaySound(s);
    }

    void tutup() {
        if (!siap) return;
        for (const Sound& s : {bintang, perisai, pecah, tabrak, kalah}) UnloadSound(s);
        CloseAudioDevice();
    }
};

// ---------- Latar langit ----------

void gambarAwan(Vector2 p, float skala, Color terang, Color bayangan) {
    struct Bulatan { float x, y, r; };
    static const Bulatan bentuk[] = {
        {-75, 12, 26}, {-40, -4, 38}, {5, -20, 50}, {50, -2, 38}, {82, 14, 24}};
    for (const auto& b : bentuk)
        DrawCircleV({p.x + b.x * skala, p.y + (b.y + 9) * skala}, b.r * skala, bayangan);
    for (const auto& b : bentuk)
        DrawCircleV({p.x + b.x * skala, p.y + b.y * skala}, b.r * skala * 0.95f, terang);
}

void gambarLautanAwan(float geser, float dasar, float radius, Color warna) {
    const float jarak = radius * 1.1f;
    const int awal = static_cast<int>(std::floor(geser / jarak)) - 2;
    const int jumlah = static_cast<int>(LEBAR / jarak) + 5;
    for (int i = awal; i < awal + jumlah; ++i) {
        const float r = radius * (1.0f + 0.25f * std::sin(i * 2.4f));
        DrawCircleV({i * jarak - geser, dasar + 12 * std::sin(i * 1.7f)}, r, warna);
    }
    DrawRectangle(0, static_cast<int>(dasar), LEBAR, TINGGI, warna);
}

struct Latar {
    struct Awan { float x, y, skala; };
    std::vector<Awan> awan;
    float jarak = 0;

    Latar() {
        for (int i = 0; i < 6; ++i)
            awan.push_back({i * 190.0f + acak(-50, 50), acak(50, 380), acak(0.35f, 0.6f)});
    }

    void update(float dt, float tingkat) {
        jarak += dt * tingkat;
        for (auto& a : awan) {
            a.x -= 70 * a.skala * tingkat * dt;
            if (a.x < -130 * a.skala) { a.x = LEBAR + 130 * a.skala; a.y = acak(50, 380); }
        }
    }

    void gambar() const {
        DrawRectangleGradientV(0, 0, LEBAR, TINGGI, Color{45, 125, 210, 255}, Color{190, 228, 250, 255});
        DrawCircleGradient(800, 115, 150, Color{255, 244, 190, 170}, Color{255, 244, 190, 0});
        DrawCircle(800, 115, 42, Color{255, 236, 150, 255});
        // Awan latar dibuat pucat supaya tidak tertukar dengan awan petir.
        for (const auto& a : awan)
            gambarAwan({a.x, a.y}, a.skala, Color{205, 231, 250, 255}, Color{178, 215, 243, 255});
        gambarLautanAwan(jarak * 60, 512, 40, Color{214, 232, 248, 255});
    }

    void gambarDepan() const { gambarLautanAwan(jarak * 150, 535, 34, WHITE); }
};

// ---------- Objek permainan ----------

void gambarSegitiga(Vector2 pusat, float sudut, float skala) {
    auto putar = [&](float x, float y) -> Vector2 {
        x *= skala; y *= skala;
        return {pusat.x + x * std::cos(sudut) - y * std::sin(sudut),
                pusat.y + x * std::sin(sudut) + y * std::cos(sudut)};
    };
    const Vector2 hidung = putar(52, 0), atas = putar(-36, -36), bawah = putar(-36, 36), tengah = putar(-36, 0);
    DrawTriangle(hidung, atas, tengah, ORANYE);
    DrawTriangle(hidung, tengah, bawah, MERAH);
}

void gambarBintang(Vector2 p, float r, float putaran, Color warna) {
    for (int i = 0; i < 5; ++i) {
        const float a = putaran + i * 2 * PI / 5 - PI / 2;
        const Vector2 ujung{p.x + r * std::cos(a), p.y + r * std::sin(a)};
        const Vector2 kiri{p.x + r * 0.5f * std::cos(a - PI / 5), p.y + r * 0.5f * std::sin(a - PI / 5)};
        const Vector2 kanan{p.x + r * 0.5f * std::cos(a + PI / 5), p.y + r * 0.5f * std::sin(a + PI / 5)};
        DrawTriangle(ujung, kiri, p, warna);
        DrawTriangle(ujung, p, kanan, warna);
    }
}

void gambarBurung(Vector2 p, float fase) {
    const Color badan{52, 48, 74, 255}, sayap{84, 78, 116, 255};
    const float kepak = 20 * std::sin(fase * 14);
    DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y), 20, 10, badan);
    DrawCircleV({p.x - 17, p.y - 5}, 9, badan);
    DrawTriangle({p.x - 24, p.y - 8}, {p.x - 36, p.y - 3}, {p.x - 24, p.y - 1}, KUNING);
    DrawTriangle({p.x + 15, p.y}, {p.x + 32, p.y + 7}, {p.x + 32, p.y - 7}, badan);
    DrawCircleV({p.x - 20, p.y - 7}, 2.5f, WHITE);
    // Urutan titik dibalik saat sayap turun, karena raylib hanya menggambar satu sisi.
    const Vector2 a{p.x - 8, p.y - 2}, b{p.x + 12, p.y - 2}, ujung{p.x + 8, p.y - 2 - kepak};
    if (kepak > 0) DrawTriangle(a, b, ujung, sayap);
    else DrawTriangle(a, ujung, b, sayap);
}

void gambarAwanPetir(Vector2 p, float fase) {
    const bool kilat = std::fmod(fase, 0.9f) < 0.25f;
    const Color petir = kilat ? Color{255, 246, 170, 255} : KUNING;
    DrawLineEx({p.x + 4, p.y + 12}, {p.x - 8, p.y + 32}, 6, petir);
    DrawLineEx({p.x - 9, p.y + 30}, {p.x + 8, p.y + 30}, 5, petir);
    DrawLineEx({p.x + 7, p.y + 29}, {p.x - 4, p.y + 50}, 5, petir);
    gambarAwan(p, 0.62f, kilat ? Color{112, 118, 142, 255} : Color{82, 88, 112, 255}, Color{52, 56, 78, 255});
}

void gambarPerisai(Vector2 p, float r) {
    DrawCircleV(p, r, Fade(BIRU_PERISAI, 0.25f));
    DrawRing(p, r - 3, r, 0, 360, 40, BIRU_PERISAI);
}

void gambarObjek(const Objek& o) {
    const Vector2 p = vek(o.pos);
    switch (o.jenis) {
        case Jenis::Bintang:
            gambarBintang(p, 18, 0.25f * std::sin(o.fase * 3), Color{214, 140, 20, 255});
            gambarBintang(p, 14, 0.25f * std::sin(o.fase * 3), KUNING);
            break;
        case Jenis::Perisai:
            gambarPerisai(p, 21 + 2 * std::sin(o.fase * 5));
            DrawPoly(p, 6, 10, 30, WHITE);
            break;
        case Jenis::Burung: gambarBurung(p, o.fase); break;
        case Jenis::AwanPetir: gambarAwanPetir(p, o.fase); break;
    }
}

// ---------- Efek ----------

struct Partikel { Vector2 pos, laju; float sisa, umur; Color warna; };
struct TeksMelayang { Vector2 pos; float sisa; std::string teks; };

struct Efek {
    std::vector<Partikel> partikel;
    std::vector<TeksMelayang> teks;
    std::deque<Vector2> jejak;
    float guncang = 0;

    void ledak(Titik p, int jumlah, float kuat, Color warna) {
        for (int i = 0; i < jumlah; ++i) {
            const float a = acak(0, 2 * PI), v = acak(0.3f, 1) * kuat, umur = acak(0.3f, 0.7f);
            partikel.push_back({vek(p), {v * std::cos(a), v * std::sin(a)}, umur, umur, warna});
        }
    }

    void update(float dt) {
        guncang = std::max(0.0f, guncang - dt);
        for (auto& p : partikel) {
            p.pos.x += p.laju.x * dt;
            p.pos.y += p.laju.y * dt;
            p.sisa -= dt;
        }
        for (auto& t : teks) { t.pos.y -= 50 * dt; t.sisa -= dt; }
        partikel.erase(std::remove_if(partikel.begin(), partikel.end(),
                                      [](const Partikel& p) { return p.sisa <= 0; }), partikel.end());
        teks.erase(std::remove_if(teks.begin(), teks.end(),
                                  [](const TeksMelayang& t) { return t.sisa <= 0; }), teks.end());
    }

    void tambahJejak(Titik p, float dt) {
        for (auto& j : jejak) j.x -= 300 * dt;
        jejak.push_front({p.x - 20, p.y});
        if (jejak.size() > 40) jejak.pop_back();
    }

    void gambarJejak() const {
        for (size_t i = 1; i < jejak.size(); ++i) {
            const float sisa = 1.0f - static_cast<float>(i) / jejak.size();
            DrawLineEx(jejak[i - 1], jejak[i], 2 + 9 * sisa, Fade(Color{255, 183, 120, 255}, 0.75f * sisa));
        }
    }

    void gambar() const {
        for (const auto& p : partikel) DrawCircleV(p.pos, 5 * p.sisa / p.umur + 1, p.warna);
        for (const auto& t : teks)
            DrawText(t.teks.c_str(), static_cast<int>(t.pos.x), static_cast<int>(t.pos.y), 22,
                     Fade(BIRU_TUA, std::min(1.0f, t.sisa * 2)));
    }
};

// ---------- Skor tertinggi ----------

std::string fileSkor() { return std::string(GetApplicationDirectory()) + "skor_tertinggi.txt"; }

int bacaSkor() {
    if (!FileExists(fileSkor().c_str())) return 0;
    char* isi = LoadFileText(fileSkor().c_str());
    const int skor = isi ? std::max(0, TextToInteger(isi)) : 0;
    UnloadFileText(isi);
    return skor;
}

void simpanSkor(int skor) {
    std::string isi = std::to_string(skor);
    SaveFileText(fileSkor().c_str(), isi.data());
}

// ---------- Input dan tampilan layar ----------

Kendali bacaKendali() {
    Kendali k;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) k.x += 1;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) k.x -= 1;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) k.y += 1;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) k.y -= 1;
    return k;
}

void gambarHUD(const Permainan& g, int terbaik) {
    DrawText(TextFormat("%d", g.skor()), 24, 18, 40, WHITE);
    DrawText(TextFormat("Terbaik %d", std::max(terbaik, g.skor())), 26, 60, 20, WHITE);
    if (g.kombo() > 1) DrawText(TextFormat("Kombo x%d", g.kombo()), 26, 86, 24, KUNING);
    const char* level = TextFormat("Level %d", g.level());
    DrawText(level, (LEBAR - MeasureText(level, 24)) / 2, 22, 24, WHITE);
    for (int i = 0; i < Permainan::NYAWA_AWAL; ++i) {
        const Vector2 p{LEBAR - 130.0f + i * 42, 34};
        if (i < g.nyawa) gambarSegitiga(p, -PI / 2, 0.36f);
        else DrawCircleV(p, 5, Fade(WHITE, 0.5f));
    }
}

void gambarPanel(int y, int tinggi) {
    DrawRectangleRounded({LEBAR / 2.0f - 280, static_cast<float>(y), 560, static_cast<float>(tinggi)},
                         0.1f, 10, Fade(BIRU_TUA, 0.85f));
}

void gambarMenu(float waktu, int terbaik) {
    teksTengah("SEGITIGA TERBANG", 62, 60, WHITE);
    gambarSegitiga({LEBAR / 2.0f, 172 + 8 * std::sin(waktu * 2)}, 0.15f * std::cos(waktu * 2), 0.9f);

    gambarPanel(232, 200);
    gambarBintang({250, 268}, 15, 0, KUNING);
    DrawText("Kumpulkan, 5 beruntun menaikkan kombo", 290, 258, 20, WHITE);
    gambarPerisai({250, 311}, 15);
    DrawText("Perisai, menahan satu tabrakan", 290, 301, 20, WHITE);
    gambarAwan({250, 352}, 0.24f, Color{150, 156, 180, 255}, Color{104, 110, 136, 255});
    DrawText("Hindari awan petir dan burung", 290, 344, 20, WHITE);
    teksTengah("Panah / WASD: terbang     P: jeda", 394, 20, KUNING);

    if (std::fmod(waktu, 1.2f) < 0.8f) teksTengah("Tekan SPASI untuk mulai", 446, 28, BIRU_TUA);
    if (terbaik > 0) teksTengah(TextFormat("Skor terbaik: %d", terbaik), 130, 20, WHITE);
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LEBAR, TINGGI, "Segitiga Terbang");
    SetTargetFPS(60);

    Suara suara;
    suara.muat();
    Latar latar;
    Efek efek;
    Permainan game(1);
    Layar layar = Layar::Menu;
    int terbaik = bacaSkor();
    bool rekorBaru = false;
    float waktuLayar = 0;  // detik sejak layar sekarang dibuka

    auto pindah = [&](Layar l) { layar = l; waktuLayar = 0; };
    auto mulai = [&] {
        game = Permainan(static_cast<unsigned>(GetRandomValue(1, 1000000000)));
        efek = Efek{};
        rekorBaru = false;
        pindah(Layar::Main);
    };

    while (!WindowShouldClose()) {
        const float dt = std::min(GetFrameTime(), 0.05f);
        waktuLayar += dt;
        const bool tombolMulai = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);
        const bool tombolJeda = IsKeyPressed(KEY_P);

        switch (layar) {
            case Layar::Menu:
                latar.update(dt, 1);
                if (tombolMulai) mulai();
                break;
            case Layar::Jeda:
                if (tombolJeda || tombolMulai) pindah(Layar::Main);
                break;
            case Layar::Kalah:
                latar.update(dt, 0.4f);
                efek.update(dt);
                // Tunggu sebentar supaya layar skor tidak terlewat tanpa sengaja.
                if (tombolMulai && waktuLayar > 0.6f) mulai();
                break;
            case Layar::Main:
                if (tombolJeda || !IsWindowFocused()) { pindah(Layar::Jeda); break; }
                game.update(dt, bacaKendali());
                latar.update(dt, game.tingkat());
                efek.update(dt);
                efek.tambahJejak(game.pemain, dt);
                for (const auto& p : game.peristiwa) {
                    switch (p.jenis) {
                        case Kejadian::AmbilBintang:
                            efek.ledak(p.pos, 8, 160, KUNING);
                            efek.teks.push_back({vek(p.pos), 0.8f, "+" + std::to_string(p.poin)});
                            suara.putar(suara.bintang, 1 + 0.12f * (game.kombo() - 1));
                            break;
                        case Kejadian::AmbilPerisai:
                            efek.ledak(p.pos, 14, 200, BIRU_PERISAI);
                            suara.putar(suara.perisai);
                            break;
                        case Kejadian::PerisaiPecah:
                            efek.ledak(p.pos, 24, 300, BIRU_PERISAI);
                            suara.putar(suara.pecah);
                            break;
                        case Kejadian::Tertabrak:
                            efek.ledak(p.pos, 24, 300, ORANYE);
                            efek.guncang = 0.35f;
                            suara.putar(suara.tabrak);
                            break;
                        case Kejadian::Kalah:
                            efek.ledak(p.pos, 60, 420, ORANYE);
                            efek.guncang = 0.5f;
                            suara.putar(suara.kalah);
                            if (game.skor() > terbaik) {
                                terbaik = game.skor();
                                rekorBaru = true;
                                simpanSkor(terbaik);
                            }
                            pindah(Layar::Kalah);
                            break;
                    }
                }
                break;
        }

        BeginDrawing();
        latar.gambar();
        if (layar == Layar::Menu) {
            latar.gambarDepan();
            gambarMenu(waktuLayar, terbaik);
        } else {
            Camera2D kamera{};
            kamera.zoom = 1;
            if (efek.guncang > 0 && layar != Layar::Jeda)
                kamera.offset = {acak(-14, 14) * efek.guncang, acak(-14, 14) * efek.guncang};
            BeginMode2D(kamera);
            for (const auto& o : game.objek) gambarObjek(o);
            // Berkedip selama kebal.
            if (!game.kalah()) {
                efek.gambarJejak();
                if (std::fmod(game.kebal, 0.2f) < 0.12f)
                    gambarSegitiga(vek(game.pemain), std::atan2(game.laju.y, 520.0f), 0.7f);
                if (game.perisai) gambarPerisai(vek(game.pemain), 46);
            }
            efek.gambar();
            EndMode2D();
            latar.gambarDepan();
            gambarHUD(game, terbaik);

            if (layar == Layar::Jeda) {
                gambarPanel(190, 140);
                teksTengah("JEDA", 212, 50, WHITE);
                teksTengah("Tekan P atau SPASI untuk lanjut", 284, 22, KUNING);
            } else if (layar == Layar::Kalah) {
                gambarPanel(140, 250);
                teksTengah("PERMAINAN SELESAI", 164, 40, WHITE);
                teksTengah(TextFormat("Skor: %d", game.skor()), 226, 36, KUNING);
                teksTengah(rekorBaru ? "Rekor baru!" : TextFormat("Skor terbaik: %d", terbaik), 278, 24,
                           rekorBaru ? ORANYE : WHITE);
                teksTengah("Tekan SPASI untuk main lagi", 338, 22, WHITE);
            }
        }
        EndDrawing();
    }

    suara.tutup();
    CloseWindow();
}
