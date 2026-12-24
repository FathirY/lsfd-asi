// lsfd_rp.asi - GTA SA 1.0 US + SA-MP (32-bit). Buka/tutup: /lsfd atau tombol INSERT
#include <windows.h>
#include <d3d9.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include "MinHook.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

enum Kind { H, N, R, V };
struct Item { Kind k; const char* t; };
struct Page { const char* title; const Item* items; int n; };

static const Item P0[] = {
  {H, "Petunjuk Umum & Keybinding"},
  {N, "Gunakan 'show me' jika sendiri di unit, 'show us' jika berdua atau lebih. Akhiri kalimat dengan tanda titik (.)."},
  {N, "/r = Radio Utama (1 arah) | /ar = Alternatif Radio (2 arah) | Symbol (=) Callsign | Symbol (_) Location"},
  {H, "Basic Radio"},
  {N, "Merespon medical call:"},
  {R, "/r Metro, E-201, show me/us responding medical call."},
  {N, "Melaporkan tiba di lokasi:"},
  {R, "/r Metro, RA-201, show me/us on scene at [Lokasi]."},
  {N, "Melaporkan mengantar korban ke rumah sakit:"},
  {R, "/r Metro, RA-201, show me/us heading to nearest hospital for transporting injured person."},
  {N, "Melaporkan kembali ke station:"},
  {R, "/r Metro, RA-201, show me/us canceling and heading back to FS."},
  {N, "Merequest additional unit:"},
  {R, "/r Metro, E-201, send me/us for [Unit] on location [Lokasi]."},
  {N, "Merespon request additional unit:"},
  {R, "/r Metro, RA-201, show me/us heading to [Lokasi] for assisting [Unit]."},
  {N, "Merespon fire structure:"},
  {R, "/r Metro, E-201, show me/us responding Fire Structure and requesting additional unit to TAC-[Freq]."},
  {N, "Merespon Department Request (setelah /d):"},
  {R, "/r Metro, RA-201, show me/us heading to [Lokasi], Department Call."},
  {H, "Advanced Radio - Detainee Suspect (Suspect PD Clear)"},
  {N, "Step 1 (Radio Internal):"},
  {R, "/r Metro, RA-201, shows reporting suspect is clear and requesting detainee unit."},
  {N, "Step 2 (Department Radio):"},
  {R, "/d Fire Metro to Police Dispatch."},
  {R, "/d Our unit notify about your suspect is clear at CGH/FMC, requesting unit for booking."},
  {H, "Advanced Radio - Pasien Bawa Barang Ilegal (Bukan Suspect PD)"},
  {N, "Step 1 (Radio Internal):"},
  {R, "/r Metro, RA-201, send me police unit to CGH. We have one injured person found in possession of a firearm."},
  {N, "Step 2 (Department Radio):"},
  {R, "/d Fire Metro to Police Dispatch."},
  {R, "/d Requesting unit to CGH. Our unit encountered an injured person carrying a firearm."},
  {H, "Responding Department Call (LSPD -> LSFD)"},
  {V, "LSPD: Police Dispatch to Fire Metro"},
  {R, "/d Fire Metro for Police Dispatch, go for."},
  {V, "LSPD: Our unit notify about GSW person on Los Flores, please sending Rescue immedietly."},
  {R, "/d Fire Metro, copy, our unit has been notified about your request, please standby for ETA 5 Minutes."},
  {H, "Abbreviation & Terminology Singkat"},
  {N, "ADW: Assault Deadly Weapon | ALS/BLS: Advanced/Basic Life Support | ASGH/CGH/FMC: Rumah Sakit | DOA: Dead On Arrival | GSW: Gun Shot Wound | MVA/TC: Kecelakaan Lalu Lintas | Sitrep: Situation Report"},
  {N, "I: Medical Call | II: Structure Fire | III: Rubbish Fire | IV: Outside Fire | V: Traffic Collision / MVA"},
};
static const Item P1[] = {
  {H, "1. Initial Prosedural (X-ABCDE)"},
  {N, "ATURAN UTAMA: Jika ada PENDARAHAN/LUKA TERBUKA -> Tangani pendarahan dulu (X-ABCDE). Jika TIDAK ADA pendarahan -> Cek ABC dulu baru luka."},
  {R, "/me memakai nitrile gloves pada kedua tangannya."},
  {R, "/me melakukan inspeksi pada sekujur tubuh korban."},
  {N, "Gunakan /inspect [ID] atau tekan H -> Inspect. Jika patah tulang, tanyakan terbuka/tertutup:"},
  {R, "/do Apakah patah tulang korban terbuka atau tertutup?"},
  {N, "Jika luka bakar, tanyakan tingkatannya (1, 2, atau 3):"},
  {R, "/do Luka bakar korban berada di tingkat berapa? (Tingkat 1, 2, atau 3)"},
  {N, "Jika di /health tidak spesifik:"},
  {R, "/do Luka apa yang dialami oleh korban?"},
  {H, "2. Prosedural Pendarahan (Luka Tembak / Sayat Dalam)"},
  {N, "Luka Tembak Umum:"},
  {R, "/me mengambil trauma dressing dan trauma scissor dari dalam medic bag."},
  {R, "/me menggunting kain yang menutupi pendarahan korban dengan trauma scissor."},
  {R, "/me membalutkan trauma dressing pada pendarahan korban."},
  {N, "Khusus Daerah Groin (Selangkangan/Pinggul):"},
  {R, "/me mengeluarkan combat ready clamp, trauma dressing, dan trauma scissor dari medic bag."},
  {R, "/me merakit combat ready clamp dan memasangkannya pada pinggul korban."},
  {R, "/me menggunting kain yang menutupi pendarahan korban dengan trauma scissor."},
  {R, "/me membalutkan trauma dressing pada pendarahan korban."},
  {H, "3. Pemeriksaan A.B.C (Airway, Breathing, Circulation)"},
  {N, "A - Airway (Saluran Nafas):"},
  {R, "/me mengambil flashlight dari dalam medic bag."},
  {R, "/me memangku kepala korban di paha, membuka mulutnya sedikit dan menyenterinya."},
  {R, "/do Apakah ada benda atau cairan yang menghalangi tenggorokan korban? Jika ada, berupa apa?"},
  {V, "Jawaban Korban: Tidak. (Jika ada cairan/benda, lanjut ke step Abnormal Airway di bawah)"},
  {N, "B & C - Breathing & Circulation (Oxymeter):"},
  {R, "/me mengeluarkan Oxymeter dari dalam medic bag dan memasangkannya pada jari tangan kanan korban."},
  {R, "/me melihat instrumen layar Oxymeter korban."},
  {R, "/do Berapakah saturasi oksigen korban? (95-100% Normal)"},
  {V, "Jawaban Korban: 95%"},
  {R, "/do Berapakah denyut jantung korban? (60-100 BPM Normal)"},
  {V, "Jawaban Korban: 60 BPM"},
  {H, "4. Abnormal Airway (Jika Tenggorokan Tersumbat)"},
  {N, "Jika Benda Cair (Manual Suction):"},
  {R, "/me mengambil manual suction, memasukkan ujungnya ke dalam mulut korban."},
  {R, "/me memompa tuasnya untuk menyedot cairan di mulut korban."},
  {R, "/do Apakah jalan napas korban sudah bersih dari cairan sekarang?"},
  {N, "Jika Benda Padat (Tweezer):"},
  {R, "/me mengambil tweezer dari medic bag dan memasukkannya ke tenggorokan korban."},
  {R, "/me mengangkat tweezer dari tenggorokan korban agar benda padat keluar."},
  {R, "/do Apakah jalan napas korban sudah bersih sekarang?"},
  {H, "5. Cardiac Arrest / Abnormal Breathing & Circulation"},
  {N, "SpO2 85-95% -> Langsung pasang SFM (10 LPM). SpO2 < 85% atau BPM < 60 (belum 0) -> BVM dulu (15 LPM):"},
  {R, "/me mengambil BVM dari dalam medic bag, menyambungkannya ke tabung oksigen dan memutar katup ke 15 LPM."},
  {R, "/me memasangkan BVM pada mulut dan hidung pasien lalu meremas kantung BVM."},
  {R, "/do Berapakah denyut jantung pasien setelah diberi BVM? (60-100 BPM Normal)"},
  {V, "Jawaban Korban: 60 BPM"},
  {R, "/do Berapakah saturasi oksigen pasien setelah diberi BVM? (95-100% Normal)"},
  {V, "Jawaban Korban: 85% (Jika sudah > 85%, lanjut ganti ke SFM di bawah)"},
  {R, "/me menarik selang SFM, memasangkannya pada tabung oksigen dan memutar katup ke 10 LPM."},
  {R, "/me melepas BVM kemudian menggantinya dengan SFM pada wajah korban."},
  {N, "Jika Denyut Jantung 0 BPM (Wajib CPR + BVM + AED, dilakukan > 1 FF, tidak memenuhi syarat PK):"},
  {R, "/me meletakkan kedua tangannya di atas dada korban, memberikan penekanan CPR sebanyak 30 kali per menit."},
  {R, "/me mengambil BVM dari medic bag, memasangkannya di mulut korban dan meremas kantung udara dua kali."},
  {R, "/me mengeluarkan AED dari medic bag, membuka pakaian dada korban dan menempelkan kedua pad AED."},
  {R, "/do AED mulai menganalisis irama jantung korban."},
  {R, "/s Clear!"},
  {R, "/me menekan tombol shock pada AED untuk memberikan kejutan listrik."},
  {R, "/do Berapa denyut nadi dan saturasi oksigen korban setelah CPR, BVM, dan AED? (60-100 BPM / 95-100%)"},
  {V, "Jawaban Korban: 60 BPM / 95% (Lanjut pasang SFM 10 LPM seperti di atas)"},
  {H, "6. Penanganan Patah Tulang, Luka Bakar, Sayat & Memar"},
  {N, "Patah Tulang Terbuka (Pasang Tourniquet dulu sebelum Spalk):"},
  {R, "/me mengambil Tourniquet dari medic bag dan memasangnya di atas letak patah tulang terbuka."},
  {R, "/me memutar tuas tourniquet hingga kencang, lalu menguncinya pada klip."},
  {N, "Patah Tulang Lengan (Tertutup / Setelah Tourniquet):"},
  {R, "/me mengambil spalk kit dan elastic bandage dari kompartemen RA."},
  {R, "/me memposisikan spalk kit di bagian bawah dan atas lengan korban untuk mengunci sendi."},
  {R, "/me membalutkan elastic bandage mengitari spalk dan lengan korban lalu menguncinya dengan pengait."},
  {N, "Patah Tulang Kaki:"},
  {R, "/me mengambil spalk kit dari RA, memposisikannya di bawah dan atas kaki korban untuk mengunci sendi."},
  {N, "Luka Bakar Tingkat 1 & 2:"},
  {R, "/me mengambil sebotol NaCl 0.9% dari medic bag dan mengguyurkannya perlahan ke luka bakar korban."},
  {R, "/me menyeka kulit sekitar luka, memasang tulle dressing, lalu membalutnya dengan perban secara longgar."},
  {N, "Luka Bakar Tingkat 3:"},
  {R, "/me mengambil sebotol NaCl 0.9% dari medic bag dan mengguyurkannya perlahan ke luka bakar korban."},
  {R, "/me memasang tulle dressing dengan balutan steril longgar, lalu menyelimuti korban dengan warmed blanket."},
  {N, "Luka Terbuka / Tersayat:"},
  {R, "/me mengambil steri-tip dari dalam medic bag, lalu memasangnya pada luka sayat korban."},
  {N, "Luka Memar:"},
  {R, "/me mengambil ice cool pad dari medic bag, melapisinya dengan kain dan meletakkannya di luka memar."},
  {H, "7. Prosedural Korban Meninggal (Patient PK at Scene)"},
  {N, "Syarat PK: Head 1 | Torso 5+ | Groin 2 | Kaki 10 (perkaki). Dilakukan jika korban > 2 di scene."},
  {R, "/me melakukan inspeksi pada sekujur tubuh korban."},
  {R, "/do Terlihat luka fatal yang memenuhi syarat kematian pada tubuh korban."},
  {R, "/me menempelkan kedua jari tangan kanannya pada leher korban untuk merasakan pulsasi arteri carotis."},
  {R, "/do Tidak terdapat vital signs (denyut nadi dan pernafasan 0)."},
  {R, "/me mengambil penlight dari dalam medic bag dan mengamati refleks pupil korban."},
  {R, "/do Refleks pupil telah hilang."},
};
static const Item P2[] = {
  {H, "1. C.A.B ALS Prosedural (Urut: Sterilisasi -> Pasang -> Cek)"},
  {N, "Opsi A - Menggunakan Oxymeter:"},
  {R, "/me mengeluarkan Oxymeter bersama alcohol swab dari dalam medic bag."},
  {R, "/me menyobek alcohol swab dan mengusapkannya pada jari tangan kanan korban agar steril."},
  {R, "/me memasangkan Oxymeter pada jari tangan kanan korban dan melihat layarnya."},
  {R, "/do Berapakah denyut jantung korban? (60-100 BPM Normal)"},
  {V, "Jawaban Korban: 60 BPM"},
  {R, "/do Berapakah saturasi oksigen korban? (97-100% Normal)"},
  {V, "Jawaban Korban: 97%"},
  {N, "Opsi B - Menggunakan Elektrokardiogram (ECG):"},
  {R, "/me mengeluarkan mesin ECG bersama alcohol swab dari dalam medic bag."},
  {R, "/me menyobek alcohol swab dan mengusapkannya pada dada korban agar steril."},
  {R, "/me menarik 12 kabel ECG dan memasangkannya pada beberapa titik di dada korban."},
  {R, "/me melihat instrumen grafik pada layar mesin ECG."},
  {R, "/do Berapakah denyut jantung dan saturasi oksigen korban pada layar ECG? (60-100 BPM / 97-100%)"},
  {V, "Jawaban Korban: 60 BPM / 97%"},
  {N, "Pemeriksaan Airway (Flashlight):"},
  {R, "/me mengambil flashlight dari medic bag, memangku kepala korban, dan menyenteri mulutnya."},
  {R, "/do Apakah ada benda atau cairan yang menghalangi tenggorokan korban?"},
  {V, "Jawaban Korban: Tidak."},
  {H, "2. Cardiac Arrest ALS (CPR -> BVM -> AED -> EpiPen/Epinephrine)"},
  {N, "Step 1 - CPR & BVM (Jika detak jantung < 10 BPM):"},
  {R, "/me mengambil BVM dari dalam medic bag, kemudian memasangkannya di mulut dan hidung korban."},
  {R, "/me meletakkan kedua tangannya di atas dada korban, memberikan penekanan CPR sebanyak 30 kali per menit."},
  {R, "/me meremas dua kali kantung udara pada BVM untuk menyalurkan oksigen."},
  {N, "Step 2 - Defibrillator (AED):"},
  {R, "/me mengeluarkan AED dari dalam medic bag dan menyalakan mesinnya."},
  {R, "/me membuka pakaian dada korban dan menempelkan kedua pad AED di dada korban."},
  {R, "/do AED mulai menganalisis irama jantung korban."},
  {R, "/s Clear!"},
  {R, "/me menekan tombol shock pada AED untuk memberikan kejutan listrik."},
  {N, "Step 3A - Penetrasi Cepat via EpiPen (Intramuscular):"},
  {R, "/me mengeluarkan EpiPen bersama alcohol swab dari dalam medic bag."},
  {R, "/me menyobek alcohol swab dan mengusapkannya di lengan korban agar steril."},
  {R, "/me menyuntikkan EpiPen pada lengan korban dengan sudut 90 derajat."},
  {R, "/do EpiPen disuntikkan sebagai perangsang jantung korban."},
  {N, "Step 3B - Penetrasi via Epinephrine Intravena (IV):"},
  {R, "/me mengambil tourniquet, IV needle, dan threeway dari dalam medic bag."},
  {R, "/me memasangkan tourniquet pada lengan korban, meraba tangan korban dan mencari pembuluh vena."},
  {R, "/me menusukkan IV needle pada vena pasien dan merekatkannya dengan medical tape."},
  {R, "/me mencabut safety device, melepas tourniquet, lalu memasangkan threeway pada IV needle."},
  {R, "/me mengambil ampul epinephrine dan syringe, mematahkan kepala ampul dan menyedot cairannya."},
  {R, "/me menginjeksikan cairan epinephrine dari syringe ke dalam katup threeway."},
  {R, "/do Epinephrine masuk ke aliran vena sebagai perangsang jantung."},
  {N, "Step 4 - Re-evaluasi:"},
  {R, "/me melihat kembali instrumen pada layar ECG/Oxymeter."},
  {R, "/do Berapakah denyut jantung korban sekarang? (60-100 BPM Normal)"},
  {V, "Jawaban Korban: 70 BPM (Jika belum normal, ulangi siklus CPR + AED + Epinephrine sekali lagi)"},
  {H, "3. Prosedur Pemasangan Infus (Intravena / IV)"},
  {R, "/me mengambil tourniquet, IV needle, dan threeway dari dalam medic bag."},
  {R, "/me memasangkan tourniquet pada lengan korban lalu meraba pembuluh vena."},
  {R, "/me menusukkan IV needle pada vena pasien dan merekatkannya dengan medical tape."},
  {R, "/me mencabut safety device, melepas tourniquet, dan memasangkan threeway pada IV needle."},
  {R, "/me menyambungkan selang cairan infus (Lactated Ringers / NaCl) ke katup threeway."},
  {H, "4. Prosedur Suntik Intramuscular (Ibuprofen)"},
  {R, "/me mengambil syringe, ampul Ibuprofen, dan alcohol swab dari dalam medic bag."},
  {R, "/me menyobek alcohol swab dan mengusapkannya pada lengan korban agar steril."},
  {R, "/me mematahkan kepala ampul lalu menyedot cairan Ibuprofen menggunakan syringe."},
  {R, "/me menyuntikkan syringe berisi Ibuprofen pada lengan korban dengan sudut 90 derajat."},
};
static const Item P3[] = {
  {H, "1. Tiba di Rumah Sakit"},
  {R, "/me membuka pintu belakang RA, kemudian mengeluarkan [Nama] dari dalam RA."},
  {R, "/do Doctor dan tim trauma membawa korban ke dalam rumah sakit untuk dioperasi."},
  {N, "Gunakan /drag [ID] bawa ke ruang operasi, lalu baringkan korban ke atas kasur operasi."},
  {H, "2. Roleplay Operasi (Luka Tembak, Patah Tulang, Luka Bakar)"},
  {R, "/do Dokter dan tim trauma melakukan anestesi pada [Nama]."},
  {N, "CMD: /surgery [ID] -> Body -> Sleep Injection (Wajib bawa Syringe dari locker FD)."},
  {R, "/do Dokter dan tim trauma membuka luka [Nama] dan memulai tindakan operasi."},
  {N, "CMD: /surgery [ID] -> Klik semua bagian luka -> Fix -> Confirm sampai semua berubah jadi NONE."},
  {N, "Jika ada Bruises / Luka Memar:"},
  {R, "/do Dokter dan tim trauma memberikan perawatan lebih terhadap luka memar [Nama]."},
  {N, "Jika ada Luka Ringan lainnya:"},
  {R, "/do Dokter dan tim trauma memberikan perawatan lebih terhadap luka ringan yang dialami [Nama]."},
  {H, "3. Setelah Operasi - Cek ID Card (Untuk IR)"},
  {R, "/do Tim mencari idcard milik [Nama], dimanakah idcard berada?"},
  {N, "Gunakan /frisk [ID] lalu SS ID Card untuk keperluan Incident Report (IR)."},
  {V, "Jawaban Korban: /do Di saku."},
  {R, "/do Tim trauma mengambil idcard [Nama] untuk diperiksa."},
  {H, "4. Setelah Operasi - Reviving (Jika Selamat)"},
  {R, "/do Operasi berlalu sangat lama, apakah [Nama] selamat?"},
  {R, "/do Selamat."},
  {R, "/do [Nama] telah lama beristirahat, [Nama] dapat bangun dari tempat tidurnya."},
  {N, "PENTING: Jika pasien suspect PD atau bawa barang ilegal, JANGAN revive dulu sebelum LSPD tiba!"},
  {H, "5. Suspect Bawa Dufflebag / Barang Ilegal"},
  {R, "/do Security Team datang dan memeriksa dufflebag pasien."},
  {N, "Jika ada barang ilegal & ada PD on duty -> Radiokan (/r & /d). Jika TIDAK ADA PD on duty -> RP NPC Polisi:"},
  {R, "/do Police unit tiba di rumah sakit."},
  {R, "/do Police unit kemudian membawa [Nama] yang telah tersadar untuk diproses lebih lanjut."},
  {H, "6. Suspect PK di Rumah Sakit & Coroner Procedural"},
  {N, "Syarat PK (Tanpa penjumlahan): Head 1 | Torso 5+ | Groin 2 | Kaki 10 (perkaki)."},
  {R, "/do Tidak selamat ketika operasi selesai."},
  {R, "/do Doctor dan tim trauma mengambil body bag dari ruang ER."},
  {R, "/do Doctor dan tim trauma membungkus jenazah [Nama] dengan body bag."},
  {R, "/do Doctor dan tim trauma membawa tubuh [Nama] menuju unit Coroner Rumah Sakit."},
  {H, "7. Additional RA Unit NPC (Saat Kekurangan Unit Medis)"},
  {R, "/r Metro from [Callsign], send me additional one RA unit at [Lokasi]."},
  {R, "/do Nampak RA unit tambahan telah tiba di lokasi kemudian membawa [Nama] menuju rumah sakit terdekat."},
};
static const Item P4[] = {
  {H, "1. Memindahkan Korban ke Stretcher (Gunakan /fobject, hindari /ado)"},
  {R, "/me menarik stretcher dari dalam RA unit."},
  {R, "/me mengambil spine board dari dalam RA unit."},
  {R, "/me memiringkan sedikit tubuh korban untuk menyisipkan spine board di bawah tubuh korban."},
  {R, "/me memasangkan sabuk pengaman spine board pada tubuh korban."},
  {R, "/me menurunkan stretcher ke posisi rendah sejajar dengan spine board."},
  {R, "Siap ya... satu, dua, tiga, angkat pelan-pelan..."},
  {R, "/me mengangkat spine board lalu memindahkannya ke atas stretcher."},
  {R, "/me memasang sabuk pengaman di dada, pinggang, dan paha korban."},
  {N, "Tambahan jika korban patah tulang kaki:"},
  {R, "/me mengikatkan kaki korban pada stretcher dan memastikan ikatan tidak terlalu kencang."},
  {R, "/me menaikkan ketinggian stretcher kemudian memasukkannya ke dalam RA unit."},
  {H, "2. Engine Operator - Membuka Selang (Hose)"},
  {R, "/me menurunkan Hose dari kompartemen Engine agar selang bermekaran."},
  {R, "/me mengambil Hose dari atas kompartemen Engine and memasangkannya pada kontrol panel."},
  {R, "/me mengambil Nozzle dan memasangkannya pada ujung Hose."},
  {R, "/me mengatur tekanan air pada kontrol panel dan memegang ujung Hose."},
  {R, "/me menekan tuas Nozzle dan mengarahkannya pada api."},
  {H, "3. Engine Operator - Menyambung ke Hydrant"},
  {R, "/me menurunkan selang dari atas unit lalu melemparnya agar selang bermekaran."},
  {R, "/me membawa ujung selang ke arah Hydrant."},
  {R, "/ado SELANG."},
  {R, "/me mengambil Wrench dari dalam Turnout Gear."},
  {R, "/me membuka kunci Hydrant satu persatu dengan menggunakan Wrench."},
  {R, "/me menyambungkan salah satu ujung selang ke Hydrant."},
  {R, "/ado SELANG TERHUBUNG KE HYDRANT."},
  {H, "4. Truck Operator - Mengoperasikan Aerial Ladder"},
  {N, "CMD: /fobject spawn (tangga besar page 6) | /fobject edit | /fobject destroy"},
  {R, "/me membuka kunci aerial ladder."},
  {R, "/me mengendalikan tuas aerial ladder dan mengarahkannya pada posisi yang pas."},
  {R, "/me mengunci kembali kunci aerial ladder."},
};
static const Item P5[] = {
  {H, "1. Persiapan & Perlengkapan (CMD: /uniform)"},
  {R, "/r Metro, [Callsign], show us responding fire structure and requesting unit to TAC-[Freq]."},
  {R, "/me memakai turnout gear."},
  {R, "/me mengambil masker SCBA dan tabung SCBA lalu memakainya."},
  {H, "2. Incident Commander (IC) - Radio & NPC Arson"},
  {N, "Meminta LSPD mengamankan perimeter:"},
  {R, "/r Metro, Incident Command, requesting PD assistance, we have civilians breaching the perimeter."},
  {R, "/d Fire Metro to Police Dispatch."},
  {R, "/d We have an active structure fire at [Lokasi], requesting units for perimeter security."},
  {N, "Memanggil & RP NPC Arson setelah api padam:"},
  {R, "/r Metro, Incident Command, fire mostly knocked down. Request Arson Unit to [Lokasi] for cause and origin."},
  {R, "/do Arson Team tiba di lokasi kebakaran dan segera memulai penyelidikan penyebab dan asal api."},
  {H, "3. Interior Fire Attack - Door Control & TIC"},
  {N, "Door Control (Nozzleman):"},
  {R, "/me meletakkan punggung tangan di ganggang pintu untuk mengecek suhu."},
  {R, "/do Ganggang pintu terasa panas."},
  {R, "/me meletakkan nozzle di lantai mengarah ke celah bawah pintu lalu mengganti mode ke Fog Stream."},
  {R, "/me menekan tuas Nozzle perlahan untuk mendinginkan ruangan."},
  {N, "Membuka Pintu Terkunci (Backupman):"},
  {R, "/me berdiri di sebelah pintu dan mencongkelnya menggunakan Crowbar."},
  {R, "/do Pintu berhasil dibuka."},
  {N, "Mencari Korban dengan Thermal Imaging Camera (TIC):"},
  {R, "/me mengarahkan Thermal Imaging Camera (TIC) ke arah kobaran api."},
  {R, "/do Nampak siluet kecil di layar TIC yang menandakan keberadaan korban."},
  {H, "4. Interior Fire Attack - Membersihkan Halangan"},
  {R, "/me mengarahkan Nozzle ke arah objek yang terbakar untuk memadamkannya."},
  {R, "/me menyalakan Chainsaw kemudian mulai memotong objek besar yang menghalangi jalan."},
  {R, "/do Objek berhasil dipotong."},
  {R, "/me memindahkan potongan objek agar tidak menghalangi jalan."},
  {H, "5. Interior Fire Attack - Cek Nadi & Nafas Korban"},
  {R, "/me meletakkan dua jari tangan pada carotid artery korban kemudian menghitung denyut nadinya."},
  {R, "/do Berapakah denyut nadi korban? (60-100 BPM Normal)"},
  {R, "/me mendekatkan telinga pada mulut korban dan menghitung jumlah pernafasannya."},
  {R, "/do Berapakah jumlah pernafasan korban? (12-20 LPM Normal)"},
  {H, "6. Tactical Ventilation (Truck Company)"},
  {N, "Vertical Ventilation (Melubangi Atap):"},
  {R, "/me membawa Chainsaw dan mulai menaiki atap bangunan dengan hati-hati."},
  {R, "/me menyalakan Chainsaw dan memotong bagian atap untuk membuat lubang ventilasi."},
  {R, "/me mendorong potongan atap keluar dan nampak asap langsung keluar deras dari lubang ventilasi."},
  {N, "Horizontal Ventilation (Memecahkan Jendela Lantai 1):"},
  {R, "/me mengambil alat Halligan dan bergerak menuju jendela samping gedung."},
  {R, "/me mengayunkan Halligan tool dan memecahkan kaca jendela dengan kuat."},
  {R, "/me membersihkan sisa kaca di bingkai jendela dengan hati-hati untuk membuka jalur ventilasi."},
  {N, "Horizontal Ventilation (Lantai 2 via Ground / Aerial Ladder):"},
  {R, "/me menurunkan tangga portabel dari unit dan menyandarkannya tepat di bawah jendela lantai dua."},
  {R, "/me memanjat tangga sambil membawa Halligan, lalu menghancurkan kaca jendela dan membersihkan sisanya."},
};
static const Item P6[] = {
  {N, "Merespon panggilan Motor Vehicle Accident:"},
  {R, "/r Metro, UNIT-, show me/us heading to LOKASI, MVA, requesting TAC-25."},
  {N, "Merespon panggilan Motor Vehicle Accident:"},
  {R, "/r Metro, UNIT-, show me/us responding Motor Vehicle Accident."},
  {H, "Basic Steps:"},
  {R, "/me mengambil Turn Out Gear dan perlengkapan SCBA kemudian memakainya."},
  {R, "/me mengambil Fire Extinguiser berjeniskan Dry Chemical Powder dari dalam kompartemen unit dan membuka kunci nozlenya."},
  {R, "/me menurunkan Hose dari kompartmen Engine agar selang bermekaran."},
  {R, "/me memasangkan Hose pada kontrol panel."},
  {R, "/me mengambil Nozzle dan memasangkannya pada ujung Hose."},
  {R, "/me mengatur tekanan air pada kontrol panel dan memegang ujung Hose."},
  {R, "/me menekan Hose dan mengarahkannya pada api."},
  {R, "/me membereskan semua peralatan ke dalam kompartemen."},
  {R, "/me melepas Turn Out Gear dan perlengkapan SCBA."},
};
static const Item P7[] = {
  {R, "/factionphone"},
  {R, "[LSFD] Found someone who needs help? Call 9-1-1. \"Serving with Courage, Integrity, and Pride\""},
  {R, "[LSFD] Menemukan seseorang yang butuh pertolongan? Call 9-1-1. \"Serving with Courage, Integrity, and Pride\""},
};
static const Item P8[] = {
  {H, "1. Persiapan & Pembagian Tim"},
  {N, "Bagi personel menjadi tim Line Maker dan Firefighter di bawah koordinasi Accident Command (AC). Siapkan turnout gear dan perimeter/roadblock jika lokasi dekat jalan."},
  {R, "/me memakai turnout gear dan perlengkapan keselamatan."},
  {R, "/me memasang perimeter untuk mengamankan area kebakaran."},
  {N, "Unit suplai peralatan: Fast Response (Utility Car atau Yosemite). Peralatan: hoe, chainsaw, dan perlengkapan pendukung."},
  {H, "2. Pemadaman dengan Hose"},
  {N, "Tim Firefighter memadamkan api yang mulai menjalar menggunakan unit E-201/E-681. Untuk RP Android, gunakan Fire Extinguisher sebagai pengganti fitur hose."},
  {R, "/me mengambil gulungan selang dan menguraikannya di tanah."},
  {R, "/me memasangkan salah satu ujung selang pada mesin pompa air dan ujung lainnya pada Nozzle."},
  {R, "/me menyalakan mesin pompa air hingga air menyemprot."},
  {R, "/me mengatur tekanan air ke low, medium, atau high sesuai besarnya api."},
  {R, "/me mengarahkan Nozzle ke titik api."},
  {R, "/me mengambil Fire Extinguisher dari unit dan mengarahkannya ke titik api."},
  {H, "3. Line Maker - Membuat Garis Pembatas"},
  {R, "/me mengambil Hoe dari bagasi unit ENGINE."},
  {R, "/me berjalan menuju area yang akan dibuat garis pembatas."},
  {R, "/me mulai menggali tanah secara horizontal menggunakan Hoe untuk membuat firebreak."},
  {H, "4. Pemadaman dari Udara (Helicopter)"},
  {N, "Ambil air terlebih dahulu dari laut, sungai, atau kolam terdekat sebelum melakukan water drop."},
  {R, "/me mengatur ketinggian unit untuk mengambil air."},
  {R, "/me membuka katup Cloudburst Fire Bucket dan menyemprotkan air tepat ke area api."},
  {H, "5. Pembersihan Area & Pencegahan"},
  {R, "/me berjalan menuju unit ENGINE dan membuka bagasi untuk mengambil Chainsaw."},
  {R, "/me menyalakan Chainsaw dan berjalan menuju pepohonan tua serta ranting kering."},
  {R, "/me mulai memotong ranting kering dan pepohonan tua yang berisiko memicu kebakaran."},
  {R, "/me mengumpulkan ranting dan potongan kayu ke tempat yang telah disediakan."},
  {N, "Lakukan evaluasi area dan langkah pencegahan agar kebakaran hutan tidak terulang."},
};
static const Item P9[] = {
  {H, "1. Persiapan & Koordinasi Tim"},
  {N, "Bentuk tim Rescue dan Paramedic, masing-masing 2-3 personel, dipimpin 1 Incident Commander (IC). Hubungkan seluruh tim melalui /ar."},
  {N, "Gunakan frekuensi 2068 (alternatif 206). Gunakan /ar, bukan /r. Unit: SW dan RA; tersedia di SMB dekat mercusuar atau FS68."},
  {N, "Utamakan keselamatan personel dan kondisi korban."},
  {H, "2. Tiba di Lokasi & Pemeriksaan Korban"},
  {R, "/me mengarahkan unit SW menuju titik terakhir korban terlihat tenggelam."},
  {R, "/me memastikan kondisi korban dari atas kapal."},
  {R, "/do Apakah korban masih tersadar?"},
  {H, "3. Evakuasi Korban Sadar (Ring Buoy)"},
  {R, "/me mengambil Ring Buoy dan menarik gulungan talinya."},
  {R, "/me melemparkan Ring Buoy ke arah korban."},
  {N, "Instruksikan korban untuk memegang Ring Buoy dengan erat."},
  {R, "/me menarik tali secara perlahan hingga korban mendekati kapal."},
  {R, "/me mengangkat tubuh korban dari air dan membaringkannya di lantai kapal."},
  {H, "4. Evakuasi Korban Tidak Sadar"},
  {R, "/me mengambil Life Jacket dari laci deck, memakainya, lalu mengembangkannya."},
  {R, "/me mengambil Ring Buoy dan membawa gulungan talinya."},
  {R, "/me turun ke air secara perlahan lalu berenang menuju korban."},
  {R, "/me mengalungkan Ring Buoy pada tubuh korban dan membawanya menuju kapal."},
  {R, "/me meminta rekan satu tim mengangkat korban ke atas kapal."},
  {H, "5. Penanganan Awal di Atas Kapal"},
  {R, "/me mengambil Immersion Suit dari laci deck lalu memakaikannya pada tubuh korban."},
  {R, "/me menggosok telapak tangan dan kaki korban secara perlahan untuk membantu menghangatkannya."},
  {H, "6. Evakuasi ke Darat & Penanganan Medis"},
  {R, "/me membawa korban menuju daratan tempat tim Paramedic menunggu."},
  {R, "/me menyerahkan korban kepada tim Paramedic untuk pemeriksaan dan penanganan lanjutan."},
  {N, "Lanjutkan pemeriksaan dan penanganan medis menggunakan prosedur CAB pada halaman Basic Life Support atau Advanced Life Support sesuai kondisi korban."},
};
static const Page PAGES[] = {
  {"1. Radio Procedure", P0, (int)(sizeof(P0)/sizeof(Item))},
  {"2. Basic Life Support (BLS)", P1, (int)(sizeof(P1)/sizeof(Item))},
  {"3. Advanced Life Support (ALS)", P2, (int)(sizeof(P2)/sizeof(Item))},
  {"4. Operasi Injured & NPC", P3, (int)(sizeof(P3)/sizeof(Item))},
  {"5. Stretcher & Operator", P4, (int)(sizeof(P4)/sizeof(Item))},
  {"6. Fire Rescue Guide", P5, (int)(sizeof(P5)/sizeof(Item))},
  {"7. Fire Rescue MVA", P6, (int)(sizeof(P6)/sizeof(Item))},
  {"8. Forest Fire", P8, (int)(sizeof(P8)/sizeof(Item))},
  {"9. Drowning Accident", P9, (int)(sizeof(P9)/sizeof(Item))},
  {"10. Faction Advertisement", P7, (int)(sizeof(P7)/sizeof(Item))},
};
static const int NPAGES = sizeof(PAGES)/sizeof(Page);

