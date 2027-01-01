// Model 3D dan shader. Semuanya dibuat lewat kode, tanpa file aset.
#pragma once

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <vector>

const Color ORANYE{255, 112, 67, 255};
const Color MERAH{216, 67, 42, 255};
const Color KUNING{255, 205, 50, 255};
const Color BIRU_PERISAI{90, 220, 255, 255};
const Color CAKRAWALA{196, 230, 250, 255};  // warna kabut, sama dengan kaki langit

// Mengumpulkan segitiga menjadi satu mesh.
class Perakit {
public:
    // Segitiga datar. Sisi luarnya selalu menjauhi titik "dalam".
    void segitiga(Vector3 a, Vector3 b, Vector3 c, Color warna, Vector3 dalam = {0, 0, 0}) {
        Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a)));
        if (Vector3DotProduct(n, Vector3Subtract(a, dalam)) < 0) {
            std::swap(b, c);
            n = Vector3Negate(n);
        }
        titik(a, n, warna);
        titik(b, n, warna);
        titik(c, n, warna);
    }

    // Elipsoid halus. Kalau setengah = true, hanya belahan atas yang dibuat.
    void bola(Vector3 pusat, Vector3 r, Color warna, int cincin = 12, int ruas = 18, bool setengah = false) {
        auto arah = [&](int i, int j) -> Vector3 {
            const float u = (setengah ? PI / 2 : PI) * i / cincin, v = 2 * PI * j / ruas;
            return {std::sin(u) * std::cos(v), std::cos(u), std::sin(u) * std::sin(v)};
        };
        auto tambah = [&](Vector3 d) {
            titik(Vector3Add(pusat, Vector3Multiply(d, r)),
                  Vector3Normalize({d.x / r.x, d.y / r.y, d.z / r.z}), warna);
        };
        for (int i = 0; i < cincin; ++i) {
            for (int j = 0; j < ruas; ++j) {
                const Vector3 a = arah(i, j), b = arah(i + 1, j), c = arah(i + 1, j + 1), d = arah(i, j + 1);
                if (i > 0) { tambah(a); tambah(d); tambah(c); }
                if (setengah || i < cincin - 1) { tambah(a); tambah(c); tambah(b); }
            }
        }
    }

    // Kerucut dengan alas berbentuk elips.
    void kerucut(Vector3 ujung, Vector3 alas, float rx, float ry, Color warna, int ruas = 12) {
        const Vector3 tengah = Vector3Lerp(ujung, alas, 0.5f);
        for (int i = 0; i < ruas; ++i) {
            const float a = 2 * PI * i / ruas, b = 2 * PI * (i + 1) / ruas;
            const Vector3 p{alas.x + rx * std::cos(a), alas.y + ry * std::sin(a), alas.z};
            const Vector3 q{alas.x + rx * std::cos(b), alas.y + ry * std::sin(b), alas.z};
            segitiga(ujung, p, q, warna, tengah);
            segitiga(alas, p, q, warna, tengah);
        }
    }

    // Balok miring di bidang XY, dari a ke b.
    void balok(Vector2 a, Vector2 b, float lebar, float tebal, Color warna) {
        const Vector2 d = Vector2Normalize(Vector2Subtract(b, a));
        const Vector2 s{-d.y * lebar / 2, d.x * lebar / 2};
        const Vector2 sudut[4] = {Vector2Add(a, s), Vector2Subtract(a, s), Vector2Subtract(b, s), Vector2Add(b, s)};
        const float z = tebal / 2;
        const Vector3 pusat{(a.x + b.x) / 2, (a.y + b.y) / 2, 0};
        auto p = [&](int i, float pz) -> Vector3 { return {sudut[i % 4].x, sudut[i % 4].y, pz}; };
        for (float pz : {-z, z}) {
            segitiga(p(0, pz), p(1, pz), p(2, pz), warna, pusat);
            segitiga(p(0, pz), p(2, pz), p(3, pz), warna, pusat);
        }
        for (int i = 0; i < 4; ++i) {
            segitiga(p(i, -z), p(i + 1, -z), p(i + 1, z), warna, pusat);
            segitiga(p(i, -z), p(i + 1, z), p(i, z), warna, pusat);
        }
    }

    Mesh jadi() const {
        Mesh m{};
        m.vertexCount = static_cast<int>(pos.size());
        m.triangleCount = m.vertexCount / 3;
        m.vertices = salin<float>(pos.data(), pos.size() * sizeof(Vector3));
        m.normals = salin<float>(normal.data(), normal.size() * sizeof(Vector3));
        m.colors = salin<unsigned char>(warnaTitik.data(), warnaTitik.size() * sizeof(Color));
        UploadMesh(&m, false);
        return m;
    }

