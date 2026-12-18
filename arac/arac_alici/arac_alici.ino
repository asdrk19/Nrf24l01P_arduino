// RC ARAC - ALICI (v3: motorlu)
// Joystick'ten gelen X/Y degerleriyle iki motoru surer ("arcade/tank" karisimi):
//   Y = ileri/geri,  X = saga/sola donus
// Guvenlik:
//   - FAILSAFE: 250 ms paket gelmezse motorlar HEMEN durur, buzzer kesik kesik oter.
//   - KILIT: Baglanti (yeniden) kurulunca, joystick bir kez ortaya gelmeden araba kalkmaz.
//   - RAMPA: Hiz aniden degil kademeli artar (pile ve elektronige binen yuku azaltir).
//   - Kendini toparlayan radyo (v2'deki gibi).
// Joystick butonu = korna.
// Verici tarafinda degisiklik YOK: verici_joystick (v2) ile calisir.
// Kutuphane: "RF24" by TMRh20

#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);                 // CE = D9, CSN = D10
const byte adres[6] = "RCA01";
const uint8_t KANAL = 80;          // Vericideki ile AYNI olmali

// ---------------- MOTOR PINLERI (L298N) ----------------
const int SAG_EN = 6, SAG_IN1 = 8, SAG_IN2 = 7;   // ENA, IN1, IN2 -> OUT1-OUT2 (IN1/IN2 yer degistirildi: sag motor ters donuyordu)
const int SOL_EN = 5, SOL_IN1 = 4, SOL_IN2 = 3;   // ENB, IN3, IN4 -> OUT3-OUT4

// ---------------- AYARLAR (motor testine gore duzelt) ----------------
const bool SAG_TERS   = false;     // Sag motor ters donuyorsa true yap
const bool SOL_TERS   = false;     // Sol motor ters donuyorsa true yap
const bool JOY_X_TERS = false;     // Saga itince sola donuyorsa true yap
const bool JOY_Y_TERS = false;     // Ileri itince geri gidiyorsa true yap

const int HIZ_LIMITI  = 60;        // Azami hiz (%). Ilk denemelerde dusuk tut.
const int MIN_PWM     = 90;        // Motorun donmeye basladigi en dusuk PWM (0-255)
const int RAMPA_ADIM  = 6;         // Her 10 ms'de hizin en fazla degisebilecegi miktar (%)

// ---------------- BUZZER ----------------
const int  PIN_BUZZER   = A0;
const bool AKTIF_BUZZER = true;    // Pasif buzzer ise false
const int  TON_HZ       = 2000;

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
int solSimdiki = 0, sagSimdiki = 0;    // -100..+100 (rampadan gecmis hiz)
bool kilitli = true;
bool hicBaglandi = false;
bool buzzerCaliyor = false;
uint16_t yenidenKurma = 0, ayarBozuldu = 0;
unsigned long sonPaketZamani = 0, sonYazdirma = 0, sonKontrol = 0, sonMotor = 0;

// ---------------- RADYO ----------------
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

// ---------------- MOTOR ----------------
// yuzde: -100..+100  (0 = dur)
void motorSur(int en, int in1, int in2, bool ters, int yuzde) {
  if (ters) yuzde = -yuzde;
  if (yuzde == 0) {
    analogWrite(en, 0);
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    return;
  }
  digitalWrite(in1, yuzde > 0 ? HIGH : LOW);
  digitalWrite(in2, yuzde > 0 ? LOW : HIGH);
  int mutlak = abs(yuzde);
  analogWrite(en, map(mutlak, 1, 100, MIN_PWM, 255));
}

void motorlariDurdur() {
  solSimdiki = 0;
  sagSimdiki = 0;
  motorSur(SOL_EN, SOL_IN1, SOL_IN2, SOL_TERS, 0);
  motorSur(SAG_EN, SAG_IN1, SAG_IN2, SAG_TERS, 0);
}

