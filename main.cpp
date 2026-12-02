// Kamus Indonesia <-> Paser (GUI)
// Tampilan: Dear ImGui + GLFW + OpenGL3.
// Versi terminal masih ada di src/main_cli.cpp (build dengan `make cli`).

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

// Gimmick.hpp (windows.h) harus di-include SEBELUM GLFW/GL.
#include "Gimmick.hpp"
#include "Kamus.hpp"
#include "Media.hpp" // gambar & video gimmick yang tampil di dalam jendela

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

namespace {

// Palet "kertas & hutan": krem hangat, hijau hutan, terakota.
const ImVec4 WARNA_BG = ImVec4(0.965f, 0.945f, 0.900f, 1.0f);
const ImVec4 WARNA_KARTU = ImVec4(1.000f, 0.992f, 0.972f, 1.0f);
const ImVec4 WARNA_GARIS = ImVec4(0.850f, 0.800f, 0.710f, 1.0f);
const ImVec4 WARNA_HIJAU = ImVec4(0.100f, 0.340f, 0.280f, 1.0f);
const ImVec4 WARNA_TERAKOTA = ImVec4(0.760f, 0.330f, 0.180f, 1.0f);
const ImVec4 WARNA_TEKS = ImVec4(0.170f, 0.155f, 0.135f, 1.0f);
const ImVec4 WARNA_REDUP = ImVec4(0.470f, 0.430f, 0.380f, 1.0f);
const ImVec4 WARNA_ERROR = ImVec4(0.700f, 0.150f, 0.150f, 1.0f);
const ImVec4 WARNA_SARAN = ImVec4(0.640f, 0.420f, 0.050f, 1.0f);

ImFont *fontBiasa = nullptr;
ImFont *fontTebal = nullptr;
ImFont *fontJudul = nullptr;

struct Baris {
    ImVec4 warna;
    std::string teks;
};

std::string gabung(const std::vector<std::string> &v) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) s += ", ";
        s += v[i];
    }
    return s;
}

// Proses satu pencarian -> daftar baris yang ditampilkan di area hasil.
std::vector<Baris> cari(const Kamus &kamus, Arah arah, const std::string &input) {
    std::vector<Baris> out;
    std::string kunci = normalisasi(input);
    if (kunci.empty()) {
        out.push_back({WARNA_SARAN, "Kata belum diisi."});
        return out;
    }

    const RedBlackTree &pohon = kamus.pohon(arah);
    const RBNode *node = pohon.find(kunci);

    if (node) {
        // Kata/frasa persis ada di kamus: tampilkan semua padanannya.
        out.push_back({WARNA_HIJAU, std::string("Hasil (") + namaArah(arah) + "):"});
        out.push_back({WARNA_TEKS, node->key + "  ->  " + gabung(node->values)});
    } else {
        // Bisa kalimat: terjemahkan per kata/frasa.
        HasilTerjemah h = kamus.terjemah(input, arah);
        out.push_back({WARNA_HIJAU, std::string("Terjemahan (") + namaArah(arah) + "):"});
        out.push_back({WARNA_TEKS, trim(h.teks)});
        for (const std::string &c : h.catatan) out.push_back({WARNA_REDUP, "catatan: " + c});

        if (h.tidakDitemukan > 0) {
            out.push_back({WARNA_ERROR, "(" + std::to_string(h.tidakDitemukan) +
                                            " kata tidak ada di kamus, ditandai [ ])"});
            // Saran untuk satu kata yang tidak ketemu.
            if (kunci.find(' ') == std::string::npos) {
                size_t panjang = std::min<size_t>(2, kunci.size());
                std::vector<const RBNode *> mirip = pohon.prefixSearch(kunci.substr(0, panjang), 5);
                if (!mirip.empty()) {
                    std::string s = "Mungkin maksud Anda: ";
                    for (size_t i = 0; i < mirip.size(); ++i) {
                        if (i) s += ", ";
                        s += mirip[i]->key;
                    }
                    out.push_back({WARNA_SARAN, s});
                }
            }
        }
    }

    return out;
}

