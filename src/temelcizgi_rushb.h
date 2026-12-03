#ifndef TEMELCIZGI_RUSHB_H
#define TEMELCIZGI_RUSHB_H

#include <Arduino.h>

class RushB {
  public:
    RushB();

    // Tüm donanım pinlerini başlatır ve motorları durdurur
    void begin();

    // Non-blocking işlemler (ör. süreli buzzer) için loop() içinde çağrılır
    void guncelle();

    // Motor kontrolü (-255 ile +255 arası, PID uyumlu — AT8236 sürücü)
    // M2 (D9, D10) = Sol Motor | M1 (D5, D6) = Sağ Motor
    void setMotor(int solHiz, int sagHiz);
    void ileri(uint8_t hiz);
    void geri(uint8_t hiz);
    void solaDon(uint8_t hiz);
    void sagaDon(uint8_t hiz);
    void dur();   // Serbest duruş (IN1=LOW, IN2=LOW)
    void fren();  // Aktif elektronik fren (IN1=HIGH, IN2=HIGH)

    // Aktif Buzzer (D4 - BC847 transistör sürücülü)
    void buzzerAc();
    void buzzerKapat();
    void bip(uint16_t sureMs);         // Bloklayan bip (setup için pratik)
    void bipBaslat(uint16_t sureMs);   // Bloklamayan bip (PID döngüsünü durdurmaz)

    // QTR-8A Çizgi Sensörleri (index 0 = A7 en sol ... index 7 = A0 en sağ)
    int hamSensorOku(uint8_t index);
    int sensorOku(uint8_t index); // Zemin moduna göre normalize (çizgi yüksek)
    void tumSensorleriOku(int degerler[8]);

    // Dinamik ters zemin algılama (Siyah Zemin <-> Beyaz Zemin)
    bool zeminGuncelle(int esik = 500, bool bipCalsin = true);
    bool zeminBeyazMi() const;
    void zeminAyarla(bool beyazZemin);

    // Pürüzsüz ağırlıklı merkez çizgi hatası (-3500 en sol ... 0 orta ... +3500 en sağ)
    int cizgiHata(int zeminTaban = 350, int esik = 500,
                  int* aktifSayisi = nullptr, bool* cizgiVar = nullptr);
    int cizgiHataHesapla(const int degerler[8], int zeminTaban = 350, int esik = 500,
                         int* aktifSayisi = nullptr, bool* cizgiVar = nullptr);

    // 90 derece keskin dönüş (yon: -1 = sola, +1 = sağa)
    void doksanDereceDon(int yon, int donusHizi = 150, int esik = 500);

    // RD50S engel / mesafe sensörü (D2)
    bool engelOku();

    // 2-bit DIP Switch (D11, D12) -> 0..3 arası mod değeri
    uint8_t taktikOku();

    // Nano dahili durum LED'i (D13)
    void ledYak();
    void ledSondur();

    // Donanım pin sabitleri (TemelSeviye2026 şematiğine göre)
    static const uint8_t ENGEL_PIN = 2;  // D2 (J8 RD50S, INT0)
    static const uint8_t SERVO_PIN = 3;  // D3 (J9 SERVO, 220R seri)
    static const uint8_t BUZZER_PIN = 4; // D4 (BZ1 aktif buzzer)
    static const uint8_t EXT1 = 7;       // D7 (J10 EXT)
    static const uint8_t EXT2 = 8;       // D8 (J10 EXT)
    static const uint8_t SENSOR_SAYISI = 8;

  private:
    // Motor pinleri (AT8236)
    const uint8_t _sag_in1 = 5;   // M1IN1 (Sağ ileri)
    const uint8_t _sag_in2 = 6;   // M1IN2 (Sağ geri)
    const uint8_t _sol_in1 = 9;   // M2IN1 (Sol ileri)
    const uint8_t _sol_in2 = 10;  // M2IN2 (Sol geri)

    // DIP Switch (harici 10K pull-up, ON = LOW)
    const uint8_t _dip1 = 11;     // SW2 bit 0
    const uint8_t _dip2 = 12;     // SW2 bit 1

    const uint8_t _led = 13;

    // QTR-8A pinleri: En sol (A7) -> En sağ (A0)
    const uint8_t _sensorPinler[8] = {A7, A6, A5, A4, A3, A2, A1, A0};
    const int _sensorAgirliklari[8] = {-3500, -2500, -1500, -500, 500, 1500, 2500, 3500};

    // Durum değişkenleri
    bool _zeminBeyaz;
    unsigned long _sonZeminKontrol;
    bool _buzzerAktif;
    unsigned long _buzzerBitis;

    void motorSur(uint8_t pinIleri, uint8_t pinGeri, int hiz);
};

// Kütüphane adıyla da nesne tanımlayabilmek için takma ad
typedef RushB temelcizgi_rushb;

#endif
