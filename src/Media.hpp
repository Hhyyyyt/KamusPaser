#ifndef MEDIA_HPP
#define MEDIA_HPP

// Penampil media di dalam jendela GUI (tanpa membuka aplikasi luar).
//  - Gambar (.jpg .jpeg .png .bmp .gif) : dimuat dengan stb_image.
//  - Video  (.mpg .mpeg, MPEG-1)         : didekode dengan pl_mpeg, diputar berulang.
//    Suara (opsional): file .wav dengan nama sama di folder yang sama
//    (mis. thankyou.mpg + thankyou.wav). Suara hanya aktif di Windows.
// Semua frame diunggah ke satu tekstur OpenGL yang digambar oleh ImGui.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h> // PlaySoundA (butuh -lwinmm)
#endif

#include <GLFW/glfw3.h>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

// Library pihak ketiga: peringatan kompilernya dimatikan agar -Wall tetap bersih.
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wtype-limits"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wcast-function-type"
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "vendor/stb_image.h"
#define PL_MPEG_IMPLEMENTATION
#include "vendor/pl_mpeg.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

class MediaView {
public:
    ~MediaView() { tutup(); }

    // Buka gambar/video. Return "" jika berhasil, selain itu pesan error.
    std::string buka(const std::string &file) {
        tutup();
        std::string ext = ekstensi(file);
        if (ext == "mpg" || ext == "mpeg") return bukaVideo(file);
        return bukaGambar(file);
    }

    void tutup() {
        berhenti();
        if (plm_) {
            plm_destroy(plm_);
            plm_ = nullptr;
        }
        if (tex_) {
            glDeleteTextures(1, &tex_);
            tex_ = 0;
        }
        rgb_.clear();
        w_ = h_ = 0;
        suara_.clear();
    }

    bool ada() const { return tex_ != 0; }
    bool video() const { return plm_ != nullptr; }
    unsigned int tekstur() const { return tex_; }
    int lebar() const { return w_; }
    int tinggi() const { return h_; }

    // Panggil tiap frame: majukan video sebesar dt detik.
    void update(double dt) {
        if (!plm_) return;
        if (dt > 0.1) dt = 0.1; // jendela sempat macet: jangan loncat jauh
        plm_decode(plm_, dt);
        if (plm_has_ended(plm_)) { // ulang dari awal, suara ikut diulang
            plm_rewind(plm_);
            mulaiSuara();
        }
    }

private:
    plm_t *plm_ = nullptr;
    unsigned int tex_ = 0;
    int w_ = 0, h_ = 0;
    std::vector<uint8_t> rgb_;
    std::string suara_;

    static std::string ekstensi(const std::string &f) {
        size_t p = f.find_last_of('.');
        if (p == std::string::npos) return "";
        std::string e = f.substr(p + 1);
        for (char &c : e) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return e;
    }

    void buatTekstur(int w, int h, int format, const void *data) {
        w_ = w;
        h_ = h;
        glGenTextures(1, &tex_);
        glBindTexture(GL_TEXTURE_2D, tex_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
    }

    std::string bukaGambar(const std::string &file) {
        int w = 0, h = 0, n = 0;
        unsigned char *px = stbi_load(file.c_str(), &w, &h, &n, 4);
        if (!px) return "gambar tidak bisa dibuka: " + file;
        buatTekstur(w, h, GL_RGBA, px);
        stbi_image_free(px);
        return "";
    }

    static void saatFrame(plm_t *, plm_frame_t *frame, void *user) {
        MediaView *self = static_cast<MediaView *>(user);
        plm_frame_to_rgb(frame, self->rgb_.data(), self->w_ * 3);
        glBindTexture(GL_TEXTURE_2D, self->tex_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, self->w_, self->h_, GL_RGB, GL_UNSIGNED_BYTE,
                        self->rgb_.data());
    }

    std::string bukaVideo(const std::string &file) {
        plm_ = plm_create_with_filename(file.c_str());
        if (!plm_) return "video tidak bisa dibuka: " + file;
        plm_set_audio_enabled(plm_, 0); // suara diputar terpisah (lihat mulaiSuara)
        int w = plm_get_width(plm_), h = plm_get_height(plm_);
        if (w <= 0 || h <= 0) {
            plm_destroy(plm_);
            plm_ = nullptr;
            return "format video tidak didukung (harus MPEG-1 .mpg): " + file;
        }
        rgb_.assign(static_cast<size_t>(w) * h * 3, 0);
        buatTekstur(w, h, GL_RGB, rgb_.data());
        plm_set_video_decode_callback(plm_, &MediaView::saatFrame, this);

        size_t titik = file.find_last_of('.');
        suara_ = file.substr(0, titik) + ".wav";
        mulaiSuara();
        return "";
    }

    void mulaiSuara() {
#if defined(_WIN32)
        if (!suara_.empty()) PlaySoundA(suara_.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#endif
    }

    void berhenti() {
#if defined(_WIN32)
        if (!suara_.empty()) PlaySoundA(nullptr, nullptr, 0);
#endif
    }
};

#endif