private:
    std::vector<Vector3> pos, normal;
    std::vector<Color> warnaTitik;

    void titik(Vector3 p, Vector3 n, Color w) {
        pos.push_back(p);
        normal.push_back(n);
        warnaTitik.push_back(w);
    }

    template <class T>
    static T* salin(const void* asal, size_t ukuran) {
        // Dialokasikan dengan MemAlloc karena nanti dibebaskan oleh raylib.
        T* tujuan = static_cast<T*>(MemAlloc(static_cast<unsigned>(ukuran)));
        std::copy_n(static_cast<const unsigned char*>(asal), ukuran, reinterpret_cast<unsigned char*>(tujuan));
        return tujuan;
    }
};

// ---------- Bentuk ----------

// Limas segitiga: dari belakang terlihat sebagai segitiga dengan tiga sisi yang menonjol.
inline Mesh buatSegitiga() {
    Perakit p;
    const Vector3 hidung{0, 0, -1.9f}, kiri{-1.15f, -0.4f, 0.9f}, kanan{1.15f, -0.4f, 0.9f}, atas{0, 0.85f, 0.9f}, ekor{0, 0.1f, 1.6f};
    p.segitiga(hidung, kiri, atas, ORANYE);
    p.segitiga(hidung, kanan, atas, Color{244, 92, 54, 255});
    p.segitiga(hidung, kiri, kanan, MERAH);
    p.segitiga(kiri, atas, ekor, Color{255, 150, 92, 255});
    p.segitiga(kanan, atas, ekor, Color{240, 96, 58, 255});
    p.segitiga(kiri, kanan, ekor, Color{190, 52, 36, 255});
    return p.jadi();
}

inline Mesh buatBintang() {
    Perakit p;
    for (int i = 0; i < 10; ++i) {
        auto tepi = [](int k) -> Vector3 {
            const float r = k % 2 ? 0.42f : 0.9f, a = PI / 2 + k * PI / 5;
            return {r * std::cos(a), r * std::sin(a), 0};
        };
        for (float z : {-0.3f, 0.3f}) p.segitiga(tepi(i), tepi(i + 1), {0, 0, z}, KUNING);
    }
    return p.jadi();
}

inline Mesh buatPermata() {
    Perakit p;
    for (int i = 0; i < 6; ++i) {
        const float a = i * PI / 3, b = (i + 1) * PI / 3;
        const Vector3 q{0.5f * std::cos(a), 0, 0.5f * std::sin(a)}, r{0.5f * std::cos(b), 0, 0.5f * std::sin(b)};
        for (float y : {-0.75f, 0.75f}) p.segitiga(q, r, {0, y, 0}, WHITE);
    }
    return p.jadi();
}

inline Mesh buatAwan(Color atas, Color bawah) {
    Perakit p;
    p.bola({0, -0.25f, 0}, {2.3f, 0.75f, 1.2f}, bawah);
    p.bola({-1.75f, -0.1f, 0.1f}, {0.95f, 0.75f, 0.85f}, atas);
    p.bola({1.8f, -0.1f, 0}, {0.9f, 0.7f, 0.8f}, atas);
    p.bola({-0.8f, 0.4f, -0.1f}, {1.15f, 1.0f, 1.0f}, atas);
    p.bola({0.55f, 0.6f, 0.1f}, {1.25f, 1.15f, 1.1f}, atas);
    p.bola({0.1f, 0.05f, 0.75f}, {1.1f, 0.75f, 0.75f}, atas);
    return p.jadi();
}

inline Mesh buatPetir() {
    Perakit p;
    p.balok({0.35f, -0.7f}, {-0.3f, -1.5f}, 0.38f, 0.3f, WHITE);
    p.balok({-0.42f, -1.42f}, {0.42f, -1.42f}, 0.28f, 0.3f, WHITE);
    p.balok({0.35f, -1.35f}, {-0.2f, -2.4f}, 0.3f, 0.3f, WHITE);
    return p.jadi();
}

const Color BADAN_BURUNG{58, 52, 84, 255}, SAYAP_BURUNG{104, 92, 150, 255};

