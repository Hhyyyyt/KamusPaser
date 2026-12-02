# Kamus Indonesia <-> Paser (C++)

Tugas Besar Struktur Data: kamus dua arah Indonesia <-> Bahasa Paser (Kalimantan Timur)
berbasis **Red-Black Tree**, berjalan di terminal (MSYS2).

## Tampilan (GUI)

Aplikasi berjalan sebagai jendela GUI memakai **Dear ImGui + GLFW + OpenGL3**
dengan tema terang bernuansa kertas & hutan (krem, hijau hutan, terakota) dan font **Poppins**. Isi jendela:

- tombol pilihan mode: **Indonesia ke Paser** / **Paser ke Indonesia**
- kotak input + tombol **Cari** (atau tekan Enter)
- kartu hasil: padanan kata, terjemahan kalimat, catatan padanan lain, dan saran kata mirip
- **area kosong di bawah kartu hasil** dipakai untuk gimmick: gambar/video tampil langsung di dalam GUI
  (tidak membuka aplikasi lain). Tombol **Tutup** menyembunyikannya.

Kata yang persis ada di kamus menampilkan semua padanannya; teks lain diterjemahkan per kata/frasa.
Fitur terminal lain (prefix search, tampil pohon, statistik) hanya ada di versi CLI (`make cli`).

## Struktur proyek

```
KamusPaser/
├── data/data.csv          # dataset: kolom indonesia,paser
├── data/gimmick.csv       # kata pemicu easter egg -> file di assets/
├── assets/                # gambar, video (.mpg + .wav), dan font gimmick/UI
│   └── fonts/             # Poppins (OFL)
├── src/
│   ├── RedBlackTree.hpp   # Red-Black Tree
│   ├── Kamus.hpp          # muat CSV, mesin terjemah
│   ├── Gimmick.hpp        # easter egg: kata pemicu -> file (RB-Tree)
│   ├── Media.hpp          # penampil gambar/video di dalam GUI
│   ├── vendor/            # stb_image.h (gambar), pl_mpeg.h (video MPEG-1)
│   ├── main.cpp           # GUI (ImGui)
│   └── main_cli.cpp       # versi terminal lama
├── third_party/imgui/     # diunduh otomatis oleh make (butuh git)
├── Makefile
└── README.md
```

## Cara menjalankan di MSYS2

1. Pasang paket (sekali saja). Di shell **MSYS2 UCRT64**:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw make git
   ```

2. Masuk ke folder proyek (drive `C:` ada di `/c/`):
   ```bash
   cd /c/Users/NAMA_ANDA/Downloads/KamusPaser
   ```

3. Kompilasi dan jalankan (ImGui diunduh otomatis saat pertama kali, butuh internet):
   ```bash
   make run
   ```
   Versi terminal lama: `make cli`.

Jalankan dari folder proyek agar `data/data.csv` dan `assets/` terbaca.

## Gimmick

Jika seluruh teks yang dicari sama dengan kata pemicu, gambar/video langsung tampil di area kosong GUI.
Di mode **Paser ke Indonesia**, gimmick juga muncul jika arti Indonesia dari kata Paser yang diketik adalah kata pemicu
(mis. `using` = kucing, `bungang` / `oal` = bodoh). Kata pemicu:
`abu`, `bodoh`, `bohong`, `bungkam`, `buruk`, `kucing`, `terimakasih` / `terima kasih`.

- Gambar: `.jpg .jpeg .png .bmp .gif`.
- Video: harus **MPEG-1 (.mpg)** karena didekode langsung di dalam program. Konversi dari mp4 dengan ffmpeg:
  ```bash
  ffmpeg -i input.mp4 -an -vf scale=640:-2 -c:v mpeg1video -b:v 1200k -f mpeg assets/nama.mpg
  ffmpeg -i input.mp4 -vn -ac 2 -ar 22050 assets/nama.wav   # suara (opsional)
  ```
- Suara: file `.wav` dengan nama sama di folder yang sama (mis. `thankyou.mpg` + `thankyou.wav`), aktif di Windows.
- Tambah gimmick baru: taruh file di `assets/` lalu tambah baris `kata,assets/namafile` di `data/gimmick.csv`.
- Versi CLI (`make cli`) tetap membuka file dengan aplikasi bawaan sistem.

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
