// Tes logika permainan. Jalankan: ctest --test-dir build -C Release
#include "permainan.hpp"

#include <cstdio>

static int gagal = 0;
#define PASTIKAN(x) \
    do { if (!(x)) { std::printf("GAGAL baris %d: %s\n", __LINE__, #x); ++gagal; } } while (0)

constexpr float DT = 1 / 60.0f;

// Bot sederhana: menuju titik yang paling jauh dari rintangan yang datang.
Kendali bot(const Permainan& g) {
    float terbaik = -1e9f, tx = 0, ty = 0;
    for (float x = -8.5f; x <= 8.5f; x += 1) {
        for (float y = -3.5f; y <= 5; y += 1) {
            float nilai = -0.1f * std::hypot(x - g.pemain.x, y - g.pemain.y);
            for (const auto& o : g.objek) {
                if (o.jenis != Jenis::Burung && o.jenis != Jenis::AwanPetir) continue;
                if (o.pos.z < -50 || o.pos.z > 2) continue;
                const float jarak = std::hypot((o.pos.x - x) / 4, (o.pos.y - y) / 2.8f);
                if (jarak < 1) nilai -= (1 - jarak) * (60 + o.pos.z);
            }
            if (nilai > terbaik) { terbaik = nilai; tx = x; ty = y; }
        }
    }
    return {std::clamp(tx - g.pemain.x, -1.0f, 1.0f), std::clamp(ty - g.pemain.y, -1.0f, 1.0f)};
}

float lamaBertahan(unsigned benih, bool pakaiBot) {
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
            g.tambah(Jenis::Bintang, g.pemain);
            g.update(DT, {});
        }
        PASTIKAN(g.kombo() == 2);
        PASTIKAN(g.skor() == 4 * 10 + 20);
    }
    {   // perisai menahan satu tabrakan, lalu kebal sebentar
        Permainan g(1);
        g.tambah(Jenis::Perisai, g.pemain);
        g.update(DT, {});
        PASTIKAN(g.perisai);
        g.tambah(Jenis::AwanPetir, g.pemain);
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
            g.tambah(Jenis::AwanPetir, g.pemain);
            g.update(DT, {});
            PASTIKAN(g.kombo() == 1);
        }
        PASTIKAN(g.kalah());
        const float t = g.waktu;
        g.update(DT, {});
        PASTIKAN(g.waktu == t);
    }
    {   // objek tercepat tidak menembus pemain walau FPS rendah
        Permainan g(3);
        g.waktu = 90;
        g.tambah(Jenis::Burung, {0, 0, -20});
        for (int i = 0; i < 10 && g.nyawa == 3; ++i) {
            g.objek[0].xDasar = g.pemain.x;
            g.objek[0].fase = 0;
            g.update(0.05f, {});
        }
        PASTIKAN(g.nyawa == 2);
    }
    for (Kendali k : {Kendali{1, 1}, Kendali{-1, -1}}) {  // tidak bisa keluar layar
        Permainan g(2);
        for (int i = 0; i < 300; ++i) g.update(DT, k);
        PASTIKAN(std::fabs(g.pemain.x) <= Permainan::BATAS_X);
        PASTIKAN(g.pemain.y >= Permainan::BATAS_BAWAH && g.pemain.y <= Permainan::BATAS_ATAS);
    }

    // Keseimbangan: diam harus kalah, menghindar harus bisa bertahan jauh lebih lama.
    float diam = 0, hindar = 0;
    constexpr int N = 40;
    for (int i = 0; i < N; ++i) { diam += lamaBertahan(i, false) / N; hindar += lamaBertahan(i, true) / N; }
    std::printf("rata-rata bertahan: diam %.0f dtk, bot %.0f dtk (maks 180)\n", diam, hindar);
    PASTIKAN(diam < 60);
    PASTIKAN(hindar > 2 * diam);

    std::printf(gagal ? "%d pemeriksaan gagal\n" : "semua tes lolos\n", gagal);
    return gagal != 0;
}