inline Mesh buatBurung() {  // menghadap ke arah pemain (+z)
    Perakit p;
    p.bola({0, 0, 0}, {0.42f, 0.4f, 0.95f}, BADAN_BURUNG);
    p.bola({0, 0.28f, 0.85f}, {0.34f, 0.34f, 0.36f}, BADAN_BURUNG);
    p.kerucut({0, 0.2f, 1.75f}, {0, 0.24f, 1.1f}, 0.16f, 0.13f, Color{255, 170, 40, 255});
    p.kerucut({0, 0.05f, -0.5f}, {0, 0.15f, -1.7f}, 0.45f, 0.08f, SAYAP_BURUNG);
    for (float s : {-1.0f, 1.0f}) {
        p.bola({0.2f * s, 0.4f, 1.08f}, {0.11f, 0.12f, 0.1f}, WHITE, 8, 10);
        p.bola({0.22f * s, 0.4f, 1.17f}, {0.055f, 0.06f, 0.04f}, BLACK, 6, 8);
    }
    return p.jadi();
}

inline Mesh buatSayap(float sisi) {
    Perakit p;
    const Vector3 dalam{0.9f * sisi, 0, 0}, ujung{2.1f * sisi, 0, -0.5f};
    const Vector3 depan{0.2f * sisi, 0, 0.5f}, belakang{0.2f * sisi, 0, -0.55f};
    for (float y : {-0.1f, 0.1f}) {
        const Vector3 punggung{0.7f * sisi, y, 0};
        p.segitiga(depan, ujung, punggung, SAYAP_BURUNG, dalam);
        p.segitiga(belakang, ujung, punggung, SAYAP_BURUNG, dalam);
        p.segitiga(depan, belakang, punggung, SAYAP_BURUNG, dalam);
    }
    return p.jadi();
}

constexpr float PANJANG_LAUTAN = 60;  // satu petak lautan awan, disambung berulang

inline Mesh buatLautanAwan() {
    Perakit p;
    constexpr int BARIS = 9, KOLOM = 40;
    for (int i = 0; i < BARIS; ++i) {
        for (int j = 0; j < KOLOM; ++j) {
            const float acakA = std::sin(i * 12.9f + j * 78.2f), acakB = std::sin(i * 39.3f + j * 11.1f);
            const float r = 5.2f + 1.3f * acakA;
            p.bola({(j - KOLOM / 2 + 0.5f) * 6.6f + acakB, -1.2f, i * PANJANG_LAUTAN / BARIS + acakA},
                   {r, r * 0.75f, r}, WHITE, 6, 12, true);
        }
    }
    return p.jadi();
}

// ---------- Shader ----------

const char* const VS = R"(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 pos;
out vec3 normal;
out vec4 warna;
void main() {
    pos = vec3(matModel * vec4(vertexPosition, 1.0));
    normal = mat3(matNormal) * vertexNormal;
    warna = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

const char* const FS_BENDA = R"(#version 330
in vec3 pos;
in vec3 normal;
in vec4 warna;
uniform vec4 colDiffuse;
uniform vec3 kamera;
uniform vec3 warnaKabut;
uniform float kabut;   // 1 = memakai kabut, 0 = tidak
uniform float pijar;   // 1 = menyala sendiri
uniform float gelembung; // 1 = transparan di tengah, tebal di tepi
uniform float pudar;   // 0 = utuh, 1 = hilang
out vec4 hasil;
void main() {
    // Objek yang lewat dekat kamera dihilangkan berbintik, jadi tidak perlu diurutkan.
    float bintik = fract(52.9829189 * fract(dot(floor(gl_FragCoord.xy), vec2(0.06711056, 0.00583715))));
    if (pudar > bintik) discard;

    vec3 n = normalize(normal);
    vec3 v = normalize(kamera - pos);
    vec3 cahaya = normalize(vec3(-0.45, 0.85, 0.5));
    vec3 dasar = warna.rgb * colDiffuse.rgb;
    float terang = max(dot(n, cahaya), 0.0);
    vec3 langit = mix(vec3(0.42, 0.52, 0.68), vec3(0.62, 0.72, 0.82), n.y * 0.5 + 0.5);
    vec3 c = dasar * (langit + vec3(0.48, 0.43, 0.34) * terang);
    c += vec3(0.18) * pow(max(dot(n, normalize(cahaya + v)), 0.0), 40.0);
    c = mix(c, dasar, pijar);

    float alpha = colDiffuse.a;
    if (gelembung > 0.5) {
        c = dasar;
        alpha *= 0.12 + 0.8 * pow(1.0 - abs(dot(n, v)), 2.5);
    }
    float d = length(kamera - pos) / 130.0;
    c = mix(c, warnaKabut, kabut * (1.0 - exp(-d * d * d)));
    hasil = vec4(c, alpha);
}
)";

