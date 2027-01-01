// Tes logika permainan. Jalankan: ctest --test-dir build -C Release
#include "permainan.hpp"

#include <cstdio>

static int gagal = 0;
#define PASTIKAN(x) \
    do { if (!(x)) { std::printf("GAGAL baris %d: %s\n", __LINE__, #x); ++gagal; } } while (0)

constexpr float DT = 1 / 60.0f;

// Bot sederhana: menghindar ke jalur dengan rintangan terjauh.
Kendali bot(const Permainan& g) {
    float terbaik = -1e9f, tujuan = g.pemain.y;
    for (float y = 50; y <= 440; y += 15) {
        float nilai = -std::fabs(y - g.pemain.y) * 0.1f;
        for (const auto& o : g.objek) {
            if (o.jenis != Jenis::Burung && o.jenis != Jenis::AwanPetir) continue;
            const float dx = o.pos.x - g.pemain.x;
            if (dx < -80 || dx > 420) continue;
            const float dekat = 95 - std::fabs(o.pos.y - y);
            if (dekat > 0) nilai -= dekat * (500 - std::fabs(dx)) / 100;
        }
        if (nilai > terbaik) { terbaik = nilai; tujuan = y; }
    }
    return {0, std::clamp((tujuan - g.pemain.y) / 20, -1.0f, 1.0f)};
}

float main_(unsigned benih, bool pakaiBot) {
    Permainan g(benih);
    while (!g.kalah() && g.waktu < 180) {
        g.update(DT, pakaiBot ? bot(g) : Kendali{});
        PASTIKAN(g.nyawa >= 0 && g.nyawa <= Permainan::NYAWA_AWAL);
        PASTIKAN(g.objek.size() < 100);
    }
    return g.waktu;
}

int main() {
    {   // bintang menambah skor, dan kombo naik setelah 5 bintang
        Permainan g(1);
        for (int i = 0; i < 5; ++i) {
            g.tambah(Jenis::Bintang, g.pemain.x, g.pemain.y);
            g.update(DT, {});
        }
        PASTIKAN(g.kombo() == 2);
        PASTIKAN(g.skor() == 4 * 10 + 20);
    }
    {   // perisai menahan satu tabrakan, lalu kebal sebentar
        Permainan g(1);
        g.tambah(Jenis::Perisai, g.pemain.x, g.pemain.y);
        g.update(DT, {});
        PASTIKAN(g.perisai);
        g.tambah(Jenis::AwanPetir, g.pemain.x, g.pemain.y);
        g.update(DT, {});
        PASTIKAN(!g.perisai && g.nyawa == 3 && g.kebal > 0);
        g.update(DT, {});
        PASTIKAN(g.nyawa == 3);
    }
    {   // tabrakan mengurangi nyawa dan menghapus kombo; tiga kali berarti kalah
        Permainan g(1);
        g.bintangBeruntun = 7;
        for (int i = 3; i > 0; --i) {
            PASTIKAN(g.nyawa == i);
            g.kebal = 0;
            g.objek.clear();
            g.tambah(Jenis::AwanPetir, g.pemain.x, g.pemain.y);
            g.update(DT, {});
            PASTIKAN(g.kombo() == 1);
        }
        PASTIKAN(g.kalah());
        const float t = g.waktu;
        g.update(DT, {});
        PASTIKAN(g.waktu == t);
    }
    for (Kendali k : {Kendali{1, 1}, Kendali{-1, -1}}) {  // tidak bisa keluar layar
        Permainan g(2);
        for (int i = 0; i < 300; ++i) g.update(DT, k);
        PASTIKAN(g.pemain.x >= 40 && g.pemain.x <= LEBAR - 50);
        PASTIKAN(g.pemain.y >= Permainan::BATAS_ATAS && g.pemain.y <= Permainan::BATAS_BAWAH);
    }

    // Keseimbangan: diam harus kalah, menghindar harus bisa bertahan jauh lebih lama.
    float diam = 0, hindar = 0;
    constexpr int N = 40;
    for (int i = 0; i < N; ++i) { diam += main_(i, false) / N; hindar += main_(i, true) / N; }
    std::printf("rata-rata bertahan: diam %.0f dtk, bot %.0f dtk (maks 180)\n", diam, hindar);
    PASTIKAN(diam < 60);
    PASTIKAN(hindar > 2 * diam);

    std::printf(gagal ? "%d pemeriksaan gagal\n" : "semua tes lolos\n", gagal);
    return gagal != 0;
}
