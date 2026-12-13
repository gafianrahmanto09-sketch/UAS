// ==========================================================================
//  PERANCANGAN DAN IMPLEMENTASI APLIKASI PEMESANAN JASA LAUNDRY
//  MENGGUNAKAN BAHASA PEMROGRAMAN C++  (Proyek UAS - NIM berakhir 7)
//
//  Fitur utama (sesuai tabel tugas):
//    1. Daftar layanan
//    2. Input berat (kg) / jumlah (pcs)
//    3. Hitung biaya dan diskon
//    4. Nota pemesanan
//  Fitur tambahan: cari pesanan, ubah status, rekap transaksi
// ==========================================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <cstdlib>
using namespace std;

// ---------------------------- KONSTANTA ----------------------------------
const int JUMLAH_LAYANAN = 6;
const int MAKS_ITEM      = 10;   // maksimal jenis layanan per nota
const int MAKS_TRANSAKSI = 20;   // maksimal nota yang disimpan

// ----------------------------- STRUCT ------------------------------------
struct Layanan {
    string nama;
    string satuan;       // "kg" atau "pcs"
    int    harga;        // harga per satuan
    double minJumlah;    // batas bawah input
    double maksJumlah;   // batas atas input
};

struct ItemPesanan {
    int    idxLayanan;
    double jumlah;
    int    subtotal;
};

struct Transaksi {
    int         noNota;
    string      namaPelanggan;
    ItemPesanan item[MAKS_ITEM];
    int         banyakItem;
    int         total;         // sebelum diskon
    int         diskonPersen;
    int         nilaiDiskon;
    int         totalBayar;    // setelah diskon
    int         bayar;
    int         kembalian;
    int         status;        // indeks ke NAMA_STATUS
};

// ----------------------------- DATA --------------------------------------
// Array daftar layanan (6 data)
Layanan daftarLayanan[JUMLAH_LAYANAN] = {
    {"Cuci Kering Reguler",       "kg",  6000,  1, 50},
    {"Cuci Setrika Reguler",      "kg",  8000,  1, 50},
    {"Cuci Setrika Express 1 Hr", "kg", 12000,  1, 50},
    {"Setrika Saja",              "kg",  5000,  1, 50},
    {"Cuci Bed Cover",            "pcs", 30000, 1, 10},
    {"Cuci Selimut",              "pcs", 20000, 1, 10}
};

const string NAMA_STATUS[4] = {
    "Diterima", "Sedang dicuci", "Selesai (siap diambil)", "Sudah diambil"
};

Transaksi riwayat[MAKS_TRANSAKSI];   // array transaksi
int jumlahTransaksi  = 0;
int nomorNotaBerikut = 1001;

// ==========================================================================
//  BAGIAN 1 : FUNGSI BANTU INPUT, VALIDASI, DAN FORMAT
// ==========================================================================

// Membaca satu baris input; jika input habis, program berhenti
string bacaBaris() {
    string s;
    if (!getline(cin, s)) exit(0);
    return s;
}

// Mengubah teks menjadi angka (menerima koma desimal, mis. "2,5")
bool parseAngka(string s, double &hasil) {
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == ',') s[i] = '.';
    }
    stringstream ss(s);
    char sisa;
    if (!(ss >> hasil)) return false;   // bukan angka
    if (ss >> sisa) return false;       // ada karakter sisa (mis. "3abc")
    return true;
}

// FUNGSI DENGAN NILAI BALIK: baca bilangan bulat dalam rentang [minV, maxV]
int bacaInteger(const string &pesan, int minV, int maxV) {
    double x;
    while (true) {
        cout << pesan;
        string s = bacaBaris();
        if (!parseAngka(s, x)) {
            cout << "  [!] Input tidak valid, harus berupa angka.\n";
            continue;
        }
        if (x != (int)x) {
            cout << "  [!] Input harus bilangan bulat.\n";
            continue;
        }
        if (x < minV || x > maxV) {
            cout << "  [!] Di luar batas. Masukkan angka " << minV
                 << " sampai " << maxV << ".\n";
            continue;
        }
        return (int)x;
    }
}

