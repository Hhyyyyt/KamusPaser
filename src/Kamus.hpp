#ifndef KAMUS_HPP
#define KAMUS_HPP

#include <cctype>
#include <fstream>
#include <string>
#include <vector>

#include "RedBlackTree.hpp"

enum class Arah { INDONESIA_PASER, PASER_INDONESIA };

inline const char *namaArah(Arah a) {
    return a == Arah::INDONESIA_PASER ? "Indonesia -> Paser" : "Paser -> Indonesia";
}

// ---------- fungsi bantu string ----------
inline std::string trim(const std::string &s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

inline std::string lower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Rapikan input: trim, huruf kecil, spasi ganda jadi satu.
inline std::string normalisasi(const std::string &s) {
    std::string out;
    bool spasi = false;
    for (char ch : lower(trim(s))) {
        if (std::isspace(static_cast<unsigned char>(ch))) {
            spasi = true;
        } else {
            if (spasi && !out.empty()) out += ' ';
            spasi = false;
            out += ch;
        }
    }
    return out;
}

struct HasilTerjemah {
    std::string teks;
    std::vector<std::string> catatan; // padanan lain untuk kata yang punya banyak arti
    int tidakDitemukan = 0;
};

class Kamus {
public:
    // ---------- muat data ----------
    bool muat(const std::string &path) {
        std::ifstream in(path);
        if (!in) return false;
        path_ = path;

        std::string line;
        bool barisPertama = true;
        while (std::getline(in, line)) {
            if (barisPertama && line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
                line = line.substr(3); // buang BOM
            line = trim(line);         // sekaligus membuang '\r' dari file CRLF
            if (line.empty()) continue;

            if (barisPertama) {
                barisPertama = false;
                if (lower(line).rfind("indonesia", 0) == 0) continue; // header
            }

            size_t koma = line.find(',');
            if (koma == std::string::npos) continue;
            std::string indo = normalisasi(line.substr(0, koma));
            std::string paser = normalisasi(line.substr(koma + 1));
            if (indo.empty() || paser.empty()) continue;
            tambahDiMemori(indo, paser);
        }
        return pasangan_ > 0;
    }

    // Tambah kata saat program berjalan, sekaligus disimpan ke CSV.
    // Return: 1 = berhasil, 0 = sudah ada, -1 = tersimpan di memori tapi gagal tulis file.
    int tambah(const std::string &indoMentah, const std::string &paserMentah) {
        std::string indo = normalisasi(indoMentah);
        std::string paser = normalisasi(paserMentah);
        if (indo.empty() || paser.empty()) return 0;
        if (!tambahDiMemori(indo, paser)) return 0;

        if (path_.empty()) return -1;
        bool perluNewline = !berakhirNewline(path_);
        std::ofstream out(path_, std::ios::app);
        if (!out) return -1;
        if (perluNewline) out << "\n";
        out << indo << "," << paser << "\n";
        return 1;
    }

    // ---------- pencarian ----------
    const RedBlackTree &pohon(Arah a) const {
        return a == Arah::INDONESIA_PASER ? indo_ : paser_;
    }

    // ---------- terjemahan ----------
    // Mencocokkan frasa terpanjang lebih dulu (maks. MAKS_FRASA kata),
    // supaya entri seperti "telapak tangan" atau "di mana" tidak terpecah.
    HasilTerjemah terjemah(const std::string &teks, Arah arah) const {
        const RedBlackTree &tree = pohon(arah);
        std::vector<Token> tok = tokenisasi(teks);
        HasilTerjemah hasil;

        size_t i = 0;
        while (i < tok.size()) {
            if (tok[i].core.empty()) { // hanya tanda baca
                hasil.teks += tok[i].lead + " ";
                ++i;
                continue;
            }

            bool cocok = false;
            size_t maks = std::min(MAKS_FRASA, tok.size() - i);
            for (size_t n = maks; n >= 1; --n) {
                if (!spanValid(tok, i, n)) continue;

                std::string frasa = tok[i].core;
                for (size_t k = 1; k < n; ++k) frasa += " " + tok[i + k].core;

                const RBNode *node = tree.find(frasa);
                if (!node) continue;

                hasil.teks += tok[i].lead + node->values[0] + tok[i + n - 1].trail + " ";
                if (node->values.size() > 1) {
                    std::string c = "'" + frasa + "' juga: ";
                    for (size_t v = 1; v < node->values.size() && v <= 4; ++v) {
                        if (v > 1) c += ", ";
                        c += node->values[v];
                    }
                    hasil.catatan.push_back(c);
                }
                i += n;
                cocok = true;
                break;
            }

            if (!cocok) {
                if (semuaAngka(tok[i].core)) {
                    hasil.teks += tok[i].lead + tok[i].core + tok[i].trail + " ";
                } else {
                    hasil.teks += tok[i].lead + "[" + tok[i].core + "]" + tok[i].trail + " ";
                    ++hasil.tidakDitemukan;
                }
                ++i;
            }
        }
        return hasil;
    }

    int jumlahPasangan() const { return pasangan_; }
    const std::string &path() const { return path_; }

private:
    static constexpr size_t MAKS_FRASA = 4;

    struct Token {
        std::string lead, core, trail;
    };

    RedBlackTree indo_;
    RedBlackTree paser_;
    std::string path_;
    int pasangan_ = 0;

    bool tambahDiMemori(const std::string &indo, const std::string &paser) {
        bool baru = indo_.insert(indo, paser);
        paser_.insert(paser, indo);
        if (baru) ++pasangan_;
        return baru;
    }

    static bool berakhirNewline(const std::string &path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) return true;
        in.seekg(0, std::ios::end);
        if (in.tellg() <= 0) return true;
        in.seekg(-1, std::ios::end);
        char ch = 0;
        in.get(ch);
        return ch == '\n';
    }

    static bool semuaAngka(const std::string &s) {
        if (s.empty()) return false;
        for (char c : s)
            if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        return true;
    }

    // Pecah per spasi, pisahkan tanda baca di depan/belakang tiap kata.
    static std::vector<Token> tokenisasi(const std::string &teks) {
        std::vector<Token> out;
        size_t i = 0;
        while (i < teks.size()) {
            while (i < teks.size() && std::isspace(static_cast<unsigned char>(teks[i]))) ++i;
            if (i >= teks.size()) break;
            size_t j = i;
            while (j < teks.size() && !std::isspace(static_cast<unsigned char>(teks[j]))) ++j;

            std::string w = teks.substr(i, j - i);
            size_t a = 0, b = w.size();
            while (a < b && !std::isalnum(static_cast<unsigned char>(w[a]))) ++a;
            while (b > a && !std::isalnum(static_cast<unsigned char>(w[b - 1]))) --b;

            Token t;
            if (a == b) { // semua tanda baca
                t.lead = w;
            } else {
                t.lead = w.substr(0, a);
                t.core = lower(w.substr(a, b - a));
                t.trail = w.substr(b);
            }
            out.push_back(t);
            i = j;
        }
        return out;
    }

    // Frasa tidak boleh melintasi tanda baca (mis. "ibu, jari").
    static bool spanValid(const std::vector<Token> &tok, size_t i, size_t n) {
        for (size_t k = 0; k < n; ++k) {
            if (tok[i + k].core.empty()) return false;
            if (k + 1 < n && !tok[i + k].trail.empty()) return false;
            if (k > 0 && !tok[i + k].lead.empty()) return false;
        }
        return true;
    }
};

#endif
