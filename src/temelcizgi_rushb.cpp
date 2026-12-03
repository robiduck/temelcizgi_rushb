#include "temelcizgi_rushb.h"

RushB::RushB()
  : _zeminBeyaz(false),
    _sonZeminKontrol(0),
    _buzzerAktif(false),
    _buzzerBitis(0) {
}

void RushB::begin() {
  pinMode(_sag_in1, OUTPUT);
  pinMode(_sag_in2, OUTPUT);
  pinMode(_sol_in1, OUTPUT);
  pinMode(_sol_in2, OUTPUT);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(_led, OUTPUT);
  digitalWrite(_led, LOW);

  pinMode(ENGEL_PIN, INPUT);
  pinMode(_dip1, INPUT_PULLUP);
  pinMode(_dip2, INPUT_PULLUP);

  for (uint8_t i = 0; i < SENSOR_SAYISI; i++) {
    pinMode(_sensorPinler[i], INPUT);
  }

  dur();
}

void RushB::guncelle() {
  if (_buzzerAktif && (long)(millis() - _buzzerBitis) >= 0) {
    digitalWrite(BUZZER_PIN, LOW);
    _buzzerAktif = false;
  }
}

// ==========================================
// MOTOR KONTROLÜ (AT8236)
// ==========================================
void RushB::motorSur(uint8_t pinIleri, uint8_t pinGeri, int hiz) {
  if (hiz > 255) hiz = 255;
  if (hiz < -255) hiz = -255;

  if (hiz > 0) {
    analogWrite(pinIleri, hiz);
    digitalWrite(pinGeri, LOW);
  } else if (hiz < 0) {
    digitalWrite(pinIleri, LOW);
    analogWrite(pinGeri, -hiz);
  } else {
    digitalWrite(pinIleri, LOW);
    digitalWrite(pinGeri, LOW);
  }
}

void RushB::setMotor(int solHiz, int sagHiz) {
  motorSur(_sol_in1, _sol_in2, solHiz);
  motorSur(_sag_in1, _sag_in2, sagHiz);
}

void RushB::ileri(uint8_t hiz)   { setMotor(hiz, hiz); }
void RushB::geri(uint8_t hiz)    { setMotor(-hiz, -hiz); }
void RushB::solaDon(uint8_t hiz) { setMotor(-hiz, hiz); }
void RushB::sagaDon(uint8_t hiz) { setMotor(hiz, -hiz); }

void RushB::dur() {
  digitalWrite(_sol_in1, LOW);
  digitalWrite(_sol_in2, LOW);
  digitalWrite(_sag_in1, LOW);
  digitalWrite(_sag_in2, LOW);
}

void RushB::fren() {
  digitalWrite(_sol_in1, HIGH);
  digitalWrite(_sol_in2, HIGH);
  digitalWrite(_sag_in1, HIGH);
  digitalWrite(_sag_in2, HIGH);
}

// ==========================================
// AKTİF BUZZER (D4)
// ==========================================
void RushB::buzzerAc() {
  _buzzerAktif = false;
  digitalWrite(BUZZER_PIN, HIGH);
}

void RushB::buzzerKapat() {
  _buzzerAktif = false;
  digitalWrite(BUZZER_PIN, LOW);
}

void RushB::bip(uint16_t sureMs) {
  buzzerAc();
  delay(sureMs);
  buzzerKapat();
}

void RushB::bipBaslat(uint16_t sureMs) {
  digitalWrite(BUZZER_PIN, HIGH);
  _buzzerAktif = true;
  _buzzerBitis = millis() + sureMs;
}

// ==========================================
// QTR-8A ÇİZGİ SENSÖRLERİ (A7 -> A0)
// ==========================================
int RushB::hamSensorOku(uint8_t index) {
  if (index >= SENSOR_SAYISI) return 0;
  return analogRead(_sensorPinler[index]);
}

int RushB::sensorOku(uint8_t index) {
  int ham = hamSensorOku(index);
  return _zeminBeyaz ? (1023 - ham) : ham;
}

