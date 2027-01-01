// Segitiga Terbang 3D: tampilan, suara, dan input (C++17 + raylib).
// Aturan permainannya ada di permainan.hpp, model 3D-nya di model.hpp.
#include "model.hpp"
#include "permainan.hpp"

#include <deque>
#include <string>

constexpr int LEBAR = 960;
constexpr int TINGGI = 540;
const Color BIRU_TUA{24, 62, 112, 255};

enum class Layar { Menu, Main, Jeda, Kalah };

float acak(float min, float maks) {
    return min + (maks - min) * GetRandomValue(0, 10000) / 10000.0f;
}

Vector3 vek(Titik t) { return {t.x, t.y, t.z}; }

Matrix letak(Vector3 p, float skala = 1, Vector3 putaran = {0, 0, 0}) {
    return MatrixMultiply(MatrixMultiply(MatrixScale(skala, skala, skala), MatrixRotateXYZ(putaran)),
                          MatrixTranslate(p.x, p.y, p.z));
}

void teks(const std::string& isi, int x, int y, int ukuran, Color warna) {
    const int geser = std::max(1, ukuran / 14);  // bayangan supaya terbaca di atas awan
    DrawText(isi.c_str(), x + geser, y + geser, ukuran, Fade(BIRU_TUA, 0.6f * warna.a / 255.0f));
    DrawText(isi.c_str(), x, y, ukuran, warna);
}

