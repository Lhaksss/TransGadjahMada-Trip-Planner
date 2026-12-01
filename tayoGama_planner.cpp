#include <iostream>
#include <string>
#include <limits>
using namespace std;

const int jumlahPutaran = 23;
const int jumlahJalur = 3;
const int jumlahHalteGlobal = 15;
const int maxHaltePerJalur = 8;
const int maxRekomendasi = 1000;

// Putaran libur Jumat (indeks 13 & 14)
const int putaranOffJumat1 = 13;
const int putaranOffJumat2 = 14;

// Durasi 1 putaran penuh (menit)
const int durasiSatuPutaran = 20;

// Jadwal berangkat GSP (menit sejak 00:00)
const int waktuGSP[jumlahPutaran] = {
    390, 410, 430, 450, 470, // P1-5
    510, 530, 550, 570,      // P6-9
    610, 630, 650, 670, 690, // P10-14
    760, 780, 800, 820, 840, // P15-19
    880, 900, 920, 940       // P20-23
};

// Daftar nama halte
const string namaHalte[jumlahHalteGlobal] = {
    "GSP",
    "Perpus",
    "F Kehutanan",
    "F Pertanian",
    "F Peternakan",
    "Pujale",
    "F Ekonomi B",
    "UC",
    "Medika",
    "Teknik",
    "F. Biologi",
    "F. MIPA",
    "Fasroh",
    "TILC",
    "Kemuning"
};

struct TitikJalur {
    int idHalte;
    int offsetMenit;
};

struct Jalur {
    int nomorJalur;
    int jumlahHalte;
    TitikJalur rute[maxHaltePerJalur];
};

// Data jalur & perbedaan menit tiap halte dari GSP
const Jalur daftarJalur[jumlahJalur] = {
    {1, 8, {{0, 0}, {1, 2}, {2, 4}, {3, 6}, {4, 11}, {5, 14}, {6, 16}, {7, 18}}},
    {2, 5, {{0, 0}, {8, 3}, {9, 8}, {10, 12}, {11, 16}}},
    {3, 5, {{0, 0}, {8, 3}, {12, 6}, {13, 11}, {14, 16}}}
};

struct Rekomendasi {
    bool perluTransit;
    bool lewatGSP;
    int jalurAwal;
    int putaranAwal;
    int jalurLanjut;
    int putaranLanjut;
    int waktuBerangkat;
    int waktuTibaGSP;
    int waktuBerangkatGSP;
    int waktuTiba;
};

void cetakJam(int totalMenit) {
    int jam = totalMenit / 60;
    int menit = totalMenit % 60;
    if (jam < 10) cout << "0";
    	cout << jam << ":";
    if (menit < 10) cout << "0";
    	cout << menit;
}

bool bacaInteger(int &nilai, bool bersihkanBaris = true) {
    cin >> nilai;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return false;
    }
    if (bersihkanBaris) {
        int sisa = cin.get();
        while (sisa == ' ' || sisa == '\t') sisa = cin.get();
        if (sisa != '\n' && !cin.eof()) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return false;
        }
    }
    return true;
}

bool putaranOff(int indeksPutaran, bool hariJumat) {
    return hariJumat &&
           (indeksPutaran == putaranOffJumat1 ||
            indeksPutaran == putaranOffJumat2);
}

// Cari indeks halte di jalur (-1 jika tidak ada)
int cariPosisiDiJalur(int idxJalur, int idHalte) {
    for (int i = 0; i < daftarJalur[idxJalur].jumlahHalte; i++) {
        if (daftarJalur[idxJalur].rute[i].idHalte == idHalte) {
            return i;
        }
    }
    return -1;
}

