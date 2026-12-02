#include <iostream>
#include <string>
#include <vector>

#include "Gimmick.hpp"
#include "Kamus.hpp"

using namespace std;

static bool bacaBaris(const string &prompt, string &out) {
    cout << prompt;
    if (!getline(cin, out)) return false; // EOF (Ctrl+D / Ctrl+Z)
    if (!out.empty() && out.back() == '\r') out.pop_back();
    return true;
}

static string gabung(const vector<string> &v) {
    string s;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) s += ", ";
        s += v[i];
    }
    return s;
}

static const char *labelAsal(Arah a) { return a == Arah::INDONESIA_PASER ? "Indonesia" : "Paser"; }
static const char *labelTujuan(Arah a) { return a == Arah::INDONESIA_PASER ? "Paser" : "Indonesia"; }

static void tampilMenu(Arah arah, const Kamus &k) {
    cout << "\n==============================================\n"
         << "      KAMUS INDONESIA <-> PASER (C++)\n"
         << "==============================================\n"
         << " Arah aktif : " << namaArah(arah) << "\n"
         << " Jumlah kata: " << k.pohon(Arah::INDONESIA_PASER).size() << " (Indonesia) | "
         << k.pohon(Arah::PASER_INDONESIA).size() << " (Paser)\n"
         << "----------------------------------------------\n"
         << " 1. Terjemahkan teks\n"
         << " 2. Cari kata (semua padanan)\n"
         << " 3. Cari kata berawalan (prefix)\n"
         << " 4. Ganti arah terjemahan\n"
         << " 5. Tambah kata baru\n"
         << " 6. Daftar semua kata (urut abjad)\n"
         << " 7. Lihat struktur Red-Black Tree\n"
         << " 8. Statistik pohon\n"
         << " 0. Keluar\n"
         << "----------------------------------------------\n";
}

static void menuTerjemah(const Kamus &k, const Gimmick &g, Arah arah) {
    cout << "\nMode terjemah " << namaArah(arah) << ". Kosongkan baris untuk kembali.\n";
    string teks;
    while (bacaBaris(string(labelAsal(arah)) + "> ", teks)) {
        if (trim(teks).empty()) break;
        HasilTerjemah h = k.terjemah(teks, arah);
        cout << labelTujuan(arah) << "  : " << trim(h.teks) << "\n";
        for (const string &c : h.catatan) cout << "  catatan: " << c << "\n";
        if (h.tidakDitemukan > 0)
            cout << "  (" << h.tidakDitemukan << " kata tidak ada di kamus, ditandai [ ])\n";
        g.jalankan(teks);
    }
}

static void menuCari(const Kamus &k, Arah arah) {
    string kata;
    if (!bacaBaris(string("Kata/frasa ") + labelAsal(arah) + ": ", kata)) return;
    string kunci = normalisasi(kata);
    if (kunci.empty()) return;

    const RBNode *n = k.pohon(arah).find(kunci);
    if (n) {
        cout << "  " << n->key << " -> " << gabung(n->values) << "\n";
        return;
    }

    cout << "  '" << kunci << "' tidak ditemukan.\n";
    size_t panjang = min<size_t>(2, kunci.size());
    vector<const RBNode *> mirip = k.pohon(arah).prefixSearch(kunci.substr(0, panjang), 5);
    if (!mirip.empty()) {
        cout << "  Mungkin maksud Anda:";
        for (const RBNode *m : mirip) cout << " " << m->key << ";";
        cout << "\n";
    }
}

static void menuPrefix(const Kamus &k, Arah arah) {
    string awalan;
    if (!bacaBaris(string("Awalan kata ") + labelAsal(arah) + ": ", awalan)) return;
    string p = normalisasi(awalan);
    if (p.empty()) return;

    vector<const RBNode *> hasil = k.pohon(arah).prefixSearch(p, 30);
    if (hasil.empty()) {
        cout << "  Tidak ada kata berawalan '" << p << "'.\n";
        return;
    }
    for (const RBNode *n : hasil) cout << "  " << n->key << " -> " << gabung(n->values) << "\n";
    if (hasil.size() == 30) cout << "  (ditampilkan 30 hasil pertama)\n";
}

