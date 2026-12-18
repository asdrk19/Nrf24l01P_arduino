// MOTOR TESTI (telsiz yok, sadece L298N + motorlar)
// Her motoru sirayla ileri ve geri dondurur, ne oldugunu Serial Monitor'e yazar.
// Amac: hangi motorun sag/sol oldugunu ve "ileri" yonunun dogru olup olmadigini gormek.
//
// !!! TEKERLEKLER HAVADA OLSUN (arabayi bir kutunun ustune koy) !!!
// Pil paketinin anahtarini ac, sonra bu kodu yukle. Testi tekrarlamak icin reset'e bas.
//
// Baglantilar (eski projedeki gibi):
//   ENA -> D6, IN1 -> D7, IN2 -> D8   (SAG motor, OUT1-OUT2)
//   ENB -> D5, IN3 -> D4, IN4 -> D3   (SOL motor, OUT3-OUT4)
//   L298N GND <-> Arduino GND (ortak)

const int SAG_EN = 6, SAG_IN1 = 7, SAG_IN2 = 8;
const int SOL_EN = 5, SOL_IN1 = 4, SOL_IN2 = 3;

const int TEST_PWM = 150;          // 0-255 arasi; motor donmezse artir (ornegin 200)
const unsigned long SURE_MS = 2000;

// pwm > 0: ileri (IN1=HIGH, IN2=LOW), pwm < 0: geri, 0: dur
void motorSur(int en, int in1, int in2, int pwm) {
  if (pwm == 0) {
    analogWrite(en, 0);
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    return;
  }
  digitalWrite(in1, pwm > 0 ? HIGH : LOW);
  digitalWrite(in2, pwm > 0 ? LOW : HIGH);
  analogWrite(en, abs(pwm));
}

void durdur() {
  motorSur(SAG_EN, SAG_IN1, SAG_IN2, 0);
  motorSur(SOL_EN, SOL_IN1, SOL_IN2, 0);
}

void adim(const __FlashStringHelper* aciklama, int solPwm, int sagPwm) {
  Serial.print(F(">> "));
  Serial.println(aciklama);
  motorSur(SOL_EN, SOL_IN1, SOL_IN2, solPwm);
  motorSur(SAG_EN, SAG_IN1, SAG_IN2, sagPwm);
  delay(SURE_MS);
  durdur();
  delay(1000);
}

void setup() {
  Serial.begin(115200);
  pinMode(SAG_EN, OUTPUT); pinMode(SAG_IN1, OUTPUT); pinMode(SAG_IN2, OUTPUT);
  pinMode(SOL_EN, OUTPUT); pinMode(SOL_IN1, OUTPUT); pinMode(SOL_IN2, OUTPUT);
  durdur();

  Serial.println(F("MOTOR TESTI - Tekerlekler havada mi? 3 saniye sonra basliyor..."));
  delay(3000);

  adim(F("1) SAG motor ILERI"), 0, TEST_PWM);
  adim(F("2) SAG motor GERI"),  0, -TEST_PWM);
  adim(F("3) SOL motor ILERI"), TEST_PWM, 0);
  adim(F("4) SOL motor GERI"),  -TEST_PWM, 0);
  adim(F("5) IKISI BIRDEN ILERI"), TEST_PWM, TEST_PWM);

  Serial.println(F("Test bitti. Tekrarlamak icin reset'e bas."));
}

void loop() {
}
