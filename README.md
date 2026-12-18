# nRF24L01+ ile Arduino RC Kumanda

Joystick'li bir kumandadan nRF24L01+ modülleriyle kablosuz kontrol edilen RC araç. Proje adım adım ilerliyor: bağlantısı kararsız olan ilk deneme (**v1**), sorunların tek tek bulunup çözüldüğü yeniden yazım (**v2**) ve failsafe'li, sürülebilir motorlu araç (**v3**).

![RC araç ve kumanda (v1)](v1-komut-modu/rc_kumanda_arac.jpg)

## Sürümler

| Sürüm | Klasör | İçerik |
|---|---|---|
| v1.0 | `v1-komut-modu/` | Butonlarla komut kaydedip sonra oynatan ilk sürüm |
| v2.0 | `test/`, `joystick/` | Sürekli durum gönderen, failsafe'li ve kendini toparlayan bağlantı + joystick |
| v2.1 | `buzzer/` | Alıcıda eşik kontrolü: X belirli bir değeri geçince buzzer çalar |
| v3.0 | `arac/` | Motorlu araç: joystick ile sürüş, hız limiti, rampa, kilit, korna |
| v3.1 | `kamera/` | ESP32-CAM ile araçtan bilgisayara canlı görüntü (Wi-Fi) |

Her sürüm GitHub'da etiketli (tag). Eski bir sürümün o anki halini görmek için sayfanın üstündeki **Tags** bölümüne bakabilirsiniz.

## v1'de bağlantı neden kararsızdı?

v1'de bağlantı çok nadiren geliyordu. v2'de sebepleri tek tek bulundu:

1. **Alıcıdaki `delay`'ler:** Alıcı her pakette 270 ms bekliyordu. nRF24'ün alım tamponu yalnızca 3 paket tuttuğu için tampon doluyor, yeni paketler kayboluyordu.
2. **Tek pakette giden komutlar:** Buton komutu sadece bir pakette gönderiliyordu. O paket kaybolursa komut hiç ulaşmıyordu.
3. **Dizi taşması:** `int mesaj[2]` iki elemanlıyken `mesaj[2]`'ye yazılıyordu. Bu başka bir değişkeni bozuyor, üçüncü değer de hiç gönderilmiyordu.
4. **Adres/kanal karışıklığı:** `openWritingPipe(157)` kanal değil adres ayarlıyordu ve neredeyse tamamı sıfırlardan oluşan zayıf bir adres oluşuyordu.
5. **Güç:** Antenli (PA+LNA) modüller tam güçte ve yan yana çalışınca alıcı tarafı doyuyordu.

## v2'de neler değişti?

- **Sürekli durum gönderimi:** Verici saniyede ~50 paket gönderiyor; her pakette joystick'in o anki durumu var. Bir paket kaybolsa bile 20 ms sonra yenisi geliyor.
- **Bekleme yok:** Alıcıda `delay` yok; tampondaki tüm paketler okunup en sonuncusu kullanılıyor.
- **Failsafe:** 250 ms boyunca paket gelmezse alıcı değerleri sıfırlıyor (araçta "kumanda koparsa dur" anlamına gelir).
- **Kendini toparlayan bağlantı:** Her saniye modülün kanal ayarı kontrol ediliyor. Modül ayarlarını kaybetmişse (ör. anlık voltaj düşüşünde) ya da uzun süre iletişim yoksa radyo otomatik olarak yeniden kuruluyor. Olaylar `YenidenKurma` ve `AyarBozuldu` sayaçlarıyla raporlanıyor.
- **Sabit boyutlu paket yapısı:** `struct` ve sabit tipler (`uint32_t`, `int8_t`) kullanılıyor. İleride ESP32 gibi farklı kartlara geçişte de aynı paket yapısı çalışır.

## Donanım