void teksTengah(const std::string& isi, int y, int ukuran, Color warna) {
    teks(isi, (LEBAR - MeasureText(isi.c_str(), ukuran)) / 2, y, ukuran, warna);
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

// ---------- Langit ----------

struct Langit {
    std::vector<Vector3> awan;
    float jarak = 0;

    // Awan hias selalu di luar jalur terbang, jadi tidak tertukar dengan rintangan.
    static Vector3 awanAcak(float z) {
        const float sisi = acak(0, 1) < 0.5f ? -1.0f : 1.0f;
        return {sisi * acak(19, 60), acak(-3, 20), z};
    }

    Langit() {
        for (int i = 0; i < 26; ++i) awan.push_back(awanAcak(-i * 9.0f));
    }

    void update(float maju) {
        jarak = std::fmod(jarak + maju, PANJANG_LAUTAN);
        for (auto& a : awan) {
            a.z += maju;
            if (a.z > 15) a = awanAcak(-220);
        }
    }

    void gambar(Galeri& g, Vector3 kamera) const {
        g.gambarLangit(kamera);
        for (int i = -5; i < 1; ++i) g.gambar(g.lautan, letak({0, -12, i * PANJANG_LAUTAN + jarak}), {Color{218, 232, 250, 255}});
        for (size_t i = 0; i < awan.size(); ++i)
            g.gambar(g.awan, letak(awan[i], 1.5f + (i % 4) * 0.5f, {0, i * 1.3f, 0}));
    }
};

// ---------- Objek permainan ----------

void gambarPerisai(Galeri& g, Vector3 p, float r, float pudar = 0) {
    g.gambar(g.bola, letak(p, r), {BIRU_PERISAI, 0, pudar, true});
}

void gambarBurung(Galeri& g, Vector3 p, float fase, float skala, float pudar = 0) {
    const float kepak = 0.65f * std::sin(fase * 11);
    const Vector3 badan{p.x, p.y - 0.15f * std::sin(fase * 11) * skala, p.z};
    g.gambar(g.burung, letak(badan, skala), {WHITE, 0, pudar});
    g.gambar(g.sayapKiri, letak(badan, skala, {0, 0, -kepak}), {WHITE, 0, pudar});
    g.gambar(g.sayapKanan, letak(badan, skala, {0, 0, kepak}), {WHITE, 0, pudar});
}

void gambarAwanPetir(Galeri& g, Vector3 p, float fase, float skala, float pudar = 0) {
    const bool kilat = std::fmod(fase, 0.9f) < 0.2f;
    g.gambar(g.awanPetir, letak(p, skala), {kilat ? Color{255, 255, 255, 255} : Color{205, 205, 215, 255},
                                          kilat ? 0.5f : 0.0f, pudar});
    g.gambar(g.petir, letak(p, skala), {kilat ? Color{255, 250, 190, 255} : KUNING, 1, pudar});
}

void gambarBintang(Galeri& g, Vector3 p, float fase, float skala, float pudar = 0) {
    g.gambar(g.bintang, letak(p, skala, {0, fase * 2.5f, 0}), {WHITE, 0.35f, pudar});
}

void gambarObjek(Galeri& g, const Objek& o) {
    const Vector3 p = vek(o.pos);
    // Yang sudah lewat memudar supaya tidak menutupi pandangan.
    const float pudar = std::clamp((o.pos.z - 1) / 4, 0.0f, 1.0f);
    switch (o.jenis) {
        case Jenis::Bintang: gambarBintang(g, p, o.fase, 1, pudar); break;
        case Jenis::Burung: gambarBurung(g, p, o.fase, 1, pudar); break;
        case Jenis::AwanPetir: gambarAwanPetir(g, p, o.fase, 1, pudar); break;
        case Jenis::Perisai:
            g.gambar(g.permata, letak(p, 1, {0, o.fase * 2, 0.3f}), {WHITE, 0.3f, pudar});
            g.gambar(g.cincin, letak(p, 1, {0, o.fase, 0}), {BIRU_PERISAI, 0.5f, pudar});
            break;
    }
}

// ---------- Efek ----------

struct Partikel { Vector3 pos, laju; float sisa, umur; Color warna; };
struct TeksMelayang { Vector3 pos; float sisa; std::string isi; };

struct Efek {
    std::vector<Partikel> partikel;
    std::vector<TeksMelayang> melayang;
    std::deque<Vector3> jejak[2];  // satu untuk tiap ujung sayap
    float guncang = 0;

    void ledak(Titik p, int jumlah, float kuat, Color warna) {
        for (int i = 0; i < jumlah; ++i) {
            const Vector3 arah = Vector3Normalize({acak(-1, 1), acak(-1, 1), acak(-1, 1)});
            const float umur = acak(0.3f, 0.8f);
            partikel.push_back({vek(p), Vector3Scale(arah, acak(0.3f, 1) * kuat), umur, umur, warna});
        }
    }

    void update(float dt, float maju) {
        guncang = std::max(0.0f, guncang - dt);
        for (auto& p : partikel) {
            p.pos = Vector3Add(p.pos, Vector3Scale(p.laju, dt));
            p.sisa -= dt;
        }
        for (auto& t : melayang) { t.pos.y += 2 * dt; t.sisa -= dt; }
        for (auto& j : jejak) {
            for (auto& p : j) p.z += maju * 0.5f;
            while (!j.empty() && j.back().z > 7) j.pop_back();
        }
        partikel.erase(std::remove_if(partikel.begin(), partikel.end(),
                                      [](const Partikel& p) { return p.sisa <= 0; }), partikel.end());
        melayang.erase(std::remove_if(melayang.begin(), melayang.end(),
                                      [](const TeksMelayang& t) { return t.sisa <= 0; }), melayang.end());
    }

    void tambahJejak(const Matrix& pemain) {
        jejak[0].push_front(Vector3Transform({-1.15f, -0.4f, 0.9f}, pemain));
        jejak[1].push_front(Vector3Transform({1.15f, -0.4f, 0.9f}, pemain));
    }

    void gambarPartikel(Galeri& g) const {
        for (const auto& p : partikel)
            g.gambar(g.serpihan, letak(p.pos, 0.28f * p.sisa / p.umur + 0.04f, {p.sisa * 9, p.sisa * 7, 0}),
                     {p.warna, 0.4f});
    }

    void gambarJejak() const {
        rlDisableBackfaceCulling();
        rlDisableDepthMask();
        for (const auto& j : jejak) {
            for (size_t i = 1; i < j.size(); ++i) {
                const Vector3 a = j[i - 1], b = j[i];
                const float sisa = std::clamp(1 - a.z / 7, 0.0f, 1.0f), w = 0.13f * sisa;
                const Color c = Fade(Color{255, 190, 130, 255}, 0.7f * sisa);
                DrawTriangle3D({a.x - w, a.y, a.z}, {b.x - w, b.y, b.z}, {b.x + w, b.y, b.z}, c);
                DrawTriangle3D({a.x - w, a.y, a.z}, {b.x + w, b.y, b.z}, {a.x + w, a.y, a.z}, c);
            }
        }
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
        rlEnableBackfaceCulling();
    }

    void gambarTeks(const Camera3D& kamera) const {
        for (const auto& t : melayang) {
            const Vector2 p = GetWorldToScreen(t.pos, kamera);
            teks(t.isi, static_cast<int>(p.x), static_cast<int>(p.y), 24, Fade(KUNING, std::min(1.0f, t.sisa * 2)));
        }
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
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) k.y -= 1;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) k.y += 1;
    return k;
}