typedef HRESULT (WINAPI *EndScene_t)(IDirect3DDevice9*);
typedef HRESULT (WINAPI *Reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
static EndScene_t oEndScene;
static Reset_t oReset;
static WNDPROC oWndProc;
static bool isOpen = false, isInit = false;
static int page = 0, copied = -1;

static DWORD shownAt = 0;

static void Log(const char* msg) {
    static char path[MAX_PATH] = {0};
    if (!path[0]) {
        GetModuleFileNameA(NULL, path, MAX_PATH - 16);
        char* slash = strrchr(path, '\\');
        strcpy(slash ? slash + 1 : path, "lsfd_log.txt");
    }
    SYSTEMTIME t;
    GetLocalTime(&t);
    FILE* f = fopen(path, "a");
    if (f) { fprintf(f, "%02d:%02d:%02d %s\n", t.wHour, t.wMinute, t.wSecond, msg); fclose(f); }
}

// tangkap ketikan dari antrean pesan Windows: /lsfd lalu Enter
typedef LRESULT (WINAPI *Dispatch_t)(const MSG*);
static Dispatch_t oDispatchA, oDispatchW;
static int depth = 0;

static DWORD toggledAt = 0;
static void Toggle() {
    if (GetTickCount() - toggledAt < 700) return;   // dua pembaca, jangan dobel
    toggledAt = GetTickCount();
    isOpen = !isOpen;
    Log(isOpen ? "menu dibuka" : "menu ditutup");
}

static void PollKeys() {
    static bool altF = false;
    bool now = (GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState('F') & 0x8000);
    if (now && !altF) { Log("alt+f"); Toggle(); }
    altF = now;

    static char seq[5] = {0};
    static bool was[256] = {false};
    const int list[] = {'L', 'S', 'F', 'D', VK_RETURN};
    for (int k : list) {
        bool down = (GetAsyncKeyState(k) & 0x8000) != 0;
        if (down && !was[k]) {
            if (k == VK_RETURN) {
                if (strcmp(seq, "LSFD") == 0) Toggle();
                memset(seq, 0, sizeof(seq));
            } else {
                memmove(seq, seq + 1, 3);
                seq[3] = (char)k;
            }
        }
        was[k] = down;
    }
}

static void OnMsg(const MSG* m) {
    static char buf[5] = {0}, keys[5] = {0};
    if (m->message == WM_CHAR && m->wParam != '\r') {
        memmove(buf, buf + 1, 3);
        buf[3] = m->wParam < 128 ? (char)m->wParam : '?';
    } else if (m->message == WM_KEYDOWN && m->wParam >= 'A' && m->wParam <= 'Z') {
        memmove(keys, keys + 1, 3);
        keys[3] = (char)m->wParam;
    } else if (m->message == WM_KEYDOWN && m->wParam == VK_RETURN) {
        char line[64];
        snprintf(line, sizeof(line), "enter, huruf: %s, tombol: %s", buf, keys);
        Log(line);
        if (_stricmp(buf, "lsfd") == 0 || _stricmp(keys, "lsfd") == 0) Toggle();
        memset(buf, 0, sizeof(buf));
        memset(keys, 0, sizeof(keys));
    }
}

static LRESULT WINAPI hkDispatchA(const MSG* m) {
    if (depth == 0 && m) OnMsg(m);
    depth++;
    LRESULT r = oDispatchA(m);
    depth--;
    return r;
}
static LRESULT WINAPI hkDispatchW(const MSG* m) {
    if (depth == 0 && m) OnMsg(m);
    depth++;
    LRESULT r = oDispatchW(m);
    depth--;
    return r;
}

// kursor diurus SA-MP sendiri (0.3.DL-R1): kamera dikunci, pointer tidak ditarik ke tengah
typedef void (__attribute__((thiscall)) *SetCursorMode_t)(void*, int, BOOL);
static HWND gameWnd = NULL;

static void UpdateCursor() {
    static bool applied = false, checked = false, ok = false, logged = false;
    BYTE* samp = (BYTE*)GetModuleHandleA("samp.dll");
    if (!samp) return;
    if (!checked) {                     // alamat di bawah hanya untuk 0.3.DL
        IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)samp;
        IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(samp + dos->e_lfanew);
        ok = nt->OptionalHeader.AddressOfEntryPoint == 0xFDB60;
        Log(ok ? "samp 0.3.DL cocok" : "versi samp bukan 0.3.DL, kursor tidak diatur");
        checked = true;
    }
    if (!ok) return;
    BYTE* game = *(BYTE**)(samp + 0x2ACA3C);
    if (!game) return;
    SetCursorMode_t setMode = (SetCursorMode_t)(samp + 0xA0530);
    int mode = *(int*)(game + 0x55);
    if (isOpen) {
        // dipasang ulang kalau chat/dialog SA-MP mengubahnya
        if (!applied || mode != 2) {
            setMode(game, 2, TRUE);
            if (!logged) { Log("mode kursor dipasang"); logged = true; }
        }
        applied = true;
    } else if (applied) {
        setMode(game, 0, TRUE);
        applied = false;
        logged = false;
    }
}