const char* const FS_LANGIT = R"(#version 330
in vec3 pos;
uniform vec3 kamera;
uniform vec3 warnaKabut;
out vec4 hasil;
void main() {
    vec3 d = normalize(pos - kamera);
    vec3 c = mix(warnaKabut, vec3(0.13, 0.42, 0.80), pow(clamp(d.y * 1.5, 0.0, 1.0), 0.6));
    float m = max(dot(d, normalize(vec3(0.42, 0.30, -1.0))), 0.0);
    c += vec3(1.0, 0.85, 0.5) * (0.35 * pow(m, 60.0) + 0.15 * pow(m, 8.0));
    c = mix(c, vec3(1.0, 0.95, 0.72), smoothstep(0.9978, 0.9984, m));
    hasil = vec4(c, 1.0);
}
)";

struct Gaya { Color warna = WHITE; float pijar = 0, pudar = 0; bool gelembung = false; };

// Menyimpan semua model dan menggambarnya.
class Galeri {
public:
    Mesh segitiga{}, bintang{}, permata{}, awan{}, awanPetir{}, petir{}, burung{}, sayapKiri{}, sayapKanan{},
        lautan{}, bola{}, cincin{}, serpihan{};

    void muat() {
        segitiga = buatSegitiga();
        bintang = buatBintang();
        permata = buatPermata();
        awan = buatAwan(WHITE, Color{222, 234, 248, 255});
        awanPetir = buatAwan(Color{92, 98, 126, 255}, Color{58, 62, 88, 255});
        petir = buatPetir();
        burung = buatBurung();
        sayapKiri = buatSayap(-1);
        sayapKanan = buatSayap(1);
        lautan = buatLautanAwan();
        Perakit p;
        p.bola({0, 0, 0}, {1, 1, 1}, WHITE, 18, 28);
        bola = p.jadi();
        cincin = GenMeshTorus(0.12f, 2, 12, 32);
        serpihan = GenMeshCube(1, 1, 1);

        benda = LoadMaterialDefault();
        benda.shader = LoadShaderFromMemory(VS, FS_BENDA);
        kubah = LoadMaterialDefault();
        kubah.shader = LoadShaderFromMemory(VS, FS_LANGIT);
        const Vector3 kabut{CAKRAWALA.r / 255.0f, CAKRAWALA.g / 255.0f, CAKRAWALA.b / 255.0f};
        for (const Shader& s : {benda.shader, kubah.shader})
            SetShaderValue(s, GetShaderLocation(s, "warnaKabut"), &kabut, SHADER_UNIFORM_VEC3);
        lokKamera = GetShaderLocation(benda.shader, "kamera");
        lokKabut = GetShaderLocation(benda.shader, "kabut");
        lokPijar = GetShaderLocation(benda.shader, "pijar");
        lokPudar = GetShaderLocation(benda.shader, "pudar");
        lokGelembung = GetShaderLocation(benda.shader, "gelembung");
    }

    void tutup() {
        for (const Mesh& m : {segitiga, bintang, permata, awan, awanPetir, petir, burung, sayapKiri, sayapKanan,
                              lautan, bola, cincin, serpihan})
            UnloadMesh(m);
        UnloadMaterial(benda);
        UnloadMaterial(kubah);
    }

    // Panggil sekali setelah BeginMode3D.
    void aturKamera(const Camera3D& k, bool pakaiKabut) {
        SetShaderValue(benda.shader, lokKamera, &k.position, SHADER_UNIFORM_VEC3);
        SetShaderValue(kubah.shader, GetShaderLocation(kubah.shader, "kamera"), &k.position, SHADER_UNIFORM_VEC3);
        angka(lokKabut, pakaiKabut ? 1.0f : 0.0f);
    }

    void gambar(const Mesh& mesh, const Matrix& m, Gaya g = {}) {
        angka(lokPijar, g.pijar);
        angka(lokPudar, g.pudar);
        angka(lokGelembung, g.gelembung ? 1.0f : 0.0f);
        benda.maps[MATERIAL_MAP_DIFFUSE].color = g.warna;
        if (g.gelembung) rlDisableDepthMask();
        DrawMesh(mesh, benda, m);
        if (g.gelembung) rlEnableDepthMask();
    }

    void gambarLangit(Vector3 kamera) {
        rlDisableDepthMask();
        rlDisableBackfaceCulling();
        DrawMesh(bola, kubah, MatrixMultiply(MatrixScale(300, 300, 300), MatrixTranslate(kamera.x, kamera.y, kamera.z)));
        rlEnableBackfaceCulling();
        rlEnableDepthMask();
    }

private:
    Material benda{}, kubah{};
    int lokKamera = 0, lokKabut = 0, lokPijar = 0, lokPudar = 0, lokGelembung = 0;

    void angka(int lokasi, float nilai) { SetShaderValue(benda.shader, lokasi, &nilai, SHADER_UNIFORM_FLOAT); }
};