void tampilkanDaftarHalte() {
    cout << "\n--- DAFTAR HALTE TRANS GADJAH MADA ---" << endl;
    for (int i = 0; i < jumlahHalteGlobal; i++) {
        cout << i + 1 << ". " << namaHalte[i];
        if (i == 0) cout << " (Jalur 1, 2, 3 - Titik Transit)";
        else if (i <= 7) cout << " (Jalur 1)";
        else if (i == 8) cout << " (Jalur 2, 3)";
        else if (i <= 11) cout << " (Jalur 2)";
        else cout << " (Jalur 3)";
        cout << endl;
    }
}

// Urutkan: tiba tercepat, lalu berangkat terakhir
void urutkanRekomendasi(Rekomendasi hasil[], int jumlah) {
    for (int i = 0; i < jumlah - 1; i++) {
        for (int j = 0; j < jumlah - i - 1; j++) {
            bool tukar = false;
            if (hasil[j].waktuTiba > hasil[j + 1].waktuTiba) {
                tukar = true;
            } else if (hasil[j].waktuTiba == hasil[j + 1].waktuTiba &&
                       hasil[j].waktuBerangkat < hasil[j + 1].waktuBerangkat) {
                tukar = true;
            }
            if (tukar) {
                Rekomendasi temp = hasil[j];
                hasil[j] = hasil[j + 1];
                hasil[j + 1] = temp;
            }
        }
    }
}

int cariRekomendasiBus(
    int idAsal,
    int idTujuan,
    int menitSekarang,
    int menitBatas,
    bool hariJumat,
    int opsiIstirahat, // 1: lewati jeda, 2: tampilkan
    Rekomendasi hasil[]
) {
    int jumlahHasil = 0;

    // Cek pasangan jalur
   for (int j1 = 0; j1 < jumlahJalur; j1++) {
        int posAsal = cariPosisiDiJalur(j1, idAsal);
        if (posAsal == -1) continue;
 
        for (int j2 = 0; j2 < jumlahJalur; j2++) {
            int posTujuan = cariPosisiDiJalur(j2, idTujuan);
            if (posTujuan == -1) continue;

            // Kasus A: Langsung 1 putaran (tanpa lewat GSP)
            if (j1 == j2 && (posTujuan > posAsal || idTujuan == 0)) {
                for (int p = 0; p < jumlahPutaran; p++) {
                    if (putaranOff(p, hariJumat)) continue;

                    int waktuBerangkat = waktuGSP[p] + daftarJalur[j1].rute[posAsal].offsetMenit;
                    if (waktuBerangkat < menitSekarang) continue;

                    int waktuTiba;
                    if (idTujuan == 0){
                        waktuTiba = waktuGSP[p]+ durasiSatuPutaran;
                    } else{
                        waktuTiba = waktuGSP[p] + daftarJalur[j1].rute[posTujuan].offsetMenit;
                    }
                    if (waktuTiba <= menitBatas && jumlahHasil < maxRekomendasi) {
                        hasil[jumlahHasil] = { //Sesuai struct Rekomendasi
                            false, // bool perluTransit
                            false, // bool lewatGSP
                            daftarJalur[j1].nomorJalur, //int jalur awal
                            p + 1, // int putaran awal
                            daftarJalur[j1].nomorJalur, // int jalur Lanjut;
                            p + 1, // int putaran lanjut
                            waktuBerangkat, // int waktu berangkat
                            0, // int waktu tiba GSP
                            0, //int waktuBerangkatGSP
                            waktuTiba // int waktuTiba
                        };
                        jumlahHasil++;
                    }
                }
            }
            // Kasus B: Lewat GSP (putar balik / transit)
            else {
                if (idAsal == 0 || idTujuan == 0) continue;
                if (j1 == j2 && posTujuan > posAsal) continue;
                if (idAsal == 8 && (j2 == 1 || j2 == 2) && posTujuan > cariPosisiDiJalur(j2, 8)) continue;

                for (int p1 = 0; p1 < jumlahPutaran; p1++) {
                    if (putaranOff(p1, hariJumat)) continue;

                    int waktuBerangkat = waktuGSP[p1] + daftarJalur[j1].rute[posAsal].offsetMenit;
                    if (waktuBerangkat < menitSekarang) continue;

                    int tibaGSP = waktuGSP[p1] + durasiSatuPutaran;

                    // Cari putaran lanjutan terawal
                    int p2 = -1;
                    for (int kandidat = p1 + 1; kandidat < jumlahPutaran; kandidat++) {
                        if (!putaranOff(kandidat, hariJumat) && waktuGSP[kandidat] >= tibaGSP) {
                            p2 = kandidat;
                            break;
                        }
                    }

                    if (p2 == -1) continue;

                    int berangkatGSP = waktuGSP[p2];
                    int waktuTungguGSP = berangkatGSP - tibaGSP;

                    // Skip jika terjeda istirahat & opsi 1
                    if (waktuTungguGSP > 0 && opsiIstirahat == 1) {
                        continue;
                    }

                    int waktuTiba = berangkatGSP + daftarJalur[j2].rute[posTujuan].offsetMenit;

                    if (waktuTiba <= menitBatas && jumlahHasil < maxRekomendasi) {
                        hasil[jumlahHasil] = {
                            (j1 != j2), // bool perluTransit
                            true, // bool lewatGSP
                            daftarJalur[j1].nomorJalur, //jalurAwal
                            p1 + 1, // putaran awal
                            daftarJalur[j2].nomorJalur, //jalurlanjut
                            p2 + 1, // putaran lanjut
                            waktuBerangkat, 
                            tibaGSP, 
                            berangkatGSP, 
                            waktuTiba
                        };
                        jumlahHasil++;
                    }
                }
            }
        }
    }

    urutkanRekomendasi(hasil, jumlahHasil);
    return jumlahHasil;
}

