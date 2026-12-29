# OBS vMix Studio UI

[![Release](https://img.shields.io/github/v/release/dannywahyuddd-boop/obs-vmix-studio?style=flat-square&color=2563eb)](https://github.com/dannywahyuddd-boop/obs-vmix-studio/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0f172a?style=flat-square)](#instalasi-windows-x64)
[![OBS Studio](https://img.shields.io/badge/OBS%20Studio-33%2B-16a34a?style=flat-square)](#instalasi-windows-x64)
[![License](https://img.shields.io/badge/License-GPL--2.0-475569?style=flat-square)](LICENSE)

Plugin antarmuka ala **vMix** untuk **OBS Studio 33+ (Windows 64-bit)** yang menghadirkan panel transisi tengah lengkap dengan T-Bar vertikal, grid kartu input *live preview* GPU, mode *minimize* hemat ruang, *drag-and-drop* urutan kamera, 4 kanal overlay independen, serta 32 hotkey *native* OBS dalam satu tema gelap **vMix Dark Studio**.

---

## Fitur Utama

### 1. Panel Transisi Tengah (Pengganti Panel Bawaan Studio Mode)
* **Tombol Transisi Cepat:** `Quick Play`, `Cut`, `Fade`, `Wipe`, dan `FTB` (*Fade to Black*).
* **T-Bar Vertikal:** Transisi manual halus langsung dari tengah layar Preview–Program.
* **Preset Durasi & Overlay:** Pilihan durasi cepat `300ms`, `500ms`, dan `1s`, plus tombol status/matikan cepat **Overlay 1–4**.
* **Monitoring Produksi:** Jam digital *real-time* dan indikator status **`OFF AIR` / `REC` / `LIVE` / `LIVE + REC`**.

### 2. Grid Kartu Input (`vMix Inputs`) & Live GPU Preview
* **Tally Warna Otomatis:** Header **Hijau** (Program), **Oranye** (Preview), dan **Biru** (Standby).
* **Kontrol Lengkap per Kartu:** `Quick Play`, `Cut`, toggle `Audio` (mute/unmute sumber audio di scene), `Overlay 1–4`, dan tombol `⚙` untuk kelola scene (*Rename, Duplicate, Hapus, Filters*) serta *Properties / Filters / Visibility* tiap source di dalamnya.
* **Responsif & Pencarian:** Filter **`All`** / **`Active Ov`**, kotak pencarian input, dan pilihan ukuran kartu **`S` / `M` / `L`** yang tersimpan otomatis.
* **Quick Bottom Bar:** Tombol cepat **`+ Add Input`** (Camera/HDMI, Video/Media, Image/Logo, Text/Lower Third, Browser, Display Capture, Blank Scene), `Record`, `Stream`, `Studio Mode`, dan `Refresh Inputs`.

### 3. Mode Minimize *Title-Only* (Hemat Ruang & GPU)
* Klik **`−`** pada kartu (atau **`Min All` / `Max All`**) untuk menyembunyikan preview GPU dan tombol bawah, menyisakan bar judul tipis (~28 px) dengan indikator tally.
* Kartu yang di-minimize otomatis bertumpuk vertikal (**5–7 kartu dalam 1 kolom**) di samping kartu kamera yang terbuka, sekaligus menghentikan render GPU agar beban CPU/GPU tetap sangat ringan.
* Kartu overlay yang sedang aktif saat terlipat menampilkan badge **`[OV1]`–`[OV4]`** pada judulnya.
* **Klik Kanan Bar Judul:** Membuka menu cepat (`Quick Play`, `Cut`, `Mute/Unmute Audio`, `Overlay 1–4`, dan manajemen Scene/Source) tanpa harus membuka kartu terlebih dahulu.

### 4. Drag & Drop Urutan Kartu + Pengecualian `Lock Docks`
* **Geser Urutan Bebas:** Tahan klik kiri pada bar judul kartu, lalu seret ke kartu lain untuk memindahkan posisinya. Urutan baru otomatis tersimpan dan langsung menyelaraskan nomor kartu (`1–12`) beserta hotkey-nya.
* **Tetap Fleksibel Saat Dock Dikunci:** Ketika **Docks → Lock Docks** diaktifkan di OBS, dock lain tetap terkunci sedangkan khusus dock **`vMix Inputs`** tetap dapat digeser atau dipindah ke monitor lain.

### 5. 32 Hotkey Native OBS
Terdaftar langsung di **Settings → Hotkeys** OBS Studio dan tersimpan di profil OBS:
* **8 Kontrol Utama:** `FTB`, `Cut`, `Fade`, `Wipe`, dan `Overlay 1–4 (Preview On / Off)`.
* **24 Hotkey Direct-to-Program:** `Input 1–12 -> Program (Cut)` dan `Input 1–12 -> Program (Quick Play)` — langsung menayangkan kamera/input ke layar **Program** meskipun Studio Mode sedang aktif.

---

## Instalasi (Windows x64)

### Cara 1: Menggunakan Installer `.exe` (Direkomendasikan)
1. Tutup **OBS Studio** sepenuhnya (pastikan tidak berjalan di *system tray*).
2. Buka halaman [**Releases**](https://github.com/dannywahyuddd-boop/obs-vmix-studio/releases/latest), lalu unduh **`OBS-vMix-Studio-Setup-1.0.0-x64.exe`**.
3. Jalankan installer hingga selesai (plugin dan tema otomatis terpasang ke direktori OBS Studio).
4. Buka OBS Studio, masuk ke **Settings → Appearance → Theme**, lalu pilih **`vMix Dark Studio`**.

### Cara 2: Versi Portabel (`.zip`)
1. Unduh **`obs-vmix-ui-1.0.0-windows-x64.zip`** dari halaman [**Releases**](https://github.com/dannywahyuddd-boop/obs-vmix-studio/releases/latest).
2. Ekstrak folder `obs-plugins` dan `data` ke direktori instalasi OBS Studio (`C:\Program Files\obs-studio\`).
3. Salin file tema `theme/vMixDark.ovt` ke folder tema OBS (`C:\Program Files\obs-studio\data\obs-studio\themes\`), lalu buka OBS Studio.

---

## Rekomendasi Setup Hotkey

Buka **Settings → Hotkeys**, ketik **`vMix:`** pada kotak **Filter**, lalu atur sesuai alur kerja operator:

| Fungsi Hotkey | Contoh Tombol | Keterangan |
| :--- | :---: | :--- |
| `vMix: Input 1–5 -> Program (Cut)` | `1` – `5` / Numpad `1`–`5` | Potong instan kamera 1–5 langsung ke Program |
| `vMix: Input 1–5 -> Program (Quick Play)` | `Alt + 1` – `Alt + 5` | Pindah halus (Fade) kamera 1–5 langsung ke Program |
| `vMix: Fade (Preview -> Program)` | `Space` / `Enter` | Transisi Fade dari Preview ke Program |
| `vMix: Cut (Preview -> Program)` | `C` | Transisi Cut dari Preview ke Program |
| `vMix: Overlay 1–4 (Preview On / Off)` | `F1` – `F4` | Tampilkan / matikan Overlay 1–4 |
| `vMix: FTB (Fade to Black)` | `F12` | Gelapkan layar Program (Fade to Black) |

---

## Kompatibilitas

* **Sistem Operasi:** Windows 10 / Windows 11 (64-bit)
* **OBS Studio:** Versi 33.0+ (diuji pada OBS Studio 33.0.3)

---

## Lisensi

Proyek ini dirilis di bawah lisensi **GNU General Public License v2.0 (GPL-2.0)** — lihat file [LICENSE](LICENSE) untuk detail lengkap.

Dikembangkan oleh **Multimaxx Production**.
