// ---------------------------------------------------------
// TEMELCIZGI_RUSHB - BASIT CIZGI IZLEYEN ORNEGI
// Yeni baslayan ogrenciler icin sade PD cizgi takip kodu
// ---------------------------------------------------------

#include <temelcizgi_rushb.h>

RushB robot;

// Temel ayarlar
float Kp = 0.05;
float Kd = 0.50;
int temelHiz = 120;

int sonHata = 0;

void setup() {
  robot.begin();

  // Zemin tipi: false = Siyah zemin / Beyaz cizgi
  //             true  = Beyaz zemin / Siyah cizgi
  robot.zeminAyarla(false);

  robot.bip(150);
  delay(800);
}

void loop() {
  robot.guncelle();

  bool cizgiVar = false;
  int hata = robot.cizgiHata(350, 500, nullptr, &cizgiVar);

  if (!cizgiVar) {
    // Cizgi kaybolduysa son gorulen yone donerek ara
    if (sonHata > 0) robot.sagaDon(120);
    else             robot.solaDon(120);
    return;
  }

  int duzeltme = (int)(hata * Kp + (hata - sonHata) * Kd);
  sonHata = hata;

  int solHiz = constrain(temelHiz + duzeltme, -255, 255);
  int sagHiz = constrain(temelHiz - duzeltme, -255, 255);

  robot.setMotor(solHiz, sagHiz);
}
