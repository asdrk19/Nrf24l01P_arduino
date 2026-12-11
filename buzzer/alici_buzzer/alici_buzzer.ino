// nRF24L01+ JOYSTICK - ALICI + BUZZER TESTI
// Gelen X degeri ESIK_AC'in uzerine cikinca buzzer calar,
// ESIK_KAPA'nin altina inince susar (aradaki fark titremeyi onler).
// Baglanti koparsa X=0 olur, buzzer da susar (failsafe).
// v2'deki "kendini toparlayan baglanti" ozellikleri aynen duruyor.
// Verici tarafinda degisiklik YOK: verici_joystick (v2) ile calisir.
// Kutuphane: "RF24" by TMRh20
//
// Buzzer baglantisi:
//   Buzzer (+) -> A0,   Buzzer (-) -> GND
//   3 pinli buzzer modulu ise: VCC -> 5V, GND -> GND, I/O (veya S) -> A0

#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // CE = D9, CSN = D10
const byte adres[6] = "RCA01";
const uint8_t KANAL = 80;          // Vericide hangi kanal varsa AYNISI olmali

// ---------------- BUZZER AYARLARI ----------------
const int  PIN_BUZZER   = A0;
const int  ESIK_AC      = 50;      // X bu degerin ustune cikinca calar (%)
const int  ESIK_KAPA    = 45;      // X bu degerin altina inince susar (%)
const bool AKTIF_BUZZER = true;    // Aktif buzzer: true  (sadece guc verince oter)
                                   // Pasif buzzer: false (ton uretmek gerekir)
const int  TON_HZ       = 2000;    // Pasif buzzer icin ses frekansi
// -------------------------------------------------

// Vericideki struct ile BIREBIR ayni olmali
struct __attribute__((packed)) Paket {
  uint32_t sayac;
  int8_t   x;
  int8_t   y;
  uint8_t  buton;
};
Paket p;

const unsigned long FAILSAFE_MS  = 250;
const unsigned long SESSIZLIK_MS = 1000;

int8_t x = 0, y = 0;
uint8_t buton = 0;
bool buzzerCaliyor = false;
uint16_t yenidenKurma = 0, ayarBozuldu = 0;
unsigned long sonPaketZamani = 0, sonYazdirma = 0, sonKontrol = 0;

bool radyoKur() {
  if (!radio.begin() || !radio.isChipConnected()) return false;
  radio.setChannel(KANAL);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MIN);
  radio.setPayloadSize(sizeof(Paket));
  radio.openReadingPipe(1, adres);
  radio.startListening();
  return true;
}

void buzzerAyarla(bool cal) {
  if (cal == buzzerCaliyor) return;    // durum degismediyse bir sey yapma
  buzzerCaliyor = cal;
  if (AKTIF_BUZZER) {
    digitalWrite(PIN_BUZZER, cal ? HIGH : LOW);
  } else {
    if (cal) tone(PIN_BUZZER, TON_HZ);
    else     noTone(PIN_BUZZER);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Acilista kisa bir bip: buzzer'in calistigini gosterir
  buzzerAyarla(true);
  delay(150);
  buzzerAyarla(false);

  if (!radyoKur()) {
    Serial.println(F("HATA: nRF24 cevap vermiyor! Kablolari kontrol et (MOSI=D11, MISO=D12)."));
    while (true) {}
  }
  Serial.println(F("Alici (buzzer) hazir."));
}

void loop() {
  // Tampondaki tum paketleri oku, en sonuncusunu kullan
  while (radio.available()) {
    radio.read(&p, sizeof(p));
    x = p.x;
    y = p.y;
    buton = p.buton;
    sonPaketZamani = millis();
  }

  // FAILSAFE: baglanti koptuysa her seyi sifirla
  bool baglanti = (sonPaketZamani != 0) && (millis() - sonPaketZamani < FAILSAFE_MS);
  if (!baglanti) {
    x = 0;
    y = 0;
    buton = 0;
  }

  // BUZZER: esik kontrolu (histerezisli)
  if (!buzzerCaliyor && x > ESIK_AC)        buzzerAyarla(true);
  else if (buzzerCaliyor && x < ESIK_KAPA)  buzzerAyarla(false);

  // Saniyede bir saglik kontrolu
  if (millis() - sonKontrol >= 1000) {
    sonKontrol = millis();
    bool ayarHatasi = (radio.getChannel() != KANAL) || !radio.isChipConnected();
    bool uzunSessizlik = (millis() - sonPaketZamani > SESSIZLIK_MS);
    if (ayarHatasi) ayarBozuldu++;
    if (ayarHatasi || uzunSessizlik) {
      yenidenKurma++;
      radyoKur();
    }
  }

  // Saniyede 10 kez yazdir (Serial Plotter uyumlu format)
  if (millis() - sonYazdirma >= 100) {
    sonYazdirma = millis();
    Serial.print(F("X:"));             Serial.print(x);
    Serial.print(F(",Y:"));            Serial.print(y);
    Serial.print(F(",Buzzer:"));       Serial.print(buzzerCaliyor ? 100 : 0);
    Serial.print(F(",Esik:"));         Serial.print(ESIK_AC);
    Serial.print(F(",Baglanti:"));     Serial.print(baglanti ? 100 : 0);
    Serial.print(F(",YenidenKurma:")); Serial.print(yenidenKurma);
    Serial.print(F(",AyarBozuldu:"));  Serial.println(ayarBozuldu);
  }
}