void terapkanTema() {
    ImGui::StyleColorsLight();
    ImGuiStyle &s = ImGui::GetStyle();

    s.WindowRounding = 0.0f;
    s.ChildRounding = 14.0f;
    s.FrameRounding = 12.0f;
    s.GrabRounding = 12.0f;
    s.PopupRounding = 10.0f;
    s.WindowBorderSize = 0.0f;
    s.ChildBorderSize = 1.0f;
    s.FrameBorderSize = 1.0f;
    s.WindowPadding = ImVec2(28.0f, 24.0f);
    s.FramePadding = ImVec2(16.0f, 11.0f);
    s.ItemSpacing = ImVec2(12.0f, 12.0f);

    ImVec4 *c = s.Colors;
    c[ImGuiCol_Text] = WARNA_TEKS;
    c[ImGuiCol_TextDisabled] = WARNA_REDUP;
    c[ImGuiCol_WindowBg] = WARNA_BG;
    c[ImGuiCol_ChildBg] = WARNA_KARTU;
    c[ImGuiCol_Border] = WARNA_GARIS;
    c[ImGuiCol_Separator] = WARNA_GARIS;
    c[ImGuiCol_FrameBg] = WARNA_KARTU;
    c[ImGuiCol_FrameBgHovered] = ImVec4(1.00f, 0.96f, 0.88f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(1.00f, 0.95f, 0.84f, 1.0f);
    c[ImGuiCol_TextSelectedBg] = ImVec4(0.10f, 0.34f, 0.28f, 0.25f);
    c[ImGuiCol_Button] = WARNA_TERAKOTA;
    c[ImGuiCol_ButtonHovered] = ImVec4(0.84f, 0.40f, 0.23f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.66f, 0.26f, 0.13f, 1.0f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = WARNA_GARIS;
}

// Tombol pilihan arah: aktif = hijau penuh, tidak aktif = kartu berbingkai.
bool tombolMode(const char *label, bool aktif, float lebar) {
    ImGui::PushStyleColor(ImGuiCol_Button, aktif ? WARNA_HIJAU : WARNA_KARTU);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, aktif ? WARNA_HIJAU : ImVec4(0.93f, 0.96f, 0.93f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, aktif ? WARNA_HIJAU : ImVec4(0.88f, 0.93f, 0.89f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, aktif ? ImVec4(1, 1, 1, 1) : WARNA_HIJAU);
    ImGui::PushStyleColor(ImGuiCol_Border, aktif ? WARNA_HIJAU : WARNA_GARIS);
    bool klik = ImGui::Button(label, ImVec2(lebar, 0));
    ImGui::PopStyleColor(5);
    return klik;
}

// Gambar/video di tengah area, diskalakan muat tanpa merusak rasio.
void gambarMedia(const MediaView &media, ImVec2 area) {
    float w = static_cast<float>(media.lebar()), h = static_cast<float>(media.tinggi());
    if (w <= 0 || h <= 0 || area.x < 20 || area.y < 20) return;
    float skala = std::min(area.x / w, area.y / h);
    ImVec2 ukuran(w * skala, h * skala);
    ImVec2 awal = ImGui::GetCursorScreenPos();
    ImVec2 p0(awal.x + (area.x - ukuran.x) * 0.5f, awal.y + (area.y - ukuran.y) * 0.5f);
    ImVec2 p1(p0.x + ukuran.x, p0.y + ukuran.y);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(p0.x + 4, p0.y + 6), ImVec2(p1.x + 4, p1.y + 6), IM_COL32(60, 40, 20, 28), 14.0f);
    dl->AddImageRounded(static_cast<ImTextureID>(static_cast<intptr_t>(media.tekstur())), p0, p1,
                        ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 14.0f);
    dl->AddRect(p0, p1, ImGui::GetColorU32(WARNA_GARIS), 14.0f, 0, 1.5f);
    ImGui::Dummy(area);
}

} // namespace

int main() {
    // ---------- muat data ----------
    Kamus kamus;
    bool dataOk = false;
    for (const char *p : {"data/data.csv", "../data/data.csv", "data.csv"}) {
        if (kamus.muat(p)) {
            dataOk = true;
            break;
        }
    }

    Gimmick gimmick;
    for (const char *p : {"data/gimmick.csv", "../data/gimmick.csv", "gimmick.csv"})
        if (gimmick.muat(p)) break;

    // ---------- jendela ----------
    if (!glfwInit()) {
        std::fprintf(stderr, "Gagal menginisialisasi GLFW.\n");
        return 1;
    }
    const char *glslVersion = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow *window = glfwCreateWindow(880, 700, "Kamus Paser", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "Gagal membuat jendela (butuh OpenGL 3.0+).\n");
        glfwTerminate();
        return 1;
    }
    glfwSetWindowSizeLimits(window, 640, 520, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr; // jangan buat imgui.ini
    terapkanTema();

    // Font Poppins (disimpan di assets/fonts). Jika tidak ketemu, pakai font bawaan ImGui.
    auto muatFont = [&](const char *nama, float ukuran) -> ImFont * {
        for (const char *dir : {"assets/fonts/", "../assets/fonts/", "fonts/"}) {
            ImFont *f = io.Fonts->AddFontFromFileTTF((std::string(dir) + nama).c_str(), ukuran);
            if (f) return f;
        }
        return nullptr;
    };
    fontBiasa = muatFont("Poppins-Regular.ttf", 18.0f);
    fontTebal = muatFont("Poppins-SemiBold.ttf", 18.0f);
    fontJudul = muatFont("Poppins-SemiBold.ttf", 34.0f);
    if (!fontBiasa) fontBiasa = io.Fonts->AddFontDefault();
    if (!fontTebal) fontTebal = fontBiasa;
    if (!fontJudul) fontJudul = fontBiasa;
    io.FontDefault = fontBiasa;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glslVersion);

    // ---------- state UI ----------
    int mode = 0; // 0 = Indonesia -> Paser, 1 = Paser -> Indonesia
    int modeLama = mode;
    char buf[256] = "";
    std::vector<Baris> hasil;
    MediaView media; // gimmick: gambar/video yang tampil di area kosong

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        media.update(io.DeltaTime);

        // Satu jendela ImGui tanpa judul yang memenuhi jendela OS.
        ImGuiViewport *vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->Pos);
        ImGui::SetNextWindowSize(vp->Size);
        ImGui::Begin("Kamus Paser", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoScrollbar);

        // ---------- kepala ----------
        ImGui::PushFont(fontJudul);
        ImGui::TextColored(WARNA_HIJAU, "Kamus Paser");
        ImGui::PopFont();
        ImGui::TextColored(WARNA_REDUP, "Indonesia dan Bahasa Paser, Kalimantan Timur");
        ImGui::Spacing();

        // ---------- pilih arah ----------
        float lebarPenuh = ImGui::GetContentRegionAvail().x;
        float lebarMode = (lebarPenuh - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        ImGui::PushFont(fontTebal);
        if (tombolMode("Indonesia ke Paser", mode == 0, lebarMode)) mode = 0;
        ImGui::SameLine();
        if (tombolMode("Paser ke Indonesia", mode == 1, lebarMode)) mode = 1;
        ImGui::PopFont();
        if (mode != modeLama) { // ganti arah: hasil lama tidak relevan lagi
            modeLama = mode;
            hasil.clear();
            media.tutup();
        }

        // ---------- kotak cari ----------
        const float lebarTombol = 120.0f;
        ImGui::SetNextItemWidth(lebarPenuh - lebarTombol - ImGui::GetStyle().ItemSpacing.x);
        bool enter = ImGui::InputTextWithHint("##kata", "Ketik kata yang ingin dicari...", buf, sizeof(buf),
                                              ImGuiInputTextFlags_EnterReturnsTrue);
        if (enter || ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1); // fokus tetap di kotak input
        ImGui::SameLine();
        ImGui::PushFont(fontTebal);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
        bool klik = ImGui::Button("Cari", ImVec2(lebarTombol, 0));
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        ImGui::PopFont();

        if (klik || enter) {
            Arah arah = (mode == 0) ? Arah::INDONESIA_PASER : Arah::PASER_INDONESIA;
            hasil = cari(kamus, arah, buf);

            // Gimmick: tampil langsung di bawah, bukan membuka aplikasi lain.
            std::string fileGimmick = gimmick.file(kamus, arah, buf); // berlaku di kedua arah
            media.tutup();
            if (!fileGimmick.empty()) {
                std::string err = media.buka(fileGimmick);
                if (!err.empty()) hasil.push_back({WARNA_ERROR, "[gimmick] " + err});
            }
        }

        // ---------- kartu hasil ----------
        if (!dataOk) {
            ImGui::TextColored(WARNA_ERROR, "Gagal membaca data/data.csv.");
            ImGui::TextWrapped("Jalankan program dari folder proyek (cd ke folder KamusPaser, lalu ./kamus).");
        }
        if (!hasil.empty()) {
            ImGui::BeginChild("hasil", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY,
                              ImGuiWindowFlags_NoScrollbar);
            ImGui::PushTextWrapPos(0.0f);
            bool judul = true;
            for (const Baris &b : hasil) {
                if (judul) ImGui::PushFont(fontTebal);
                ImGui::TextColored(b.warna, "%s", b.teks.c_str());
                if (judul) ImGui::PopFont();
                judul = false;
            }
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
        }

        // ---------- area kosong: tempat gimmick tampil ----------
        ImVec2 sisa = ImGui::GetContentRegionAvail();
        if (media.ada()) {
            ImGui::PushFont(fontTebal);
            ImGui::PushStyleColor(ImGuiCol_Button, WARNA_KARTU);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.99f, 0.90f, 0.86f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, WARNA_TERAKOTA);
            ImGui::PushStyleColor(ImGuiCol_Border, WARNA_GARIS);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + sisa.x - 96.0f);
            if (ImGui::Button("Tutup", ImVec2(96.0f, 0))) media.tutup();
            ImGui::PopStyleColor(4);
            ImGui::PopFont();
        }
        if (media.ada()) {
            ImVec2 area = ImGui::GetContentRegionAvail();
            gambarMedia(media, ImVec2(area.x, area.y - 4.0f));
        }

        ImGui::End();

        // ---------- gambar ----------
        ImGui::Render();
        int w = 0, h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(WARNA_BG.x, WARNA_BG.y, WARNA_BG.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    media.tutup();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