// FUNGSI DENGAN NILAI BALIK: baca bilangan desimal dalam rentang [minV, maxV]
double bacaDesimal(const string &pesan, double minV, double maxV) {
    double x;
    while (true) {
        cout << pesan;
        string s = bacaBaris();
        if (!parseAngka(s, x)) {
            cout << "  [!] Input tidak valid, harus berupa angka.\n";
            continue;
        }
        if (x < minV || x > maxV) {
            cout << "  [!] Di luar batas. Masukkan angka " << minV
                 << " sampai " << maxV << ".\n";
            continue;
        }
        return x;
    }
}

// Baca teks tidak kosong
string bacaTeks(const string &pesan) {
    while (true) {
        cout << pesan;
        string s = bacaBaris();
        if (!s.empty() && s.find_first_not_of(' ') != string::npos) return s;
        cout << "  [!] Isian tidak boleh kosong.\n";
    }
}

// Baca pilihan y/n
bool bacaYaTidak(const string &pesan) {
    while (true) {
        cout << pesan;
        string s = bacaBaris();
        if (s == "y" || s == "Y") return true;
        if (s == "n" || s == "N") return false;
        cout << "  [!] Ketik y atau n.\n";
    }
}

// Mengubah 1500000 menjadi "Rp 1.500.000"
string formatRupiah(int angka) {
    string s = to_string(angka);
    string hasil = "";
    int hitung = 0;
    for (int i = (int)s.length() - 1; i >= 0; i--) {
        hasil = s[i] + hasil;
        hitung++;
        if (hitung % 3 == 0 && i != 0) hasil = "." + hasil;
    }
    return "Rp " + hasil;
}

// Teks jumlah, mis. "2.50 kg" atau "1 pcs"
string teksJumlah(const ItemPesanan &it) {
    stringstream ss;
    if (daftarLayanan[it.idxLayanan].satuan == "kg")
        ss << fixed << setprecision(2) << it.jumlah << " kg";
    else
        ss << (int)it.jumlah << " " << daftarLayanan[it.idxLayanan].satuan;
    return ss.str();
}

// FUNGSI VOID: mencetak garis pemisah
void garis(char c = '=', int n = 62) {
    cout << string(n, c) << endl;
}

// ==========================================================================
//  BAGIAN 2 : FITUR UTAMA
// ==========================================================================

// FITUR 1 - Daftar layanan  (FUNGSI VOID)
void tampilkanLayanan() {
    cout << endl;
    garis();
    cout << "                 DAFTAR LAYANAN LAUNDRY\n";
    garis();
    cout << left << setw(4) << "No" << setw(28) << "Layanan"
         << setw(8) << "Satuan" << setw(12) << "Harga" << "Batas" << endl;
    garis('-');
    for (int i = 0; i < JUMLAH_LAYANAN; i++) {
        cout << left << setw(4) << (i + 1)
             << setw(28) << daftarLayanan[i].nama
             << setw(8)  << daftarLayanan[i].satuan
             << setw(12) << formatRupiah(daftarLayanan[i].harga)
             << (int)daftarLayanan[i].minJumlah << "-"
             << (int)daftarLayanan[i].maksJumlah << endl;
    }
    garis();
}

// FITUR 3 - Aturan diskon  (FUNGSI DENGAN NILAI BALIK)
// Total >= 100.000 -> 10%,  total >= 50.000 -> 5%,  selain itu 0%
int hitungDiskon(int total) {
    if (total >= 100000) return 10;
    else if (total >= 50000) return 5;
    else return 0;
}

// FITUR 4 - Nota pemesanan  (FUNGSI VOID)
void cetakNota(const Transaksi &t) {
    cout << endl;
    garis();
    cout << "                  LAUNDRY BERSIH JAYA\n";
    cout << "                   NOTA PEMESANAN\n";
    garis();
    cout << "No. Nota  : " << t.noNota << endl;
    cout << "Pelanggan : " << t.namaPelanggan << endl;
    cout << "Status    : " << NAMA_STATUS[t.status] << endl;
    garis('-');
    cout << left << setw(4) << "No" << setw(26) << "Layanan"
         << setw(12) << "Jumlah" << setw(8) << "Harga"
         << right << setw(12) << "Subtotal" << endl;
    garis('-');
    for (int i = 0; i < t.banyakItem; i++) {
        const Layanan &l = daftarLayanan[t.item[i].idxLayanan];
        cout << left << setw(4) << (i + 1)
             << setw(26) << l.nama
             << setw(12) << teksJumlah(t.item[i])
             << setw(8)  << l.harga
             << right << setw(12) << formatRupiah(t.item[i].subtotal) << endl;
    }
    garis('-');
    cout << left << setw(50) << "Total"
         << right << setw(12) << formatRupiah(t.total) << endl;
    cout << left << setw(50) << ("Diskon " + to_string(t.diskonPersen) + "%")
         << right << setw(12) << ("-" + formatRupiah(t.nilaiDiskon)) << endl;
    cout << left << setw(50) << "TOTAL BAYAR"
         << right << setw(12) << formatRupiah(t.totalBayar) << endl;
    cout << left << setw(50) << "Uang diterima"
         << right << setw(12) << formatRupiah(t.bayar) << endl;
    cout << left << setw(50) << "Kembalian"
         << right << setw(12) << formatRupiah(t.kembalian) << endl;
    garis();
    cout << "          Terima kasih atas kepercayaan Anda!\n";
    garis();
}

