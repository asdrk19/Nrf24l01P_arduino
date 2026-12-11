// nRF24L01+ HABERLESME TESTI - VERICI
// Saniyede ~50 paket gonderir, her saniye kacinin alindigini (ACK) raporlar.
// Kutuphane: "RF24" by TMRh20 (Arduino Library Manager)

#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // CE = D9, CSN = D10
const byte adres[6] = "RCA01";     // Alicida da AYNI olmali

struct Paket {
  uint32_t sayac;
};
Paket p = {0};

uint32_t basarili = 0, basarisiz = 0;
unsigned long sonRapor = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  if (!radio.begin() || !radio.isChipConnected()) {
    Serial.println(F("HATA: nRF24 cevap vermiyor! Kablolari ve 3.3V beslemeyi kontrol et."));
    while (true) {}
  }

  radio.setChannel(80);              // 2480 MHz (yasal aralikta, Wi-Fi'den uzak)
  radio.setDataRate(RF24_250KBPS);   // En saglam / en uzun menzil
  radio.setPALevel(RF24_PA_MIN);     // Masa testi icin en dusuk guc
  radio.setRetries(3, 5);            // 1 ms arayla en fazla 5 tekrar
  radio.setPayloadSize(sizeof(Paket));
  radio.openWritingPipe(adres);
  radio.stopListening();

  Serial.println(F("Verici hazir. Gonderim basliyor..."));
}

void loop() {
  p.sayac++;
  if (radio.write(&p, sizeof(p))) basarili++;
  else basarisiz++;

  if (millis() - sonRapor >= 1000) {
    sonRapor = millis();
    uint32_t toplam = basarili + basarisiz;
    float oran = toplam ? (100.0 * basarili / toplam) : 0;

    Serial.print(F("Gonderilen: "));  Serial.print(toplam);
    Serial.print(F("  Onaylanan: ")); Serial.print(basarili);
    Serial.print(F("  Basari: %"));   Serial.println(oran, 1);

    basarili = 0;
    basarisiz = 0;
  }

  delay(20);  // saniyede ~50 paket
}