void RushB::tumSensorleriOku(int degerler[8]) {
  for (uint8_t i = 0; i < SENSOR_SAYISI; i++) {
    degerler[i] = sensorOku(i);
  }
}

bool RushB::zeminBeyazMi() const {
  return _zeminBeyaz;
}

void RushB::zeminAyarla(bool beyazZemin) {
  _zeminBeyaz = beyazZemin;
}

bool RushB::zeminGuncelle(int esik, bool bipCalsin) {
  guncelle();

  if (millis() - _sonZeminKontrol < 30) return false;
  _sonZeminKontrol = millis();

  int solKenar = analogRead(_sensorPinler[0]); // A7
  int sagKenar = analogRead(_sensorPinler[7]); // A0

  // Siyah zemindeyken her iki kenar beyaz gördü -> ortada siyah çizgi teyidi
  if (!_zeminBeyaz && solKenar > esik && sagKenar > esik) {
    for (uint8_t i = 2; i <= 5; i++) {
      if (analogRead(_sensorPinler[i]) < esik) {
        _zeminBeyaz = true;
        if (bipCalsin) bipBaslat(25);
        return true;
      }
    }
  }
  // Beyaz zemindeyken her iki kenar siyah gördü -> ortada beyaz çizgi teyidi
  else if (_zeminBeyaz && solKenar < esik && sagKenar < esik) {
    for (uint8_t i = 2; i <= 5; i++) {
      if (analogRead(_sensorPinler[i]) > esik) {
        _zeminBeyaz = false;
        if (bipCalsin) bipBaslat(25);
        return true;
      }
    }
  }

  return false;
}

int RushB::cizgiHataHesapla(const int degerler[8], int zeminTaban, int esik,
                            int* aktifSayisi, bool* cizgiVar) {
  long toplamAgirlik = 0;
  long toplamSiddet = 0;
  int aktif = 0;

  for (uint8_t i = 0; i < SENSOR_SAYISI; i++) {
    int deger = degerler[i];
    if (deger > zeminTaban) {
      int netSiddet = deger - zeminTaban;
      toplamAgirlik += (long)netSiddet * _sensorAgirliklari[i];
      toplamSiddet += netSiddet;
    }
    if (deger > esik) {
      aktif++;
    }
  }

  if (aktifSayisi != nullptr) *aktifSayisi = aktif;
  if (cizgiVar != nullptr) *cizgiVar = (toplamSiddet > 0);

  if (toplamSiddet == 0) return 0;
  return (int)(toplamAgirlik / toplamSiddet);
}

int RushB::cizgiHata(int zeminTaban, int esik, int* aktifSayisi, bool* cizgiVar) {
  int degerler[8];
  tumSensorleriOku(degerler);
  return cizgiHataHesapla(degerler, zeminTaban, esik, aktifSayisi, cizgiVar);
}

void RushB::doksanDereceDon(int yon, int donusHizi, int esik) {
  unsigned long baslangic = millis();

  // 1. İlk dönüş darbesi
  if (yon > 0) setMotor(donusHizi, -donusHizi);
  else         setMotor(-donusHizi, donusHizi);
  delay(60);

  // 2. Orta sensörler (A4 veya A3) çizgiyi görene kadar dön (maks 380 ms)
  while (millis() - baslangic < 380) {
    guncelle();
    if (sensorOku(3) > esik || sensorOku(4) > esik) {
      break;
    }
    delay(2);
  }

  // 3. Eylemsizliği kesmek için anlık karşı fren
  if (yon > 0) setMotor(-90, 90);
  else         setMotor(90, -90);
  delay(15);
}

// ==========================================
// DİĞER GİRİŞ/ÇIKIŞLAR
// ==========================================
bool RushB::engelOku() {
  return digitalRead(ENGEL_PIN);
}

uint8_t RushB::taktikOku() {
  uint8_t deger = 0;
  if (digitalRead(_dip1) == LOW) deger |= 1;
  if (digitalRead(_dip2) == LOW) deger |= 2;
  return deger;
}

void RushB::ledYak()    { digitalWrite(_led, HIGH); }
void RushB::ledSondur() { digitalWrite(_led, LOW); }