void tampilkanRekomendasi(int idAsal, int idTujuan, Rekomendasi hasil[], int jumlahHasil) {
    cout << "\n==========================================" << endl;
    cout << "        HASIL REKOMENDASI PLANNER         " << endl;
    cout << "==========================================" << endl;

    if (jumlahHasil == 0) {
        cout << "Tidak ditemukan bus yang memenuhi batas waktu pada jadwal ini." << endl;
        return;
    }

    cout << "Halte Asal   : " << namaHalte[idAsal] << endl;
    cout << "Halte Tujuan : " << namaHalte[idTujuan] << endl;
    cout << "Ditemukan " << jumlahHasil << " pilihan perjalanan:" << endl;

    for (int i = 0; i < jumlahHasil; i++) {
        cout << "\n" << i + 1 << ". ";
        if (!hasil[i].perluTransit) {
            cout << "Jalur " << hasil[i].jalurAwal
                 << " (Putaran ke-" << hasil[i].putaranAwal;
            if (hasil[i].lewatGSP) {
                cout << " -> lanjut Putaran ke-" << hasil[i].putaranLanjut;
            }
            cout << ")";
        } else {
            cout << "[TRANSIT] Jalur " << hasil[i].jalurAwal
                 << " (Putaran " << hasil[i].putaranAwal << ") -> "
                 << "Jalur " << hasil[i].jalurLanjut
                 << " (Putaran " << hasil[i].putaranLanjut << ")";
        }

        if (i == 0) cout << " ";
        cout << endl;

        cout << "   Waktu naik    : ";
        cetakJam(hasil[i].waktuBerangkat);
        cout << " (dari " << namaHalte[idAsal] << ")" << endl;

        if (hasil[i].lewatGSP) {
            int waktuTunggu = hasil[i].waktuBerangkatGSP - hasil[i].waktuTibaGSP;
            cout << "   Transit/GSP   : Tiba ";
            cetakJam(hasil[i].waktuTibaGSP);
            cout << ", Berangkat lagi ";
            cetakJam(hasil[i].waktuBerangkatGSP);

            if (waktuTunggu > 0) {
                cout << " [MENUNGGU ISTIRAHAT " << waktuTunggu << " MENIT DI GSP]";
            } else {
                cout << " [Langsung / Tanpa Tunggu]";
            }
            cout << endl;
        }

        cout << "   Estimasi tiba : ";
        cetakJam(hasil[i].waktuTiba);
        cout << " (di " << namaHalte[idTujuan] << ")" << endl;
    }
}

