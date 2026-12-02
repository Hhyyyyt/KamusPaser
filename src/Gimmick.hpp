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
#include <shellapi.h> 
#endif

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
          
                if (line.size() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF)
                    line = line.substr(3);
            }
            line = trim(line);
            if (line.empty()) continue;
            if (lower(line).rfind("kata", 0) == 0) continue; 
            size_t koma = line.find(',');
            if (koma == std::string::npos) continue;
            std::string kata = normalisasi(line.substr(0, koma));
            std::string file = trim(line.substr(koma + 1));
            if (!kata.empty() && !file.empty()) tree_.insert(kata, file);
        }
        return tree_.size() > 0;
    }

    std::string file(const std::string &teks) const {
        const RBNode *n = tree_.find(normalisasi(teks));
        return n ? n->values[0] : "";
    }

    std::string file(const Kamus &kamus, Arah arah, const std::string &teks) const {
        std::string f = file(teks); 
        if (!f.empty() || arah != Arah::PASER_INDONESIA) return f;

        const RBNode *node = kamus.pohon(arah).find(normalisasi(teks));
        if (node) {
            for (const std::string &v : node->values) {
                f = file(v);
                if (!f.empty()) return f;
            }
            return "";
        }
      
        std::string t = trim(kamus.terjemah(teks, arah).teks);
        while (!t.empty() && !std::isalnum(static_cast<unsigned char>(t.back()))) t.pop_back();
        while (!t.empty() && !std::isalnum(static_cast<unsigned char>(t.front()))) t.erase(t.begin());
        return file(t);
    }

    std::string jalankan(const std::string &teks, bool cetak = true) const {
        const RBNode *n = tree_.find(normalisasi(teks));
        if (!n) return "";
        std::string pesan = buka(n->values[0]);
        if (cetak) std::cout << "  [gimmick] " << pesan << "\n";
        return pesan;
    }

    std::string jalankan(const Kamus &kamus, Arah arah, const std::string &teks, bool cetak = true) const {
        std::string f = file(kamus, arah, teks);
        if (f.empty()) return "";
        std::string pesan = buka(f);
        if (cetak) std::cout << "  [gimmick] " << pesan << "\n";
        return pesan;
    }

private:
    RedBlackTree tree_;

    static std::string buka(const std::string &file) {
        std::ifstream cek(file, std::ios::binary);
        if (!cek) return "file tidak ditemukan: " + file;

#if defined(_WIN32)
    
        std::string w = file;
        for (char &c : w) if (c == '/') c = '\\';
        HINSTANCE r = ShellExecuteA(nullptr, "open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(r) <= 32) return "gagal membuka file, buka manual: " + file;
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
        if (ret != 0) return "gagal membuka file, buka manual: " + file;
#endif
        return "membuka " + file;
    }
};

#endif
