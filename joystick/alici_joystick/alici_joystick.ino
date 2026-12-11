// nRF24L01+ JOYSTICK - ALICI (v2: kendini toparlayan baglanti)
// Gelen joystick degerlerini saniyede 10 kez yazdirir.
// 250 ms paket gelmezse FAILSAFE: degerler sifirlanir, Baglanti:0 olur.
// v2: Modul ayarlarini kaybederse veya 1 sn'den uzun sessizlik olursa
//     radyoyu kendisi yeniden kurar ve bunu sayar.
// Ipucu: Tools -> Serial Plotter ile X ve Y'yi grafik olarak izleyebilirsin.
// Kutuphane: "RF24" by TMRh20

#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // CE = D9, CSN = D10
const byte adres[6] = "RCA01";
const uint8_t KANAL = 80;

// Vericideki struct ile BIREBIR ayni olmali
struct __attribute__((packed)) Paket {
  uint32_t sayac;
  int8_t   x;
  int8_t   y;
  uint8_t  buton;
};
Paket p;

const unsigned long FAILSAFE_MS = 250;
const unsigned long SESSIZLIK_MS = 1000;   // bu kadar paket gelmezse radyoyu yeniden kur

int8_t x = 0, y = 0;
uint8_t buton = 0;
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

void setup() {
  Serial.begin(115200);
  delay(500);

  if (!radyoKur()) {
    Serial.println(F("HATA: nRF24 cevap vermiyor! Kablolari kontrol et (MOSI=D11, MISO=D12)."));
    while (true) {}
  }
  Serial.println(F("Alici hazir."));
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
    Serial.print(F(",Buton:"));        Serial.print(buton * 50);
    Serial.print(F(",Baglanti:"));     Serial.print(baglanti ? 100 : 0);
    Serial.print(F(",YenidenKurma:")); Serial.print(yenidenKurma);
    Serial.print(F(",AyarBozuldu:"));  Serial.println(ayarBozuldu);
  }
}
