// Logika permainan, sengaja tanpa grafis supaya bisa dites otomatis.
#pragma once

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

// Koordinat dunia: x ke kanan, y ke atas, dan z negatif berarti jauh di depan.
// Pemain selalu berada di z = 0, objek datang mendekat dari z negatif.
struct Titik { float x = 0, y = 0, z = 0; };

enum class Jenis { Bintang, Perisai, Burung, AwanPetir };

struct Objek {
    Jenis jenis;
    Titik pos;
    float xDasar;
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
    static constexpr float KECEPATAN = 12;
    static constexpr float RADIUS_PEMAIN = 0.6f;
    static constexpr float BATAS_X = 9, BATAS_ATAS = 5.5f, BATAS_BAWAH = -4;
    static constexpr float JARAK_MUNCUL = 125;

    Titik pemain;
    Titik laju;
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

    float kecepatanMaju() const { return 30 * tingkat(); }

    void update(float dt, Kendali k) {
        peristiwa.clear();
        // Dipecah jadi langkah kecil supaya objek cepat tidak menembus pemain.
        const int langkah = std::max(1, static_cast<int>(std::ceil(dt * 120 - 0.01f)));
        for (int i = 0; i < langkah && !kalah(); ++i) majukan(dt / langkah, k);
    }

    void tambah(Jenis jenis, Titik p) { objek.push_back({jenis, p, p.x, acak(0, 6.28f)}); }

    bool bersentuhan(const Objek& o) const {
        // Objek dianggap elipsoid: rintangan sedikit lebih kecil dari modelnya, hadiah lebih besar.
        Titik r{1.1f, 1.1f, 1.1f};
        if (o.jenis == Jenis::Burung) r = {1.3f, 0.5f, 0.8f};
        if (o.jenis == Jenis::AwanPetir) r = {2.4f, 1.3f, 1.3f};
        const float dx = (o.pos.x - pemain.x) / (r.x + RADIUS_PEMAIN);
        const float dy = (o.pos.y - pemain.y) / (r.y + RADIUS_PEMAIN);
        const float dz = (o.pos.z - pemain.z) / (r.z + RADIUS_PEMAIN);
        return dx * dx + dy * dy + dz * dz < 1;
    }

private:
    std::mt19937 rng;
    int poin = 0;
    float tungguRintangan = 1.5f, tungguBintang = 0.6f, tungguPerisai = 12;

    float acak(float min, float maks) { return std::uniform_real_distribution<float>(min, maks)(rng); }

    void majukan(float dt, Kendali k) {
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
                                   [](const Objek& o) { return !o.aktif || o.pos.z > 8; }),
                    objek.end());
    }

    void gerakkanPemain(float dt, Kendali k) {
        const float panjang = std::hypot(k.x, k.y);
        if (panjang > 1) { k.x /= panjang; k.y /= panjang; }
        // Percepatan halus supaya terasa seperti terbang.
        const float halus = 1 - std::exp(-10 * dt);
        laju.x += (k.x * KECEPATAN - laju.x) * halus;
        laju.y += (k.y * KECEPATAN - laju.y) * halus;
        pemain.x = std::clamp(pemain.x + laju.x * dt, -BATAS_X, BATAS_X);
        pemain.y = std::clamp(pemain.y + laju.y * dt, BATAS_BAWAH, BATAS_ATAS);
    }

    void munculkanObjek(float dt) {
        const float jauh = -JARAK_MUNCUL;
        if ((tungguRintangan -= dt) <= 0) {
            Titik p{acak(-BATAS_X, BATAS_X), acak(BATAS_BAWAH, BATAS_ATAS), jauh};
            // Sebagian rintangan mengarah ke pemain, supaya diam di satu tempat tidak aman.
            if (acak(0, 1) < 0.4f) {
                p.x = std::clamp(pemain.x + acak(-2, 2), -BATAS_X, BATAS_X);
                p.y = std::clamp(pemain.y + acak(-1, 1), BATAS_BAWAH, BATAS_ATAS);
            }
            tambah(acak(0, 1) < 0.45f ? Jenis::Burung : Jenis::AwanPetir, p);
            tungguRintangan = acak(0.7f, 1.0f) / std::pow(tingkat(), 1.1f);
        }
        if ((tungguBintang -= dt) <= 0) {
            const float x = acak(-6, 6), y = acak(-2.5f, 4);
            const float lengkungX = acak(-3, 3), lengkungY = acak(-1.5f, 1.5f);
            for (int i = 0; i < 5; ++i) {
                const float s = std::sin(i * 0.785f);
                tambah(Jenis::Bintang, {x + lengkungX * s, y + lengkungY * s, jauh - i * 6.0f});
            }
            tungguBintang = acak(1.8f, 2.6f);
        }
        if ((tungguPerisai -= dt) <= 0) {
            tambah(Jenis::Perisai, {acak(-7, 7), acak(-3, 4.5f), jauh});
            tungguPerisai = acak(16, 22);
        }
    }

    void gerakkanObjek(Objek& o, float dt) {
        o.fase += dt;
        const bool burung = o.jenis == Jenis::Burung;
        o.pos.z += kecepatanMaju() * (burung ? 1.3f : 1.0f) * dt;
        if (burung) o.pos.x = o.xDasar + 1.2f * std::sin(o.fase * 2);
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