// Kamera datar untuk ikon 3D di atas antarmuka: 1 satuan = 1 piksel layar.
// Ikonnya dekat sekali dengan kamera, jadi selalu tampil di depan dunia 3D.
void mulaiIkon(Galeri& g) {
    Camera3D k{};
    k.position = {0, 0, 50};
    k.up = {0, 1, 0};
    k.fovy = TINGGI;
    k.projection = CAMERA_ORTHOGRAPHIC;
    BeginMode3D(k);
    g.aturKamera(k, false);
}

Vector3 diLayar(float x, float y) { return {x - LEBAR / 2.0f, TINGGI / 2.0f - y, 0}; }

void gambarHUD(Galeri& g, const Permainan& game, int terbaik, float waktu) {
    teks(TextFormat("%d", game.skor()), 24, 18, 40, WHITE);
    teks(TextFormat("Terbaik %d", std::max(terbaik, game.skor())), 26, 60, 20, WHITE);
    if (game.kombo() > 1) teks(TextFormat("Kombo x%d", game.kombo()), 26, 86, 24, KUNING);
    teksTengah(TextFormat("Level %d", game.level()), 22, 24, WHITE);
    mulaiIkon(g);
    for (int i = 0; i < Permainan::NYAWA_AWAL; ++i) {
        const Vector3 p = diLayar(LEBAR - 130.0f + i * 44, 36);
        if (i < game.nyawa) g.gambar(g.segitiga, letak(p, 12, {PI / 2, waktu * 1.5f, 0}), {WHITE, 0.3f});
        else g.gambar(g.bola, letak(p, 4), {WHITE, 1});
    }
    EndMode3D();
}

void gambarPanel(int y, int tinggi) {
    DrawRectangleRounded({LEBAR / 2.0f - 280, static_cast<float>(y), 560, static_cast<float>(tinggi)},
                         0.1f, 10, Fade(BIRU_TUA, 0.85f));
}

void gambarMenu(Galeri& g, float waktu, int terbaik) {
    teksTengah("SEGITIGA TERBANG 3D", 40, 60, WHITE);
    if (terbaik > 0) teksTengah(TextFormat("Skor terbaik: %d", terbaik), 106, 20, WHITE);

    gambarPanel(262, 180);
    DrawText("Kumpulkan, 5 bintang menaikkan kombo", 290, 282, 20, WHITE);
    DrawText("Perisai, menahan satu tabrakan", 290, 322, 20, WHITE);
    DrawText("Hindari awan petir dan burung", 290, 362, 20, WHITE);
    teksTengah("Panah / WASD: terbang     P: jeda", 406, 20, KUNING);
    if (std::fmod(waktu, 1.2f) < 0.8f) {
        const char* ajakan = "Tekan SPASI untuk mulai";
        DrawText(ajakan, (LEBAR - MeasureText(ajakan, 28)) / 2, 462, 28, BIRU_TUA);
    }

    mulaiIkon(g);
    gambarBintang(g, diLayar(250, 292), waktu, 18);
    g.gambar(g.permata, letak(diLayar(250, 331), 13, {0, waktu * 2, 0.3f}), {WHITE, 0.3f});
    g.gambar(g.cincin, letak(diLayar(250, 331), 13, {0, waktu, 0}), {BIRU_PERISAI, 0.5f});
    gambarAwanPetir(g, diLayar(250, 370), waktu, 8);
    EndMode3D();
}