// salib Maltese, lambang pemadam kebakaran
static void Cross(ImDrawList* d, ImVec2 c, float r) {
    const ImU32 gold = IM_COL32(242, 190, 60, 255);
    const float dirs[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    for (int i = 0; i < 4; i++) {
        float x = dirs[i][0], y = dirs[i][1];
        ImVec2 a(c.x + x * r - y * r * 0.6f, c.y + y * r + x * r * 0.6f);
        ImVec2 b(c.x + x * r + y * r * 0.6f, c.y + y * r - x * r * 0.6f);
        ImVec2 n(c.x + x * r * 0.72f, c.y + y * r * 0.72f);
        d->AddTriangleFilled(c, a, n, gold);
        d->AddTriangleFilled(c, n, b, gold);
    }
    d->AddCircleFilled(c, r * 0.34f, IM_COL32(150, 14, 18, 255));
    d->AddCircle(c, r * 0.34f, IM_COL32_WHITE, 0, 1.5f);
}

static const ImVec4 ACCENT(0.86f, 0.08f, 0.10f, 1);

static void SetupStyle() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 14; s.ChildRounding = 10; s.FrameRounding = 8; s.ScrollbarRounding = 8;
    s.WindowBorderSize = 0; s.ChildBorderSize = 0;
    s.WindowPadding = ImVec2(12, 12); s.FramePadding = ImVec2(10, 7); s.ItemSpacing = ImVec2(8, 8);
    s.ScrollbarSize = 10; s.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.09f, 0.04f, 0.04f, 0.97f);
    c[ImGuiCol_ChildBg] = ImVec4(0.14f, 0.06f, 0.06f, 1);
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.55f, 0.10f, 0.14f, 1);
    c[ImGuiCol_Button] = ImVec4(0.62f, 0.08f, 0.09f, 1);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.82f, 0.12f, 0.12f, 1);
    c[ImGuiCol_ButtonActive] = ACCENT;
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(0.55f, 0.10f, 0.10f, 1);
    c[ImGuiCol_Separator] = ImVec4(0.85f, 0.65f, 0.20f, 0.6f);

    // pakai font Windows kalau ada, kalau tidak tetap font bawaan
    const char* font = "C:\\Windows\\Fonts\\segoeui.ttf";
    if (GetFileAttributesA(font) == INVALID_FILE_ATTRIBUTES) font = "C:\\Windows\\Fonts\\arial.ttf";
    if (GetFileAttributesA(font) != INVALID_FILE_ATTRIBUTES) ImGui::GetIO().Fonts->AddFontFromFileTTF(font, 16.0f);
}

