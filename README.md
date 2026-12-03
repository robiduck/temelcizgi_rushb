# temelcizgi_rushb — Robiduck Temel Seviye Çizgi İzleyen Kütüphanesi

**`temelcizgi_rushb`**, Robiduck tarafından geliştirilen **Arduino Nano** tabanlı Temel Seviye Çizgi İzleyen (RushB) robot kartının resmi Arduino kütüphanesidir.

---

## 1. Kurulum (Ekstra Board URL'si Gerekmez)

1. Arduino IDE'de **Araçlar → Kart → Arduino AVR Boards → Arduino Nano** seçin.
   - *(Yükleme sırasında `not in sync` hatası alırsanız **Araçlar → İşlemci (Processor) → ATmega328P (Old Bootloader)** seçin.)*
2. **Taslak → Library Ekle → Kütüphaneleri Yönet...** bölümünde **`temelcizgi_rushb`** aratıp **Kur (Install)** butonuna basın.
3. Hazır örnekler için **Dosya → Örnekler → temelcizgi_rushb** menüsünden:
   - **`Donanim_Test`** (tüm sensör, motor, buzzer, DIP ve RD50S testi)
   - **`Basit_Cizgi_Izleyen`** (yeni başlayanlar için sade PD takip kodu)
   - **`Ultra_Stabil_Cizgi_Izleyen`** (dinamik ters zemin + adaptif PID + 90° dönüş + failsafe)

---

## 2. Fonksiyon Referansı

```cpp
#include <temelcizgi_rushb.h>
RushB robot; // Alternatif: temelcizgi_rushb robot;
```

### Motor Kontrolü (`AT8236`)
| Fonksiyon | Açıklama |
| :--- | :--- |
| `robot.setMotor(solHiz, sagHiz)` | Sol (`M2: D9-D10`) ve Sağ (`M1: D5-D6`) motorlara `-255..+255` PWM hız/yön verir. |
| `robot.ileri(hiz)` / `robot.geri(hiz)` | İki motoru `0–255` hızında ileri veya geri sürer. |
| `robot.solaDon(hiz)` / `robot.sagaDon(hiz)` | Kendi ekseninde sola veya sağa döndürür. |
| `robot.dur()` | Serbest duruş (`IN1=LOW, IN2=LOW`). |
| `robot.fren()` | Aktif elektronik fren (`IN1=HIGH, IN2=HIGH`). |

### Çizgi Sensörleri (`QTR-8A`, `A7` sol → `A0` sağ)
| Fonksiyon | Açıklama |
| :--- | :--- |
| `robot.hamSensorOku(index)` | `0` (`A7` en sol) ile `7` (`A0` en sağ) arası ham analog okuma (`0–1023`). |
| `robot.sensorOku(index)` | Zemin moduna göre normalize edilmiş okuma (çizgi her zaman yüksek değer). |
| `robot.tumSensorleriOku(dizi)` | 8 sensörün tamamını `int dizi[8]` içine okur. |
| `robot.zeminGuncelle(esik, bip)` | Siyah↔Beyaz ters zemin geçişlerini otomatik algılar (non-blocking bip ile). |
| `robot.zeminAyarla(beyaz)` / `zeminBeyazMi()` | Zemin tipini manuel ayarlar / sorgular (`false`=Siyah zemin, `true`=Beyaz zemin). |
| `robot.cizgiHata(...)` / `cizgiHataHesapla(...)` | Pürüzsüz ağırlıklı merkez hatasını `-3500..+3500` arası döndürür. |
| `robot.doksanDereceDon(yon, hiz, esik)` | `-1` (sola) veya `+1` (sağa) aktif karşı frenli 90° tank dönüşü yapar. |

### Buzzer, DIP Switch, Engel Sensörü ve LED
| Fonksiyon | Açıklama |
| :--- | :--- |
| `robot.bip(sureMs)` | Aktif buzzer'ı (`D4`) belirtilen süre boyunca öttürür (`setup()` için). |
| `robot.bipBaslat(sureMs)` + `robot.guncelle()` | PID döngüsünü bloklamadan süreli bip çalar. |
| `robot.buzzerAc()` / `buzzerKapat()` | Buzzer'ı doğrudan açar / kapatır. |
| `robot.engelOku()` | `RD50S` engel sensörünü (`D2`) okur. |
| `robot.taktikOku()` | 2-bit DIP Switch (`D11`, `D12`) değerini `0–3` arası döndürür. |
| `robot.ledYak()` / `ledSondur()` | Nano dahili durum LED'ini (`D13`) kontrol eder. |

---

## 3. Donanımsal Pin Haritası (`TemelSeviye2026`)

| Donanım Bloğu | Arduino Nano Pini | Kütüphane Sabiti / Fonksiyonu | Açıklama |
| :--- | :--- | :--- | :--- |
| **Sağ Motor (`M1`)** | `D5`, `D6` | `robot.setMotor()` | `AT8236` (`M1IN1=D5`, `M1IN2=D6`) |
| **Sol Motor (`M2`)** | `D9`, `D10` | `robot.setMotor()` | `AT8236` (`M2IN1=D9`, `M2IN2=D10`) |
| **QTR-8A (8 Kanal)** | `A7` → `A0` | `robot.sensorOku(0..7)` | `0=A7` (en sol) ... `7=A0` (en sağ) |
| **Aktif Buzzer (`BZ1`)** | `D4` | `robot.bip()` / `bipBaslat()` | `BC847` sürücülü aktif buzzer |
| **Servo (`J9`)** | `D3` | `RushB::SERVO_PIN` | `220R` seri dirençli PWM/Servo çıkışı |
| **RD50S Engel (`J8`)** | `D2` (`INT0`) | `robot.engelOku()` / `RushB::ENGEL_PIN` | Dijital mesafe/engel sensörü |
| **DIP Switch (`SW2`)** | `D11`, `D12` | `robot.taktikOku()` | 2-bit taktik/mod anahtarı (`10K` pull-up) |
| **Genişleme (`J10 EXT`)** | `D7`, `D8` | `RushB::EXT1`, `RushB::EXT2` | `+5V`, `GND`, `D7`, `D8` |
| **Durum LED'i** | `D13` | `robot.ledYak()` / `ledSondur()` | Nano üzeri LED |
