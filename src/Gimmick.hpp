#ifndef GIMMICK_HPP
#define GIMMICK_HPP

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include "Kamus.hpp"
#include "RedBlackTree.hpp"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h> // ShellExecuteA
#endif

// Easter egg: kata tertentu membuka gambar/video (seperti proyek Kamus lama).
// Pemetaan kata -> file disimpan di Red-Black Tree, dimuat dari data/gimmick.csv.
class Gimmick {
public:
    bool muat(const std::string &path) {
        std::ifstream in(path);
        if (!in) return false;
        std::string line;
        bool pertama = true;
        while (std::getline(in, line)) {
            if (pertama) {
                pertama = false;
                // Buang BOM UTF-8 (Notepad lama menambahkannya di awal file)
                if (line.size() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF)
                    line = line.substr(3);
            }
            line = trim(line);
            if (line.empty()) continue;
            if (lower(line).rfind("kata", 0) == 0) continue; // baris header
            size_t koma = line.find(',');
            if (koma == std::string::npos) continue;
            std::string kata = normalisasi(line.substr(0, koma));
            std::string file = trim(line.substr(koma + 1));
            if (!kata.empty() && !file.empty()) tree_.insert(kata, file);
        }
        return tree_.size() > 0;
    }

    // Jika teks persis sama dengan kata pemicu, buka filenya.
    void jalankan(const std::string &teks) const {
        const RBNode *n = tree_.find(normalisasi(teks));
        if (!n) return;
        buka(n->values[0]);
    }

private:
    RedBlackTree tree_;

    static void buka(const std::string &file) {
        std::ifstream cek(file, std::ios::binary);
        if (!cek) {
            std::cout << "  [gimmick] file tidak ditemukan: " << file << "\n";
            return;
        }
        std::cout << "  [gimmick] membuka " << file << "\n";

#if defined(_WIN32)
        // Native Windows (MSYS2 UCRT64 / MinGW): panggil API Windows langsung.
        std::string w = file;
        for (char &c : w) if (c == '/') c = '\\';
        HINSTANCE r = ShellExecuteA(nullptr, "open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(r) <= 32)
            std::cout << "  [gimmick] gagal membuka file, buka manual: " << file << "\n";
#else
        int ret;
#if defined(__CYGWIN__) || defined(__MSYS__)
        std::string w = file;
        for (char &c : w) if (c == '/') c = '\\';
        std::string cmd = "cmd.exe /c start \"\" \"" + w + "\"";
#elif defined(__APPLE__)
        std::string cmd = "open \"" + file + "\" >/dev/null 2>&1 &";
#else
        std::string cmd = "xdg-open \"" + file + "\" >/dev/null 2>&1 &";
#endif
        ret = std::system(cmd.c_str());
        if (ret != 0)
            std::cout << "  [gimmick] gagal membuka file, buka manual: " << file << "\n";
#endif
    }
};

#endif