// ukuran font dalam persen, disimpan di lsfd_setting.txt
static int fontPct = 100;

static void LoadSetting() {
    FILE* f = fopen("lsfd_setting.txt", "r");
    if (!f) return;
    int v = 0;
    if (fscanf(f, "%d", &v) == 1 && v >= 80 && v <= 140) fontPct = v;
    fclose(f);
}

static void SaveSetting() {
    FILE* f = fopen("lsfd_setting.txt", "w");
    if (f) { fprintf(f, "%d\n", fontPct); fclose(f); }
}

// ikon roda gigi
static void Gear(ImDrawList* d, ImVec2 c, ImU32 col, ImU32 hole) {
    for (int i = 0; i < 8; i++) {
        float a = i * 0.785398f;
        d->AddLine(c, ImVec2(c.x + cosf(a) * 14, c.y + sinf(a) * 14), col, 6);
    }
    d->AddCircleFilled(c, 10, col, 24);
    d->AddCircleFilled(c, 4, hole, 16);
}

static void DrawMenu() {
    ImGuiIO& io = ImGui::GetIO();
    static bool drag = false, moved = false;
    static ImVec2 start, last;
    ImVec2 ds = io.DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(ds.x / 2, ds.y / 2), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(ds.x < 840 ? ds.x - 20 : 820, ds.y < 560 ? ds.y - 20 : 540), ImGuiCond_FirstUseEver);
    ImGui::Begin("LSFD  |  Panduan & Salin RP Cepat", &isOpen, ImGuiWindowFlags_NoCollapse);
    const float k = fontPct / 100.0f;
    static bool setting = false;
    {
        ImDrawList* h = ImGui::GetWindowDrawList();
        ImVec2 p = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x;
        h->AddRectFilled(p, ImVec2(p.x + w, p.y + 54 * k), IM_COL32(150, 14, 18, 255), 10);
        h->AddRectFilled(ImVec2(p.x, p.y + 54 * k + 3), ImVec2(p.x + w, p.y + 54 * k + 7), IM_COL32(242, 190, 60, 255), 2);
        Cross(h, ImVec2(p.x + 30, p.y + 27 * k), 21);
        h->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 1.3f, ImVec2(p.x + 64, p.y + 7 * k), IM_COL32_WHITE, "LOS SANTOS FIRE DEPARTMENT");
        h->AddText(ImVec2(p.x + 64, p.y + 33 * k), IM_COL32(255, 215, 130, 255), "Serving with Courage, Integrity, and Pride");
        // tombol setting di kanan header
        ImVec2 gp(p.x + w - 48, p.y + 27 * k - 20);
        ImGui::SetCursorScreenPos(gp);
        if (ImGui::InvisibleButton("setting", ImVec2(40, 40))) setting = !setting;
        ImU32 back = setting || ImGui::IsItemHovered() ? IM_COL32(95, 8, 12, 255) : IM_COL32(150, 14, 18, 255);
        h->AddRectFilled(gp, ImVec2(gp.x + 40, gp.y + 40), back, 8);
        Gear(h, ImVec2(gp.x + 20, gp.y + 20), IM_COL32(255, 215, 130, 255), back);
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(w, 54 * k + 7));
    }

    // menu samping
    ImGui::BeginChild("samping", ImVec2(210 * k, -(30 * k + 10)), true);
    for (int i = 0; i < NPAGES; i++) {
        ImGui::PushID(i);
        float w = ImGui::GetContentRegionAvail().x;
        ImVec2 ts = ImGui::CalcTextSize(PAGES[i].title, NULL, false, w - 18);
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("hal", ImVec2(w, ts.y + 14))) { page = i; copied = -1; setting = false; }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        bool act = !setting && i == page;
        if (act || ImGui::IsItemHovered())
            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + ts.y + 14), act ? IM_COL32(220, 25, 30, 110) : IM_COL32(255, 255, 255, 18), 8);
        if (act) dl->AddRectFilled(p, ImVec2(p.x + 4, p.y + ts.y + 14), IM_COL32(242, 190, 60, 255), 2);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(p.x + 12, p.y + 7),
                    act ? IM_COL32_WHITE : IM_COL32(170, 178, 192, 255), PAGES[i].title, NULL, w - 18);
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::SameLine();

    if (setting) {
        ImGui::BeginChild("atur", ImVec2(0, -(30 * k + 10)), true);
        ImGui::TextUnformatted("Ukuran font");
        ImGui::Spacing();
        int old = fontPct;
        if (ImGui::Button("-", ImVec2(48 * k, 34 * k)) && fontPct > 80) fontPct -= 10;
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%d%%", fontPct);
        ImGui::SameLine();
        if (ImGui::Button("+", ImVec2(48 * k, 34 * k)) && fontPct < 140) fontPct += 10;
        ImGui::SameLine();
        if (ImGui::Button("Reset", ImVec2(80 * k, 34 * k))) fontPct = 100;
        if (fontPct != old) SaveSetting();
        ImGui::EndChild();
    } else {
        ImGui::PushID(page);                       // tiap halaman punya posisi scroll sendiri
        ImGui::BeginChild(ImGui::GetID("isi"), ImVec2(0, -(30 * k + 10)), true);
        // tahan lalu geser untuk scroll
        if (ImGui::IsMouseClicked(0)) {
            float right = ImGui::GetWindowPos().x + ImGui::GetWindowWidth() - ImGui::GetStyle().ScrollbarSize;
            drag = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && io.MousePos.x < right;
            moved = false;
            start = last = io.MousePos;
        }
        bool wasMoved = moved;
        if (drag) {
            if (ImGui::IsMouseDown(0)) {
                if (fabsf(io.MousePos.y - start.y) > 10 || fabsf(io.MousePos.x - start.x) > 10) moved = true;
                if (moved) { ImGui::SetScrollY(ImGui::GetScrollY() - (io.MousePos.y - last.y)); last = io.MousePos; }
                wasMoved = moved;
            } else drag = false;
        }

        float width = ImGui::GetContentRegionAvail().x;
        const float btn = 76 * k, pad = 10;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < PAGES[page].n; i++) {
            const Item& it = PAGES[page].items[i];
            ImGui::PushID(i);
            if (it.k == H) {
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.97f, 0.76f, 0.28f, 1));
                ImGui::TextWrapped("%s", it.t);
                ImGui::PopStyleColor();
                ImGui::Separator();
            } else if (it.k == R) {                // kartu perintah
                float tw = width - btn - pad * 3;
                float th = ImGui::CalcTextSize(it.t, NULL, false, tw).y;
                float h = (th > 30 * k ? th : 30 * k) + pad * 2;
                ImVec2 p = ImGui::GetCursorScreenPos();
                bool done = copied == i;
                dl->AddRectFilled(p, ImVec2(p.x + width, p.y + h), done ? IM_COL32(34, 90, 62, 255) : IM_COL32(48, 22, 22, 255), 10);
                if (!done) dl->AddRectFilled(p, ImVec2(p.x + 3, p.y + h), IM_COL32(220, 30, 30, 255), 2);
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(p.x + pad, p.y + (h - th) / 2), IM_COL32(235, 238, 245, 255), it.t, NULL, tw);
                ImGui::SetCursorScreenPos(ImVec2(p.x + width - btn - pad, p.y + (h - 30 * k) / 2));
                if (ImGui::Button(done ? "Tersalin" : "Salin", ImVec2(btn, 30 * k)) && !wasMoved) { ImGui::SetClipboardText(it.t); copied = i; }
                ImGui::SetCursorScreenPos(p);
                ImGui::Dummy(ImVec2(width, h));
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, it.k == V ? ImVec4(1, 0.70f, 0.38f, 1) : ImVec4(0.66f, 0.70f, 0.78f, 1));
                ImGui::TextWrapped("%s %s", it.k == V ? "  >" : "-", it.t);
                ImGui::PopStyleColor();
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
        ImGui::PopID();
    }
    if (ImGui::Button("Tutup  (Alt+F atau /lsfd untuk buka lagi)", ImVec2(-1, 30 * k))) isOpen = false;
    ImGui::End();
}

