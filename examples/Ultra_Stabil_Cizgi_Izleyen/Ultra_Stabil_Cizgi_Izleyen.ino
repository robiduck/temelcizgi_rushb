// ====================================================================
// TEMELCIZGI_RUSHB - ULTRA-STABIL CIZGI IZLEYEN KODU
// Ozellikler:
// 1. Dinamik Zemin Algilama (Siyah <-> Beyaz Zemin, non-blocking bip)
// 2. Adaptif PID (Duzluk ve viraj icin otomatik katsayi + hiz gecisi)
// 3. 90 Derece Keskin Viraj Kilidi ve Karsi Frenli Tank Donusu
// 4. Cizgi Kaybi Hafizasi ve 200 ms Guvenli Durma (Failsafe)
// 5. DIP Switch ile Bitis Cizgisi Durma Secenegi (Bit 0 ON = Kavsak modu)
// ====================================================================

#include <temelcizgi_rushb.h>

RushB robot;

// --- ESIK AYARLARI ---
const int ZEMIN_TABAN = 350;
const int THRESHOLD   = 500;

// --- ADAPTIF PID VE HIZ AYARLARI ---
float Kp_duz   = 0.045;
float Kd_duz   = 0.45;
float Kp_viraj = 0.11;
float Kd_viraj = 1.80;

int HATA_DUZ_LIMIT   = 500;
int HATA_VIRAJ_LIMIT = 2500;

int hiz_duz    = 135;
int hiz_viraj  = 85;
int HIZ_DOKSAN = 150;

// --- DURUM DEGISKENLERI ---
int sonHata = 0;
unsigned long cizgiKaybolmaZamani = 0;
bool cizgiKayip = false;
bool bitisteDur = true;

void setup() {
  robot.begin();

  // DIP Switch okuma:
  // Bit 0 (D11) ON ise bitis/kavsak durdurma kapatilir
  // Bit 1 (D12) ON ise yuksek hiz profili acilir
  uint8_t mod = robot.taktikOku();
  if (mod & 1) {
    bitisteDur = false;
  }
  if (mod & 2) {
    hiz_duz   = 160;
    hiz_viraj = 100;
  }

  // Baslangic uyarisi
  robot.bip(150);
  delay(100);
  robot.bip(150);
  delay(800);
}

void loop() {
  // 1. Dinamik ters zemin algilama (non-blocking buzzer ile)
  robot.zeminGuncelle(THRESHOLD, true);

  // 2. Tum sensorleri oku
  int degerler[8];
  robot.tumSensorleriOku(degerler);

  // 3. 90 Derece keskin viraj kontrolu
  bool solDoksan = (degerler[0] > THRESHOLD && degerler[1] > THRESHOLD && degerler[2] > THRESHOLD &&
                    degerler[6] < THRESHOLD && degerler[7] < THRESHOLD);
  bool sagDoksan = (degerler[7] > THRESHOLD && degerler[6] > THRESHOLD && degerler[5] > THRESHOLD &&
                    degerler[0] < THRESHOLD && degerler[1] < THRESHOLD);

  if (solDoksan) {
    robot.doksanDereceDon(-1, HIZ_DOKSAN, THRESHOLD);
    sonHata = 0;
    return;
  } else if (sagDoksan) {
    robot.doksanDereceDon(1, HIZ_DOKSAN, THRESHOLD);
    sonHata = 0;
    return;
  }

  // 4. Hata, aktif sensor sayisi ve cizgi varlik hesabi (tek ADC okumasi)
  int aktifSensorSayisi = 0;
  bool cizgiVar = false;
  int hata = robot.cizgiHataHesapla(degerler, ZEMIN_TABAN, THRESHOLD, &aktifSensorSayisi, &cizgiVar);

  // 5. Bitis cizgisi korumasi
  if (bitisteDur && aktifSensorSayisi >= 7) {
    robot.dur();
    return;
  }

  // 6. Cizgi kaybolma / hafiza kurtarma (Failsafe)
  if (!cizgiVar) {
    if (!cizgiKayip) {
      cizgiKaybolmaZamani = millis();
      cizgiKayip = true;
    }

    if (millis() - cizgiKaybolmaZamani > 200) {
      robot.dur();
    } else {
      if (sonHata > 0) robot.setMotor(HIZ_DOKSAN, -HIZ_DOKSAN);
      else             robot.setMotor(-HIZ_DOKSAN, HIZ_DOKSAN);
    }
    return;
  }

  cizgiKayip = false;

  // 7. Adaptif PID hesaplamasi
  int absHata = abs(hata);
  float Kp, Kd;
  int hiz;

  if (absHata < HATA_DUZ_LIMIT) {
    Kp = Kp_duz;
    Kd = Kd_duz;
    hiz = hiz_duz;
  } else if (absHata > HATA_VIRAJ_LIMIT) {
    Kp = Kp_viraj;
    Kd = Kd_viraj;
    hiz = hiz_viraj;
  } else {
    float oran = (float)(absHata - HATA_DUZ_LIMIT) / (HATA_VIRAJ_LIMIT - HATA_DUZ_LIMIT);
    Kp = Kp_duz + oran * (Kp_viraj - Kp_duz);
    Kd = Kd_duz + oran * (Kd_viraj - Kd_duz);
    hiz = hiz_duz - (int)(oran * (hiz_duz - hiz_viraj));
  }

  int motorFarki = (int)((hata * Kp) + ((hata - sonHata) * Kd));
  sonHata = hata;

  int solMotorHizi = constrain(hiz + motorFarki, -255, 255);
  int sagMotorHizi = constrain(hiz - motorFarki, -255, 255);

  robot.setMotor(solMotorHizi, sagMotorHizi);
}