int main() {
    int pilihanAsal, pilihanTujuan;
    int jamSekarang, menitSekarang;
    int jamBatas, menitBatas;
    int pilihanJumat, opsiIstirahat;

    cout << "=== TRIP PLANNER TRANS GADJAH MADA (JALUR 1, 2, & 3) ===" << endl;
    tampilkanDaftarHalte();

    cout << "\nPilih halte asal (1-" << jumlahHalteGlobal << "): ";
    if (!bacaInteger(pilihanAsal) || pilihanAsal < 1 || pilihanAsal > jumlahHalteGlobal) {
        cout << "Pilihan halte asal tidak valid!" << endl;
        return 0;
    }

    cout << "Pilih halte tujuan (1-" << jumlahHalteGlobal << "): ";
    if (!bacaInteger(pilihanTujuan) || pilihanTujuan < 1 || pilihanTujuan > jumlahHalteGlobal) {
        cout << "Pilihan halte tujuan tidak valid!" << endl;
        return 0;
    }

    if (pilihanAsal == pilihanTujuan) {
        cout << "Halte asal dan tujuan tidak boleh sama!" << endl;
        return 0;
    }

    cout << "\nApakah hari ini Jumat? (1 = Ya, 0 = Bukan): ";
    if (!bacaInteger(pilihanJumat) || (pilihanJumat != 0 && pilihanJumat != 1)) {
        cout << "Masukkan 1 (Ya) atau 0 (Bukan)!" << endl;
        return 0;
    }
    bool hariJumat = (pilihanJumat == 1);

    cout << "Masukkan waktu sekarang (jam menit, contoh: 7 30): ";
    if (!bacaInteger(jamSekarang, false) || !bacaInteger(menitSekarang)) {
        cout << "Input waktu harus berupa angka!" << endl;
        return 0;
    }

    cout << "Masukkan batas waktu tiba (jam menit, contoh: 9 00): ";
    if (!bacaInteger(jamBatas, false) || !bacaInteger(menitBatas)) {
        cout << "Input waktu harus berupa angka!" << endl;
        return 0;
    }

    if (jamSekarang < 0 || jamSekarang > 23 || menitSekarang < 0 || menitSekarang > 59 ||
        jamBatas < 0 || jamBatas > 23 || menitBatas < 0 || menitBatas > 59) {
        cout << "Format jam/menit tidak valid!" << endl;
        return 0;
    }

    int totalMenitSekarang = jamSekarang * 60 + menitSekarang;
    int totalMenitBatas = jamBatas * 60 + menitBatas;

    if (totalMenitBatas <= totalMenitSekarang) {
        cout << "Batas waktu tiba harus setelah waktu sekarang!" << endl;
        return 0;
    }

    cout << "\nUntuk rute transit/putar balik di GSP yang bertepatan dengan jam istirahat:" << endl;
    cout << "1. Lewati putaran yang terjeda istirahat (hanya tampilkan yang langsung jalan)" << endl;
    cout << "2. Tetap tampilkan beserta durasi tunggu istirahat di GSP" << endl;
    cout << "Pilihan (1/2): ";
    if (!bacaInteger(opsiIstirahat) || (opsiIstirahat != 1 && opsiIstirahat != 2)) {
        cout << "Pilihan tidak valid!" << endl;
        return 0;
    }

    Rekomendasi hasil[maxRekomendasi];
    int jumlahHasil = cariRekomendasiBus(
        pilihanAsal - 1,
        pilihanTujuan - 1,
        totalMenitSekarang,
        totalMenitBatas,
        hariJumat,
        opsiIstirahat,
        hasil
    );

    tampilkanRekomendasi(pilihanAsal - 1, pilihanTujuan - 1, hasil, jumlahHasil);

    return 0;
}
