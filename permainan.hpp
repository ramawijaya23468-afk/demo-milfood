// Logika permainan, sengaja tanpa grafis supaya bisa dites otomatis.
#pragma once

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

constexpr int LEBAR = 960;
constexpr int TINGGI = 540;

struct Titik { float x, y; };

enum class Jenis { Bintang, Perisai, Burung, AwanPetir };

struct Objek {
    Jenis jenis;
    Titik pos;
    float yDasar;
    float fase;
    bool aktif = true;
};

enum class Kejadian { AmbilBintang, AmbilPerisai, PerisaiPecah, Tertabrak, Kalah };
struct Peristiwa { Kejadian jenis; Titik pos; int poin = 0; };

// Arah tombol, masing-masing -1 sampai 1.
struct Kendali { float x = 0, y = 0; };

class Permainan {
public:
    static constexpr int NYAWA_AWAL = 3;
    static constexpr int KOMBO_MAKS = 5;
    static constexpr float KECEPATAN = 360;
    static constexpr float RADIUS_PEMAIN = 17;
    static constexpr float BATAS_ATAS = 40, BATAS_BAWAH = 445;

    Titik pemain{200, 240};
    Titik laju{0, 0};
    std::vector<Objek> objek;
    std::vector<Peristiwa> peristiwa;  // yang terjadi pada update terakhir
    int nyawa = NYAWA_AWAL;
    int bintangBeruntun = 0;
    bool perisai = false;
    float kebal = 0;  // sisa detik kebal setelah tertabrak
    float waktu = 0;

    explicit Permainan(unsigned benih) : rng(benih) {}

    bool kalah() const { return nyawa <= 0; }
    int skor() const { return poin + static_cast<int>(waktu) * 2; }
    int level() const { return 1 + static_cast<int>(waktu / 15); }
    // Pengali skor naik tiap 5 bintang beruntun.
    int kombo() const { return std::min(1 + bintangBeruntun / 5, KOMBO_MAKS); }
    // Naik dari 1 ke 2 selama 90 detik pertama.
    float tingkat() const { return 1 + std::min(waktu / 90, 1.0f); }

    void update(float dt, Kendali k) {
        peristiwa.clear();
        if (kalah()) return;
        waktu += dt;
        kebal = std::max(0.0f, kebal - dt);
        gerakkanPemain(dt, k);
        munculkanObjek(dt);
        for (auto& o : objek) {
            gerakkanObjek(o, dt);
            if (o.aktif && bersentuhan(o)) tangani(o);
            if (kalah()) break;
        }
        objek.erase(std::remove_if(objek.begin(), objek.end(),
                                   [](const Objek& o) { return !o.aktif || o.pos.x < -100; }),
                    objek.end());
    }

    void tambah(Jenis jenis, float x, float y) { objek.push_back({jenis, {x, y}, y, acak(0, 6.28f)}); }

    bool bersentuhan(const Objek& o) const {
        // Objek dianggap elips: rintangan sedikit lebih kecil dari gambarnya, hadiah lebih besar.
        float rx = 24, ry = 24;
        if (o.jenis == Jenis::Burung) { rx = 18; ry = 11; }
        if (o.jenis == Jenis::AwanPetir) { rx = 50; ry = 25; }
        const float dx = (o.pos.x - pemain.x) / (rx + RADIUS_PEMAIN);
        const float dy = (o.pos.y - pemain.y) / (ry + RADIUS_PEMAIN);
        return dx * dx + dy * dy < 1;
    }

private:
    std::mt19937 rng;
    int poin = 0;
    float tungguRintangan = 1.5f, tungguBintang = 0.6f, tungguPerisai = 12;

    float acak(float min, float maks) { return std::uniform_real_distribution<float>(min, maks)(rng); }

    void gerakkanPemain(float dt, Kendali k) {
        const float panjang = std::hypot(k.x, k.y);
        if (panjang > 1) { k.x /= panjang; k.y /= panjang; }
        // Percepatan halus supaya terasa seperti terbang.
        const float halus = 1 - std::exp(-10 * dt);
        laju.x += (k.x * KECEPATAN - laju.x) * halus;
        laju.y += (k.y * KECEPATAN - laju.y) * halus;
        pemain.x = std::clamp(pemain.x + laju.x * dt, 40.0f, LEBAR - 50.0f);
        pemain.y = std::clamp(pemain.y + laju.y * dt, BATAS_ATAS, BATAS_BAWAH);
    }

    void munculkanObjek(float dt) {
        const float kanan = LEBAR + 80;
        if ((tungguRintangan -= dt) <= 0) {
            const bool burung = acak(0, 1) < 0.45f;
            tambah(burung ? Jenis::Burung : Jenis::AwanPetir, kanan, acak(BATAS_ATAS + 10, BATAS_BAWAH - 10));
            tungguRintangan = acak(1.1f, 1.5f) / std::pow(tingkat(), 1.2f);
        }
        if ((tungguBintang -= dt) <= 0) {
            const float y = acak(100, 380), lengkung = acak(-50, 50);
            for (int i = 0; i < 5; ++i)
                tambah(Jenis::Bintang, kanan + i * 48.0f, y + lengkung * std::sin(i * 0.785f));
            tungguBintang = acak(2.0f, 3.0f);
        }
        if ((tungguPerisai -= dt) <= 0) {
            tambah(Jenis::Perisai, kanan, acak(90, 400));
            tungguPerisai = acak(16, 22);
        }
    }

    void gerakkanObjek(Objek& o, float dt) {
        o.fase += dt;
        const bool burung = o.jenis == Jenis::Burung;
        o.pos.x -= 230 * tingkat() * (burung ? 1.35f : 1.0f) * dt;
        if (burung) o.pos.y = o.yDasar + 35 * std::sin(o.fase * 2.5f);
    }

    void tangani(Objek& o) {
        if (o.jenis == Jenis::Bintang) {
            o.aktif = false;
            ++bintangBeruntun;
            const int dapat = 10 * kombo();
            poin += dapat;
            peristiwa.push_back({Kejadian::AmbilBintang, o.pos, dapat});
        } else if (o.jenis == Jenis::Perisai) {
            o.aktif = false;
            perisai = true;
            peristiwa.push_back({Kejadian::AmbilPerisai, o.pos});
        } else if (kebal <= 0) {
            if (perisai) {
                perisai = false;
                kebal = 1;
                peristiwa.push_back({Kejadian::PerisaiPecah, pemain});
            } else {
                --nyawa;
                bintangBeruntun = 0;
                kebal = 1.8f;
                peristiwa.push_back({kalah() ? Kejadian::Kalah : Kejadian::Tertabrak, pemain});
            }
        }
    }
};
