// nRF24L01+ JOYSTICK - VERICI (v2: kendini toparlayan baglanti)
// Joystick'i okur, -100..+100 araliginda yuzdeye cevirip saniyede ~50 kez yollar.
// v2: Modul ayarlarini kaybederse veya art arda gonderim basarisiz olursa
//     radyoyu kendisi yeniden kurar ve bunu sayar.
// Kutuphane: "RF24" by TMRh20
//
// Joystick baglantisi (KY-023 tipi modul):
//   GND -> GND,  +5V -> 5V,  VRx -> A0,  VRy -> A1,  SW -> D2
// Acilista joystick'e DOKUNMA: merkez noktasi olculuyor.

#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // CE = D9, CSN = D10
const byte adres[6] = "RCA01";
const uint8_t KANAL = 80;

const int PIN_X = A0;
const int PIN_Y = A1;
const int PIN_BUTON = 2;
const int OLU_BOLGE = 5;           // merkez etrafinda +-%5 sifir sayilir

const uint16_t ART_ARDA_HATA_SINIRI = 25;   // ~0.5 sn boyunca hic ACK yoksa

// Alicidaki struct ile BIREBIR ayni olmali
struct __attribute__((packed)) Paket {
  uint32_t sayac;
  int8_t   x;        // -100..+100
  int8_t   y;        // -100..+100
  uint8_t  buton;    // 1 = basili
};
Paket p = {0, 0, 0, 0};

int merkezX = 512, merkezY = 512;
uint32_t basarili = 0, basarisiz = 0;
uint16_t artArdaHata = 0;
uint16_t yenidenKurma = 0, ayarBozuldu = 0;
unsigned long sonRapor = 0, sonKontrol = 0, sonYenidenKurma = 0;

bool radyoKur() {
  if (!radio.begin() || !radio.isChipConnected()) return false;
  radio.setChannel(KANAL);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MIN);
  radio.setRetries(3, 5);
  radio.setPayloadSize(sizeof(Paket));
  radio.openWritingPipe(adres);
  radio.stopListening();
  return true;
}

void radyoyuYenidenKur() {
  if (millis() - sonYenidenKurma < 1000) return;   // en fazla saniyede bir
  sonYenidenKurma = millis();
  yenidenKurma++;
  radyoKur();
  artArdaHata = 0;
}

int merkezOku(int pin) {
  long toplam = 0;
  for (int i = 0; i < 32; i++) {
    toplam += analogRead(pin);
    delay(2);
  }
  int m = toplam / 32;
  if (m < 100 || m > 923) {
    Serial.print(F("UYARI: Merkez degeri garip ("));
    Serial.print(m);
    Serial.println(F("). Joystick kablolarini kontrol et. 512 kullaniliyor."));
    m = 512;
  }
  return m;
}

int8_t yuzdeyeCevir(int ham, int merkez) {
  long deger;
  if (ham >= merkez) deger = (long)(ham - merkez) * 100 / (1023 - merkez);
  else               deger = (long)(ham - merkez) * 100 / merkez;
  if (deger > -OLU_BOLGE && deger < OLU_BOLGE) deger = 0;
  return (int8_t)constrain(deger, -100, 100);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(PIN_BUTON, INPUT_PULLUP);

  Serial.println(F("Joystick'e dokunma, merkez olculuyor..."));
  merkezX = merkezOku(PIN_X);
  merkezY = merkezOku(PIN_Y);
  Serial.print(F("Merkez X: ")); Serial.print(merkezX);
  Serial.print(F("  Merkez Y: ")); Serial.println(merkezY);

  if (!radyoKur()) {
    Serial.println(F("HATA: nRF24 cevap vermiyor! Kablolari kontrol et (MOSI=D11, MISO=D12)."));
    while (true) {}
  }
  Serial.println(F("Verici hazir."));
}

void loop() {
  p.sayac++;
  p.x = yuzdeyeCevir(analogRead(PIN_X), merkezX);
  p.y = yuzdeyeCevir(analogRead(PIN_Y), merkezY);
  p.buton = !digitalRead(PIN_BUTON);   // pull-up: basinca LOW

  if (radio.write(&p, sizeof(p))) {
    basarili++;
    artArdaHata = 0;
  } else {
    basarisiz++;
    artArdaHata++;
  }

  // 1) Uzun sure hic ACK gelmediyse radyoyu yeniden kur
  if (artArdaHata >= ART_ARDA_HATA_SINIRI) {
    radyoyuYenidenKur();
  }

  // 2) Saniyede bir: modul ayarlarini kaybetmis mi? (anlik voltaj dususu vb.)
  if (millis() - sonKontrol >= 1000) {
    sonKontrol = millis();
    if (radio.getChannel() != KANAL || !radio.isChipConnected()) {
      ayarBozuldu++;
      radyoyuYenidenKur();
    }
  }

  if (millis() - sonRapor >= 1000) {
    sonRapor = millis();
    uint32_t toplam = basarili + basarisiz;
    float oran = toplam ? (100.0 * basarili / toplam) : 0;

    Serial.print(F("X: "));            Serial.print(p.x);
    Serial.print(F("  Y: "));          Serial.print(p.y);
    Serial.print(F("  Buton: "));      Serial.print(p.buton);
    Serial.print(F("  | Basari: %"));  Serial.print(oran, 1);
    Serial.print(F("  | Yeniden kurma: ")); Serial.print(yenidenKurma);
    Serial.print(F(" (ayar bozuldu: "));    Serial.print(ayarBozuldu);
    Serial.println(F(")"));

    basarili = 0;
    basarisiz = 0;
  }

  delay(20);  // saniyede ~50 paket
}
