// nRF24L01+ HABERLESME TESTI - ALICI
// Gelen paketleri sayar, kayip paketleri sayac boslugundan hesaplar.
// Kutuphane: "RF24" by TMRh20 (Arduino Library Manager)

#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // CE = D9, CSN = D10
const byte adres[6] = "RCA01";     // Vericide de AYNI olmali

struct Paket {
  uint32_t sayac;
};
Paket p;

uint32_t alinan = 0, kayip = 0, sonSayac = 0;
bool ilkPaket = true;
unsigned long sonRapor = 0, sonPaketZamani = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  if (!radio.begin() || !radio.isChipConnected()) {
    Serial.println(F("HATA: nRF24 cevap vermiyor! Kablolari ve 3.3V beslemeyi kontrol et."));
    while (true) {}
  }

  radio.setChannel(80);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MIN);
  radio.setPayloadSize(sizeof(Paket));
  radio.openReadingPipe(1, adres);
  radio.startListening();

  Serial.println(F("Alici hazir. Dinleniyor..."));
}

void loop() {
  // Tampondaki TUM paketleri oku (delay yok!)
  while (radio.available()) {
    radio.read(&p, sizeof(p));
    alinan++;

    if (!ilkPaket && p.sayac > sonSayac + 1) {
      kayip += p.sayac - sonSayac - 1;   // atlanan sayac = kaybolan paket
    }
    ilkPaket = false;
    sonSayac = p.sayac;
    sonPaketZamani = millis();
  }

  if (millis() - sonRapor >= 1000) {
    sonRapor = millis();

    Serial.print(F("Alinan: "));       Serial.print(alinan);
    Serial.print(F("  Kayip: "));      Serial.print(kayip);
    Serial.print(F("  Son sayac: "));  Serial.print(sonSayac);
    if (millis() - sonPaketZamani > 500) {
      Serial.print(F("  <-- BAGLANTI YOK"));
    }
    Serial.println();

    alinan = 0;
    kayip = 0;
  }
}