- 2 × Arduino Uno
- 2 × nRF24L01+ (antenli PA+LNA sürüm) + AMS1117'li nRF24 adaptör kartı
- 1 × Joystick modülü (KY-023 tipi)
- 1 × Buzzer (aktif veya pasif)
- 1 × L298N motor sürücü (v3)
- 2 × redüktörlü DC motor (sarı TT motor) (v3)
- 2 × 18650 Li-ion pil, seri bağlı (2S, 7,4 V) + pil yuvası (v3, motorlar için)
- 1 × powerbank (v3, aracın Arduino'su için)
- 1 × ESP32-CAM (AI-Thinker) (v3.1)

## Bağlantı

**nRF24 adaptör kartı → Arduino** (iki tarafta da aynı)

| Adaptör | Arduino |
|---|---|
| VCC | 5V (adaptör kendi üstünde 3.3V'a düşürür) |
| GND | GND |
| CE | D9 |
| CSN | D10 |
| SCK | D13 |
| MOSI | D11 |
| MISO | D12 |

**Joystick → verici Arduino**

| Joystick | Arduino |
|---|---|
| GND | GND |
| +5V | 5V |
| VRx | A0 |
| VRy | A1 |
| SW | D2 |

**Buzzer → alıcı Arduino** (v2.1)

| Buzzer | Arduino |
|---|---|
| + | A0 |
| − | GND |

Kodun başındaki `AKTIF_BUZZER` ayarı aktif buzzer için `true`, pasif buzzer için `false` olmalı.

## v2.1: Eşikli buzzer

Alıcı, gelen X değeri **%50'yi geçince** buzzer'ı çalıştırır, **%45'in altına inince** susturur. İki ayrı eşik (histerezis), joystick eşik civarındayken buzzer'ın sürekli açılıp kapanmasını önler. Bağlantı koparsa failsafe X'i sıfırladığı için buzzer da kendiliğinden susar. Verici kodu v2.0 ile aynıdır.

## v3.0: Motorlu araç

Alıcı Arduino artık iki motoru sürüyor. Joystick'in Y ekseni ileri/geri, X ekseni sağa/sola dönüş. İkisi karıştırılarak her motorun hızı hesaplanıyor (sol = Y + X, sağ = Y − X); joystick sağa itilince araç yerinde döner, çapraz itilince dönerek ilerler.

Güvenlik ve sürüş özellikleri:

- **Failsafe:** 250 ms boyunca paket gelmezse motorlar **anında** durur, buzzer kesik kesik öter.
- **Kilit:** Bağlantı (yeniden) kurulduğunda joystick bir kez ortaya gelmeden araç hareket etmez. Joystick itili kalmışken aracın aniden kalkmasını önler.
- **Rampa:** Hız aniden değil, her 10 ms'de en fazla %6 değişiyor. Kalkışta pilden ani akım çekilmesini ve voltaj düşüşünü azaltıyor.
- **Hız limiti:** İlk denemeler için azami hız %60 (`HIZ_LIMITI`).
- **Korna:** Joystick'in düğmesi buzzer'ı çalıştırıyor.
- **Ayarlanabilir yönler:** `SAG_TERS`, `SOL_TERS`, `JOY_X_TERS`, `JOY_Y_TERS` ile motor ve joystick yönleri koddan düzeltilebiliyor.

Önce `arac/motor_test` ile (telsiz olmadan) her motorun hangi tarafta ve hangi yöne döndüğü kontrol ediliyor, sonra `arac/arac_alici` yükleniyor. Verici kodu v2.0'daki `joystick/verici_joystick` ile aynı.

### Güç düzeni

Motorlar ve elektronik ayrı kaynaklardan besleniyor; motorların yarattığı voltaj düşüşleri ve gürültü nRF24'e ulaşmasın diye:

| Kaynak | Neyi besliyor |
|---|---|
| 2S 18650 paket (anahtar üzerinden) | L298N → motorlar |
| Powerbank (USB) | Arduino + nRF24 + buzzer |

İki dünyanın tek ortak noktası GND: L298N'in GND'si Arduino'nun GND'sine bağlı. L298N'in 5V jumper'ı takılı kalıyor (kartın kendi regülatörü çalışıyor), `+5V` terminaline dışarıdan güç verilmiyor.

### L298N bağlantısı

| Pil paketi / Arduino | L298N |
|---|---|
| Pil + (anahtar üzerinden) | +12V |
| Pil − | GND |
| Arduino GND | GND (aynı vida) |
| Arduino D6 | ENA (sağ motor hızı, PWM) |
| Arduino D8 | IN1 (sağ motor yönü) |
| Arduino D7 | IN2 (sağ motor yönü) |
| Arduino D5 | ENB (sol motor hızı, PWM) |
| Arduino D4 | IN3 (sol motor yönü) |
| Arduino D3 | IN4 (sol motor yönü) |

ENA ve ENB üzerindeki jumper'lar çıkarılmış olmalı. Sağ motor OUT1–OUT2'ye, sol motor OUT3–OUT4'e bağlı. Sağ motor ters döndüğü için kodda IN1 ve IN2 pinleri yer değiştirildi (D8/D7).

## v3.1: Canlı görüntü (ESP32-CAM)

Araca bir ESP32-CAM eklendi. ESP32-CAM Arduino'ya bağlı değil; kendi Wi-Fi'siyle görüntüyü bilgisayara gönderiyor. Araç yine nRF24 kumandasıyla sürülüyor, böylece görüntü takılsa bile kontrol kesilmiyor.

```
Kumanda ──nRF24──> Arduino ──> motorlar
ESP32-CAM ──Wi-Fi──> bilgisayar (tarayıcı)
```

- Kod: ESP32 Arduino paketiyle gelen hazır **CameraWebServer** örneği, üç değişiklikle (kamera modeli, görüntü formatı, Wi-Fi bilgileri). Adım adım anlatım: [`kamera/ESP32-CAM_KURULUM.md`](kamera/ESP32-CAM_KURULUM.md)
- Tam ekran izleme: `kamera/arac_kamera.html` (tarayıcıda açıp F11)
- **Besleme:** ESP32-CAM, L298N'in `+5V` çıkışından (motor pilinden) besleniyor; GND'si de L298N'e bağlı. Wi-Fi'nin ani akım çekişleri böylece Arduino'nun ve nRF24'ün hattına ulaşmıyor.

| L298N | ESP32-CAM |
|---|---|
| +5V | 5V |
| GND | GND |

## Kurulum

1. Arduino IDE → Library Manager → **RF24** (TMRh20) kütüphanesini kurun.
2. Bir Arduino'ya alıcı, diğerine verici kodunu yükleyin.
3. **Yükledikten sonra iki Arduino'ya da reset atın.** nRF24 modülü Arduino'ya kod yüklenirken resetlenmez; temiz bir başlangıç için gereklidir.
4. Serial Monitor'ü **115200 baud** ile açın. Alıcı çıktısı Serial Plotter ile grafik olarak da izlenebilir.

## Klasör yapısı

```
├── v1-komut-modu/        İlk sürüm (butonlarla komut modu)
├── test/
│   ├── verici_test/      Saf bağlantı testi: saniyede ~50 paket, ACK oranı
│   └── alici_test/       Alınan / kaybolan paket sayısı
├── joystick/
│   ├── verici_joystick/  Joystick → -100..+100 değer, kendini toparlayan bağlantı
│   └── alici_joystick/   Failsafe + sağlık kontrolü + Serial Plotter çıktısı
├── buzzer/
│   └── alici_buzzer/     v2.1: X eşiği geçince buzzer (histerezisli)
├── arac/
│   ├── motor_test/       v3.0: Motorları telsizsiz, sırayla döndürür
│   └── arac_alici/       v3.0: Motorlu araç (failsafe, kilit, rampa, korna)
└── kamera/
    ├── ESP32-CAM_KURULUM.md  v3.1: ESP32-CAM adım adım kurulum
    └── arac_kamera.html      v3.1: Tam ekran görüntü sayfası
```

## Test sonuçları

| Test | Sonuç |
|---|---|
| Masa testi (`PA_MIN`, 250 kbps, ~1-2 m) | Saniyede ~48 paket, %100 ACK, 0 kayıp |
| Uzun süreli çalışma | Bağlantı kesintisiz; kopma olduğunda reset gerekmeden kendini toparlıyor |
| Verici powerbank ile, ev içinde en uzak nokta | Bağlantı stabil, buzzer eşikte doğru tepki veriyor |
| Motor testi ve sürüş (v3.0) | Önce tekerlekler havada, sonra yerde; sürüş, failsafe ve kilit beklendiği gibi çalışıyor |
| Canlı görüntülü sürüş (v3.1) | Görüntü Wi-Fi ile geliyor, araç görüntüye bakarak sürülebiliyor. Kamera JPEG desteklemediği için görüntü 240×240 ve takılmalı |

## Hata ayıklama notları

Geliştirme sırasında karşılaşılan ve çözülen sorunlar:

- **"nRF24 cevap vermiyor":** MOSI ve MISO kabloları ters takılmıştı. Modülleri iki Arduino arasında takas ederek sorunun modülde değil kablolarda olduğu bulundu.
- **"can't set com-state" yükleme hatası:** CH340 çipli klon kartlarda sürücünün yeni sürümünden kaynaklanan bilinen bir sorun. Sürücüyü eski sürüme döndürmek çözüyor.
- **Yükleme sonrası tuhaf değerler:** Yeni koddan sonra iki tarafı da resetlemek gerekiyor.
- **Kanal tarayıcıda "Carrier Wave" moduna geçme:** Serial Monitor'ün satır sonu ayarı "No Line Ending" olmalı.
- **Pil paketinden güç gelmemesi (v3):** Pillerin uçlarındaki bant yapışkanı temas sorunu yapıyordu; uçlar alkolle ve silgiyle temizlendi. Seri pil yuvalarında pillerin ters yönlerde takılması gerektiği de unutulmamalı.
- **Bir motorun ters dönmesi (v3):** Motor testinde fark edildi; kodda o motorun IN1/IN2 pinleri yer değiştirildi.
- **ESP32-CAM `Camera init failed with error 0x106` (v3.1):** Kamera JPEG formatını desteklemiyordu. Kamera modelini AI_THINKER yapmak tek başına yetmedi; `pixel_format` da RGB565'e çevrildi. Ayrıntılar `kamera/ESP32-CAM_KURULUM.md`'de.
- **ESP32-CAM'e kod yükleme (v3.1):** Kartta USB girişi olmadığı için Arduino Uno, RESET pini GND'ye bağlanarak USB aracı olarak kullanıldı.

## Sonraki adımlar

- [ ] Kanal taraması ile en sessiz kanalı seçmek
- [x] Araçta motor kontrolü (L298N, v3.0)
- [x] Eşik değerine göre buzzer (v2.1)
- [x] Araçtan canlı görüntü (ESP32-CAM, v3.1)
- [ ] Daha akıcı görüntü: OV2640 kamera ya da Raspberry Pi Zero + kamera
- [ ] Aracın elektroniği için powerbank yerine 18650 + yükseltici
- [ ] L298N yerine TB6612FNG (daha az voltaj kaybı)
- [ ] Bağlantı durumu için LED ve buzzer göstergeleri
- [ ] Telefon uygulamasından USB ile kontrol
- [ ] Uzun menzil için LoRa'ya geçiş