int rampa(int simdiki, int hedef) {
  if (hedef > simdiki + RAMPA_ADIM) return simdiki + RAMPA_ADIM;
  if (hedef < simdiki - RAMPA_ADIM) return simdiki - RAMPA_ADIM;
  return hedef;
}

// ---------------- BUZZER ----------------
void buzzerAyarla(bool cal) {
  if (cal == buzzerCaliyor) return;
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

  pinMode(SAG_EN, OUTPUT); pinMode(SAG_IN1, OUTPUT); pinMode(SAG_IN2, OUTPUT);
  pinMode(SOL_EN, OUTPUT); pinMode(SOL_IN1, OUTPUT); pinMode(SOL_IN2, OUTPUT);
  motorlariDurdur();

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  buzzerAyarla(true);  delay(150);  buzzerAyarla(false);   // acilis bip'i

  if (!radyoKur()) {
    Serial.println(F("HATA: nRF24 cevap vermiyor! Kablolari kontrol et (MOSI=D11, MISO=D12)."));
    while (true) {}
  }
  Serial.println(F("Arac hazir. Joystick'i ortaya getirince kilit acilir."));
}

void loop() {
  // 1) Paketleri oku
  while (radio.available()) {
    radio.read(&p, sizeof(p));
    x = p.x;
    y = p.y;
    buton = p.buton;
    sonPaketZamani = millis();
    hicBaglandi = true;
  }

  // 2) Failsafe + kilit
  bool baglanti = (sonPaketZamani != 0) && (millis() - sonPaketZamani < FAILSAFE_MS);
  if (!baglanti) {
    x = 0;
    y = 0;
    buton = 0;
    kilitli = true;
  } else if (kilitli && x == 0 && y == 0) {
    kilitli = false;                 // joystick ortada goruldu, surus serbest
  }

  // 3) Motorlar (her 10 ms)
  if (millis() - sonMotor >= 10) {
    sonMotor = millis();
    if (!baglanti || kilitli) {
      motorlariDurdur();             // rampasiz, aninda dur
    } else {
      int jx = JOY_X_TERS ? -x : x;
      int jy = JOY_Y_TERS ? -y : y;
      int solHedef = constrain(jy + jx, -100, 100) * HIZ_LIMITI / 100;
      int sagHedef = constrain(jy - jx, -100, 100) * HIZ_LIMITI / 100;
      solSimdiki = rampa(solSimdiki, solHedef);
      sagSimdiki = rampa(sagSimdiki, sagHedef);
      motorSur(SOL_EN, SOL_IN1, SOL_IN2, SOL_TERS, solSimdiki);
      motorSur(SAG_EN, SAG_IN1, SAG_IN2, SAG_TERS, sagSimdiki);
    }
  }

  // 4) Buzzer: korna > baglanti alarmi > sessiz
  if (buton) {
    buzzerAyarla(true);
  } else if (hicBaglandi && !baglanti) {
    buzzerAyarla((millis() % 500) < 100);   // kesik kesik bip
  } else {
    buzzerAyarla(false);
  }

  // 5) Saniyede bir radyo saglik kontrolu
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

  // 6) Saniyede 10 kez durum yazdir (Serial Plotter uyumlu)
  if (millis() - sonYazdirma >= 100) {
    sonYazdirma = millis();
    Serial.print(F("X:"));             Serial.print(x);
    Serial.print(F(",Y:"));            Serial.print(y);
    Serial.print(F(",Sol:"));          Serial.print(solSimdiki);
    Serial.print(F(",Sag:"));          Serial.print(sagSimdiki);
    Serial.print(F(",Baglanti:"));     Serial.print(baglanti ? 100 : 0);
    Serial.print(F(",Kilit:"));        Serial.print(kilitli ? 50 : 0);
    Serial.print(F(",YenidenKurma:")); Serial.print(yenidenKurma);
    Serial.print(F(",AyarBozuldu:"));  Serial.println(ayarBozuldu);
  }
}