// FITUR 2 + 3 + 4 - Membuat pesanan baru (FUNGSI VOID)
void buatPesanan() {
    if (jumlahTransaksi >= MAKS_TRANSAKSI) {
        cout << "  [!] Penyimpanan transaksi penuh (maks "
             << MAKS_TRANSAKSI << " nota).\n";
        return;
    }

    Transaksi &t = riwayat[jumlahTransaksi];
    t.noNota        = nomorNotaBerikut;
    t.namaPelanggan = bacaTeks("Nama pelanggan : ");
    t.banyakItem    = 0;
    t.total         = 0;

    bool lagi = true;
    while (lagi) {
        tampilkanLayanan();
        int pilih = bacaInteger("Pilih layanan (1-" + to_string(JUMLAH_LAYANAN) + ") : ",
                                1, JUMLAH_LAYANAN);
        const Layanan &l = daftarLayanan[pilih - 1];

        double jumlah;
        if (l.satuan == "kg") {
            jumlah = bacaDesimal("Berat (kg)       : ", l.minJumlah, l.maksJumlah);
        } else {
            jumlah = bacaInteger("Jumlah (pcs)     : ",
                                 (int)l.minJumlah, (int)l.maksJumlah);
        }

        ItemPesanan baru;
        baru.idxLayanan = pilih - 1;
        baru.jumlah     = jumlah;
        baru.subtotal   = (int)(jumlah * l.harga + 0.5);
        t.item[t.banyakItem] = baru;
        t.banyakItem++;
        t.total += baru.subtotal;

        cout << "  [+] " << l.nama << " ditambahkan, subtotal "
             << formatRupiah(baru.subtotal) << endl;

        if (t.banyakItem >= MAKS_ITEM) {
            cout << "  [!] Batas " << MAKS_ITEM << " layanan per nota tercapai.\n";
            lagi = false;
        } else {
            lagi = bacaYaTidak("Tambah layanan lain? (y/n) : ");
        }
    }

    // Hitung diskon dan total bayar
    t.diskonPersen = hitungDiskon(t.total);
    t.nilaiDiskon  = t.total * t.diskonPersen / 100;
    t.totalBayar   = t.total - t.nilaiDiskon;

    cout << "\nTotal           : " << formatRupiah(t.total) << endl;
    cout << "Diskon          : " << t.diskonPersen << "% ("
         << formatRupiah(t.nilaiDiskon) << ")" << endl;
    cout << "Total bayar     : " << formatRupiah(t.totalBayar) << endl;

    // Uang bayar tidak boleh kurang dari total bayar
    t.bayar     = bacaInteger("Uang dibayar    : Rp ", t.totalBayar, 10000000);
    t.kembalian = t.bayar - t.totalBayar;
    t.status    = 0;

    cetakNota(t);

    jumlahTransaksi++;
    nomorNotaBerikut++;
}

// ==========================================================================
//  BAGIAN 3 : FITUR TAMBAHAN (PENCARIAN, STATUS, REKAP)
// ==========================================================================

// Pencarian linear berdasarkan nomor nota (FUNGSI DENGAN NILAI BALIK)
// Mengembalikan indeks array, atau -1 jika tidak ditemukan
int cariIndexNota(int no) {
    for (int i = 0; i < jumlahTransaksi; i++) {
        if (riwayat[i].noNota == no) return i;
    }
    return -1;
}

