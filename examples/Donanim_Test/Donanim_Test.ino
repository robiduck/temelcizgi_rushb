// ---------------------------------------------------------
// TEMELCIZGI_RUSHB - DONANIM TANI VE TEST KODU
// ---------------------------------------------------------

#include <temelcizgi_rushb.h>

RushB robot;

unsigned long sonYazdirma = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("===========================================");
  Serial.println("--- TEMELCIZGI_RUSHB DONANIM TESTI ---");
  Serial.println("===========================================");

  robot.begin();

  // Açılış uyarısı
  robot.bip(150);
  delay(100);
  robot.bip(150);

  Serial.println("Seri Port'tan komut gonderebilirsiniz:");
  Serial.println("  'm' -> Motor testi (Sol, Sag, Geri, Fren)");
  Serial.println("  'b' -> Buzzer testi");
  Serial.println("-------------------------------------------");
}

void loop() {
  robot.guncelle();

  if (Serial.available()) {
    char komut = Serial.read();
    if (komut == 'm' || komut == 'M') {
      motorTesti();
    } else if (komut == 'b' || komut == 'B') {
      robot.bipBaslat(200);
    }
  }

  if (millis() - sonYazdirma > 500) {
    sonYazdirma = millis();

    static bool ledDurum = false;
    ledDurum = !ledDurum;
    if (ledDurum) robot.ledYak();
    else robot.ledSondur();

    uint8_t dip = robot.taktikOku();
    bool engel = robot.engelOku();

    Serial.print("DIP:"); Serial.print(dip);
    Serial.print(" | ENGEL(D2):"); Serial.print(engel);
    Serial.print(" | QTR(A7->A0):");
    for (uint8_t i = 0; i < 8; i++) {
      Serial.print(robot.hamSensorOku(i));
      if (i < 7) Serial.print(",");
    }
    Serial.println();
  }
}

void motorTesti() {
  Serial.println("\n*** MOTOR TESTI BASLADI ***");
  robot.bip(100);

  Serial.println("-> Sol Motor (M2: D9-D10) ILERI");
  robot.setMotor(140, 0);
  delay(1500);
  robot.dur();
  delay(400);

  Serial.println("-> Sag Motor (M1: D5-D6) ILERI");
  robot.setMotor(0, 140);
  delay(1500);
  robot.dur();
  delay(400);

  Serial.println("-> Cift Motor GERI");
  robot.setMotor(-120, -120);
  delay(1500);

  Serial.println("-> AKTIF FREN");
  robot.fren();
  delay(500);

  robot.dur();
  robot.bip(200);
  Serial.println("*** MOTOR TESTI TAMAMLANDI ***\n");
}