static void menuTambah(Kamus &k) {
    string indo, paser;
    if (!bacaBaris("Kata Indonesia: ", indo)) return;
    if (normalisasi(indo).empty()) {
        cout << "  Dibatalkan.\n";
        return;
    }
    if (!bacaBaris("Padanan Paser : ", paser)) return;
    if (normalisasi(paser).empty()) {
        cout << "  Dibatalkan.\n";
        return;
    }
    if (indo.find(',') != string::npos || paser.find(',') != string::npos) {
        cout << "  Tanda koma tidak boleh dipakai (format CSV).\n";
        return;
    }

    int r = k.tambah(indo, paser);
    if (r == 1)
        cout << "  Tersimpan: " << normalisasi(indo) << " <-> " << normalisasi(paser) << "\n";
    else if (r == 0)
        cout << "  Pasangan itu sudah ada di kamus.\n";
    else
        cout << "  Masuk ke kamus (memori), tapi gagal menulis ke file CSV.\n";
}

static void menuDaftar(const Kamus &k, Arah arah) {
    vector<const RBNode *> semua = k.pohon(arah).inOrder();
    const size_t PER_HALAMAN = 25;
    cout << "\nDaftar kata " << labelAsal(arah) << " (" << semua.size() << " kata)\n";
    for (size_t i = 0; i < semua.size(); ++i) {
        cout << "  " << semua[i]->key << " -> " << gabung(semua[i]->values) << "\n";
        if ((i + 1) % PER_HALAMAN == 0 && i + 1 < semua.size()) {
            string x;
            if (!bacaBaris("-- Enter = lanjut, q = berhenti -- ", x) || trim(x) == "q") return;
        }
    }
}

static void menuStruktur(const Kamus &k, Arah arah) {
    string s;
    int kedalaman = 3;
    if (bacaBaris("Kedalaman yang ditampilkan (default 3): ", s) && !trim(s).empty()) {
        try {
            kedalaman = stoi(s);
        } catch (...) {
            cout << "  Input bukan angka, pakai 3.\n";
            kedalaman = 3;
        }
        if (kedalaman < 0) kedalaman = 0;
        if (kedalaman > 12) kedalaman = 12;
    }
    cout << "\nPohon kata " << labelAsal(arah) << "  ([R] merah, [B] hitam, kanan di atas)\n";
    k.pohon(arah).printTree(kedalaman);
}

static void menuStatistik(const Kamus &k) {
    for (Arah a : {Arah::INDONESIA_PASER, Arah::PASER_INDONESIA}) {
        const RedBlackTree &t = k.pohon(a);
        cout << "\nPohon " << labelAsal(a) << ":\n"
             << "  jumlah kata   : " << t.size() << "\n"
             << "  tinggi pohon  : " << t.height() << "\n"
             << "  valid RB-Tree : " << (t.isValid() ? "ya" : "TIDAK") << "\n";
    }
    cout << "\nTotal pasangan terjemahan: " << k.jumlahPasangan() << "\n"
         << "File data: " << k.path() << "\n";
}

int main(int argc, char *argv[]) {
    Kamus kamus;

    vector<string> kandidat;
    if (argc > 1) kandidat.push_back(argv[1]);
    kandidat.push_back("data/data.csv");
    kandidat.push_back("../data/data.csv");
    kandidat.push_back("data.csv");

    bool ok = false;
    for (const string &p : kandidat) {
        if (kamus.muat(p)) {
            ok = true;
            break;
        }
    }
    if (!ok) {
        cerr << "Gagal membaca data kamus. Jalankan program dari folder proyek,\n"
             << "atau beri path CSV: ./kamus data/data.csv\n";
        return 1;
    }

    Gimmick gimmick; // opsional: kalau file tidak ada, program tetap jalan
    for (const char *p : {"data/gimmick.csv", "../data/gimmick.csv", "gimmick.csv"})
        if (gimmick.muat(p)) break;

    Arah arah = Arah::INDONESIA_PASER;
    string pilihan;

    while (true) {
        tampilMenu(arah, kamus);
        if (!bacaBaris("Pilih menu: ", pilihan)) break;
        pilihan = trim(pilihan);

        if (pilihan == "1") menuTerjemah(kamus, gimmick, arah);
        else if (pilihan == "2") menuCari(kamus, arah);
        else if (pilihan == "3") menuPrefix(kamus, arah);
        else if (pilihan == "4") {
            arah = (arah == Arah::INDONESIA_PASER) ? Arah::PASER_INDONESIA : Arah::INDONESIA_PASER;
            cout << "  Arah sekarang: " << namaArah(arah) << "\n";
        }
        else if (pilihan == "5") menuTambah(kamus);
        else if (pilihan == "6") menuDaftar(kamus, arah);
        else if (pilihan == "7") menuStruktur(kamus, arah);
        else if (pilihan == "8") menuStatistik(kamus);
        else if (pilihan == "0") break;
        else cout << "  Pilihan tidak dikenal.\n";
    }

    cout << "\nTerima kasih. Sampai jumpa!\n";
    return 0;
}