static LRESULT CALLBACK hkWndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (isOpen) {
        ImGui_ImplWin32_WndProcHandler(w, m, wp, lp);
        if (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) return 0;
    }
    return CallWindowProcA(oWndProc, w, m, wp, lp);
}

static HRESULT WINAPI hkEndScene(IDirect3DDevice9* dev) {
    if (!isInit) {
        D3DDEVICE_CREATION_PARAMETERS cp;
        if (FAILED(dev->GetCreationParameters(&cp))) return oEndScene(dev);
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = NULL;
        ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;
        SetupStyle();
        LoadSetting();
        gameWnd = cp.hFocusWindow;
        ImGui_ImplWin32_Init(cp.hFocusWindow);
        ImGui_ImplDX9_Init(dev);
        oWndProc = (WNDPROC)SetWindowLongA(cp.hFocusWindow, GWL_WNDPROC, (LONG)hkWndProc);
        isInit = true;
        shownAt = GetTickCount();
        Log("EndScene jalan, menu siap");
    }
    // hanya gambar ke layar utama, lewati EndScene untuk gambar di luar layar
    IDirect3DSurface9 *target = NULL, *back = NULL;
    dev->GetRenderTarget(0, &target);
    dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back);
    bool toScreen = target == back;
    if (target) target->Release();
    if (back) back->Release();
    if (!toScreen) {
        static bool logged = false;
        if (!logged) { Log("EndScene di luar layar dilewati"); logged = true; }
        return oEndScene(dev);
    }
    PollKeys();
    UpdateCursor();
    static bool prevOpen = false;
    if (isOpen != prevOpen) { Log(isOpen ? "status: terbuka" : "status: tertutup"); prevOpen = isOpen; }
    bool banner = GetTickCount() - shownAt < 20000;
    if (isOpen || banner) {
        ImGui::GetIO().MouseDrawCursor = isOpen;
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::GetIO().FontGlobalScale = isOpen ? fontPct / 100.0f : 1.0f;
        ImGui::NewFrame();
        if (banner) {                      // pojok kiri atas
            const char* txt = "LSFD ASI v16 aktif - tekan Alt+F atau ketik /lsfd";
            ImVec2 ts = ImGui::CalcTextSize(txt);
            ImDrawList* f = ImGui::GetForegroundDrawList();
            f->AddRectFilled(ImVec2(6, 4), ImVec2(ts.x + 22, ts.y + 14), IM_COL32(150, 14, 18, 230), 6);
            f->AddText(ImVec2(14, 9), IM_COL32_WHITE, txt);
        }
        if (isOpen) {
            DrawMenu();
        }
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    }
    return oEndScene(dev);
}