Matrix letakPemain(const Permainan& game) {
    // Hidung mengikuti arah terbang dan badan miring saat berbelok.
    return letak(vek(game.pemain), 1, {game.laju.y * 0.035f, -game.laju.x * 0.03f, -game.laju.x * 0.055f});
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LEBAR, TINGGI, "Segitiga Terbang 3D");
    SetTargetFPS(60);

    Suara suara;
    suara.muat();
    rlSetClipPlanes(0.1, 600);
    Galeri galeri;
    galeri.muat();
    Langit langit;
    Efek efek;
    Permainan game(1);
    Layar layar = Layar::Menu;
    int terbaik = bacaSkor();
    bool rekorBaru = false;
    float waktuLayar = 0;  // detik sejak layar sekarang dibuka
    float waktuTotal = 0;
    Camera3D kamera{};
    kamera.up = {0, 1, 0};
    kamera.projection = CAMERA_PERSPECTIVE;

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
        waktuTotal += dt;
        const bool tombolMulai = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);
        const bool tombolJeda = IsKeyPressed(KEY_P);

        switch (layar) {
            case Layar::Menu:
                langit.update(20 * dt);
                if (tombolMulai) mulai();
                break;
            case Layar::Jeda:
                if (tombolJeda || tombolMulai) pindah(Layar::Main);
                break;
            case Layar::Kalah:
                langit.update(10 * dt);
                efek.update(dt, 10 * dt);
                // Tunggu sebentar supaya layar skor tidak terlewat tanpa sengaja.
                if (tombolMulai && waktuLayar > 0.6f) mulai();
                break;
            case Layar::Main:
                if (tombolJeda || !IsWindowFocused()) { pindah(Layar::Jeda); break; }
                game.update(dt, bacaKendali());
                langit.update(game.kecepatanMaju() * dt);
                efek.update(dt, game.kecepatanMaju() * dt);
                efek.tambahJejak(letakPemain(game));
                for (const auto& p : game.peristiwa) {
                    switch (p.jenis) {
                        case Kejadian::AmbilBintang:
                            efek.ledak(p.pos, 10, 7, KUNING);
                            efek.melayang.push_back({vek(p.pos), 0.8f, "+" + std::to_string(p.poin)});
                            suara.putar(suara.bintang, 1 + 0.12f * (game.kombo() - 1));
                            break;
                        case Kejadian::AmbilPerisai:
                            efek.ledak(p.pos, 16, 9, BIRU_PERISAI);
                            suara.putar(suara.perisai);
                            break;
                        case Kejadian::PerisaiPecah:
                            efek.ledak(p.pos, 30, 13, BIRU_PERISAI);
                            suara.putar(suara.pecah);
                            break;
                        case Kejadian::Tertabrak:
                            efek.ledak(p.pos, 30, 13, ORANYE);
                            efek.guncang = 0.35f;
                            suara.putar(suara.tabrak);
                            break;
                        case Kejadian::Kalah:
                            efek.ledak(p.pos, 70, 18, ORANYE);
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

        // Kamera mengikuti dari belakang, sedikit tertinggal dari gerakan pemain.
        const Titik ikut = layar == Layar::Menu ? Titik{} : game.pemain;
        kamera.position = {ikut.x * 0.8f, ikut.y * 0.75f + 2.6f, 9};
        kamera.target = {ikut.x * 0.85f, ikut.y * 0.8f + 0.6f, -12};
        kamera.fovy = 55 + (layar == Layar::Menu ? 0 : 10 * (game.tingkat() - 1));
        if (efek.guncang > 0 && layar != Layar::Jeda) {
            kamera.position.x += acak(-1, 1) * efek.guncang;
            kamera.position.y += acak(-1, 1) * efek.guncang;
        }

        BeginDrawing();
        ClearBackground(CAKRAWALA);
        BeginMode3D(kamera);
        galeri.aturKamera(kamera, true);
        langit.gambar(galeri, kamera.position);
        if (layar == Layar::Menu) {
            const Vector3 p{0, 2.75f + 0.1f * std::sin(waktuTotal * 2), 1.5f};
            galeri.gambar(galeri.segitiga, letak(p, 0.62f, {0.25f, waktuTotal, 0.15f * std::sin(waktuTotal * 1.3f)}));
        } else {
            for (const auto& o : game.objek) gambarObjek(galeri, o);
            efek.gambarPartikel(galeri);
            if (!game.kalah()) {
                efek.gambarJejak();
                // Berkedip selama kebal.
                if (std::fmod(game.kebal, 0.2f) < 0.12f) galeri.gambar(galeri.segitiga, letakPemain(game));
                if (game.perisai) gambarPerisai(galeri, vek(game.pemain), 2);
            }
        }
        EndMode3D();

        if (layar == Layar::Menu) {
            gambarMenu(galeri, waktuTotal, terbaik);
        } else {
            efek.gambarTeks(kamera);
            gambarHUD(galeri, game, terbaik, waktuTotal);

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
    galeri.tutup();
    CloseWindow();
}