void cariPesanan() {
    if (jumlahTransaksi == 0) {
        cout << "  [!] Belum ada transaksi.\n";
        return;
    }
    int no  = bacaInteger("Masukkan nomor nota : ", 1, 99999);
    int idx = cariIndexNota(no);
    if (idx == -1) cout << "  [!] Nota " << no << " tidak ditemukan.\n";
    else           cetakNota(riwayat[idx]);
}

void ubahStatus() {
    if (jumlahTransaksi == 0) {
        cout << "  [!] Belum ada transaksi.\n";
        return;
    }
    int no  = bacaInteger("Masukkan nomor nota : ", 1, 99999);
    int idx = cariIndexNota(no);
    if (idx == -1) {
        cout << "  [!] Nota " << no << " tidak ditemukan.\n";
        return;
    }
    cout << "Status saat ini : " << NAMA_STATUS[riwayat[idx].status] << endl;
    for (int i = 0; i < 4; i++)
        cout << "  " << (i + 1) << ". " << NAMA_STATUS[i] << endl;

    int baru = bacaInteger("Status baru (1-4) : ", 1, 4) - 1;
    if (baru < riwayat[idx].status) {
        cout << "  [!] Status tidak boleh mundur.\n";
        return;
    }
    riwayat[idx].status = baru;
    cout << "  [+] Status nota " << no << " diperbarui menjadi "
         << NAMA_STATUS[baru] << ".\n";
}

// Menghitung rekap memakai POINTER sebagai parameter keluaran
void hitungRekap(int *pendapatan, int *totalDiskon, int *belumDiambil) {
    *pendapatan   = 0;
    *totalDiskon  = 0;
    *belumDiambil = 0;
    for (int i = 0; i < jumlahTransaksi; i++) {
        *pendapatan  += riwayat[i].totalBayar;
        *totalDiskon += riwayat[i].nilaiDiskon;
        if (riwayat[i].status != 3) (*belumDiambil)++;
    }
}

void tampilkanRekap() {
    if (jumlahTransaksi == 0) {
        cout << "  [!] Belum ada transaksi untuk direkap.\n";
        return;
    }
    cout << endl;
    garis();
    cout << "                 REKAP TRANSAKSI\n";
    garis();
    cout << left << setw(8) << "Nota" << setw(18) << "Pelanggan"
         << setw(14) << "Total Bayar" << "Status" << endl;
    garis('-');
    for (int i = 0; i < jumlahTransaksi; i++) {
        cout << left << setw(8) << riwayat[i].noNota
             << setw(18) << riwayat[i].namaPelanggan.substr(0, 16)
             << setw(14) << formatRupiah(riwayat[i].totalBayar)
             << NAMA_STATUS[riwayat[i].status] << endl;
    }
    garis('-');

    int pendapatan, totalDiskon, belumDiambil;
    hitungRekap(&pendapatan, &totalDiskon, &belumDiambil);

    cout << "Jumlah transaksi   : " << jumlahTransaksi << endl;
    cout << "Total pendapatan   : " << formatRupiah(pendapatan) << endl;
    cout << "Total diskon       : " << formatRupiah(totalDiskon) << endl;
    cout << "Belum diambil      : " << belumDiambil << " nota" << endl;
    garis();
}

// ==========================================================================
//  BAGIAN 4 : PROGRAM UTAMA (MENU BERULANG)
// ==========================================================================
int main() {
    int menu;
    do {
        cout << "\n=========== LAUNDRY BERSIH JAYA ===========\n";
        cout << " 1. Lihat daftar layanan\n";
        cout << " 2. Buat pesanan baru\n";
        cout << " 3. Cari pesanan (nomor nota)\n";
        cout << " 4. Ubah status pesanan\n";
        cout << " 5. Rekap transaksi\n";
        cout << " 0. Keluar\n";
        cout << "============================================\n";
        menu = bacaInteger("Pilih menu : ", 0, 5);

        switch (menu) {
            case 1: tampilkanLayanan(); break;
            case 2: buatPesanan();      break;
            case 3: cariPesanan();      break;
            case 4: ubahStatus();       break;
            case 5: tampilkanRekap();   break;
            case 0: cout << "Terima kasih. Program selesai.\n"; break;
            default: cout << "  [!] Menu tidak valid.\n";
        }
    } while (menu != 0);

    return 0;
}