static HRESULT WINAPI hkReset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp) {
    if (isInit) ImGui_ImplDX9_InvalidateDeviceObjects();
    return oReset(dev, pp);
}

static DWORD WINAPI Start(LPVOID) {
    // 0xC97C28 = pointer device D3D9 di gta_sa.exe 1.0 US
    IDirect3DDevice9** pDev = (IDirect3DDevice9**)0xC97C28;
    Log("ASI dimuat");
    while (!GetModuleHandleA("samp.dll") || !*pDev) Sleep(200);
    Log("samp.dll dan device ketemu");
    Sleep(5000);
    void** vt = *(void***)(*pDev);
    if (MH_Initialize() != MH_OK) { Log("MinHook gagal"); return 0; }
    MH_CreateHook(vt[42], (void*)hkEndScene, (void**)&oEndScene);
    MH_CreateHook(vt[16], (void*)hkReset, (void**)&oReset);
    MH_CreateHook((void*)GetProcAddress(GetModuleHandleA("user32.dll"), "DispatchMessageA"),
                  (void*)hkDispatchA, (void**)&oDispatchA);
    MH_CreateHook((void*)GetProcAddress(GetModuleHandleA("user32.dll"), "DispatchMessageW"),
                  (void*)hkDispatchW, (void**)&oDispatchW);
    Log(MH_EnableHook(MH_ALL_HOOKS) == MH_OK ? "hook terpasang" : "hook GAGAL");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        CloseHandle(CreateThread(NULL, 0, Start, NULL, 0, NULL));
    }
    return TRUE;
}
