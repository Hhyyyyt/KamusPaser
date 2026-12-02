# Kamus Indonesia <-> Paser (C++)

Tugas Besar Struktur Data: kamus dua arah Indonesia <-> Bahasa Paser (Kalimantan Timur)
berbasis **Red-Black Tree**, berjalan di terminal (MSYS2).

## Struktur proyek

```
KamusPaser/
├── data/data.csv          # dataset: kolom indonesia,paser (satu pasangan per baris)
├── data/gimmick.csv       # kata pemicu easter egg -> file di assets/
├── assets/                # gambar & video gimmick
├── src/
│   ├── RedBlackTree.hpp   # Red-Black Tree (insert, find, prefix search, validasi, cetak pohon)
│   ├── Kamus.hpp          # muat CSV, tambah kata, mesin terjemah
│   ├── Gimmick.hpp        # easter egg (membuka gambar/video)
│   └── main.cpp           # menu interaktif
├── Makefile
└── README.md
```

## Cara menjalankan di MSYS2

1. Pasang compiler (sekali saja). Di shell **MSYS2 UCRT64**:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc make
   ```
   (Jika memakai shell **MSYS** biasa: `pacman -S --needed gcc make`)

2. Masuk ke folder proyek. Drive `C:` ada di `/c/`:
   ```bash
   cd /c/Users/NAMA_ANDA/Downloads/KamusPaser
   ```

3. Kompilasi dan jalankan:
   ```bash
   make run
   ```
   Tanpa `make`:
   ```bash
   g++ -std=c++17 -O2 -o kamus src/main.cpp
   ./kamus
   ```

Jalankan dari folder proyek agar `data/data.csv` terbaca. Path lain bisa diberikan: `./kamus path/ke/data.csv`.

## Fitur

| Menu | Fungsi |
|------|--------|
| 1 | Terjemahkan teks/kalimat. Frasa terpanjang dicocokkan dulu (mis. `telapak tangan`, `di mana`). Kata yang tidak ada ditandai `[kata]`. |
| 2 | Cari kata beserta semua padanannya, dengan saran jika tidak ketemu. |
| 3 | Cari kata berawalan tertentu (prefix search). |
| 4 | Ganti arah: Indonesia -> Paser atau Paser -> Indonesia. |
| 5 | Tambah kata baru, langsung disimpan ke `data.csv`. |
| 6 | Daftar semua kata urut abjad (traversal in-order). |
| 7 | Tampilkan struktur pohon (`[R]` merah, `[B]` hitam). |
| 8 | Statistik: jumlah kata, tinggi pohon, validasi sifat Red-Black. |

## Gimmick

Di menu 1, jika seluruh teks yang diketik sama dengan kata pemicu, file terkait dibuka dengan aplikasi bawaan Windows:
`abu`, `bodoh`, `bohong`, `bungkam`, `buruk`, `terimakasih` / `terima kasih`.
Tambah gimmick baru dengan menaruh file di `assets/` lalu menambah baris `kata,assets/namafile` di `data/gimmick.csv`.

## Struktur data

- Dua pohon dibangun dari CSV yang sama: kunci Indonesia dan kunci Paser (seperti proyek Kamus English-Indonesia).
- Satu kunci boleh punya banyak padanan (mis. `kecil -> alus, idi`) karena baris duplikat digabung, bukan dibuang.
- Pencarian, penyisipan: O(log n). Prefix search memangkas cabang sehingga tidak memindai seluruh pohon.

## Sumber data

Dataset awal (sekitar 350 pasangan) disusun dari:

- *Kamus Bahasa Paser-Bahasa Indonesia*, Rusbiyantoro dkk. (2014), Kantor Bahasa Prov. Kalimantan Timur, sebagaimana dirangkum detikKalimantan, "Kamus Kosakata Bahasa Paser Kaltim Sehari-hari".
- *Kamus Bahasa Paser untuk Sekolah Dasar*, Sudirman Matalil (2009).

Catatan: bahasa Paser punya banyak dialek dan ejaan yang bervariasi. Tanda diakritik (é, ê) dihilangkan agar aman di terminal, dan
kata dengan beberapa bentuk dicatat sebagai padanan terpisah. Kamus lengkapnya (PDF) tersedia di situs Balai Bahasa Kaltim
dan bisa dipakai untuk menambah data.
