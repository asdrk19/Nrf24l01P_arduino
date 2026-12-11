# nRF24L01+ ile Arduino RC Kumanda

Joystick'li bir kumandadan nRF24L01+ modülleriyle kablosuz kontrol. Proje iki aşamadan oluşuyor: bağlantısı kararsız olan ilk deneme (**v1**) ve sorunların tek tek bulunup çözüldüğü yeniden yazım (**v2**).

![RC araç ve kumanda (v1)](v1-komut-modu/rc_kumanda_arac.jpg)

## Sürümler

| Sürüm | Klasör | İçerik |
|---|---|---|
| v1.0 | `v1-komut-modu/` | Butonlarla komut kaydedip sonra oynatan ilk sürüm |
| v2.0 | `test/`, `joystick/` | Sürekli durum gönderen, failsafe'li ve kendini toparlayan bağlantı + joystick |
| v2.1 | `buzzer/` | Alıcıda eşik kontrolü: X belirli bir değeri geçince buzzer çalar |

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
└── joystick/
    ├── verici_joystick/  Joystick → -100..+100 değer, kendini toparlayan bağlantı
    └── alici_joystick/   Failsafe + sağlık kontrolü + Serial Plotter çıktısı
└── buzzer/
    └── alici_buzzer/     v2.1: X eşiği geçince buzzer (histerezisli)
```

## Test sonuçları

| Test | Sonuç |
|---|---|
| Masa testi (`PA_MIN`, 250 kbps, ~1-2 m) | Saniyede ~48 paket, %100 ACK, 0 kayıp |
| Uzun süreli çalışma | Bağlantı kesintisiz; kopma olduğunda reset gerekmeden kendini toparlıyor |
| Verici powerbank ile, ev içinde en uzak nokta | Bağlantı stabil, buzzer eşikte doğru tepki veriyor |

## Hata ayıklama notları

Geliştirme sırasında karşılaşılan ve çözülen sorunlar:

- **"nRF24 cevap vermiyor":** MOSI ve MISO kabloları ters takılmıştı. Modülleri iki Arduino arasında takas ederek sorunun modülde değil kablolarda olduğu bulundu.
- **"can't set com-state" yükleme hatası:** CH340 çipli klon kartlarda sürücünün yeni sürümünden kaynaklanan bilinen bir sorun. Sürücüyü eski sürüme döndürmek çözüyor.
- **Yükleme sonrası tuhaf değerler:** Yeni koddan sonra iki tarafı da resetlemek gerekiyor.
- **Kanal tarayıcıda "Carrier Wave" moduna geçme:** Serial Monitor'ün satır sonu ayarı "No Line Ending" olmalı.

## Sonraki adımlar

- [ ] Kanal taraması ile en sessiz kanalı seçmek
- [ ] Araçta motor kontrolü (L298N, tank sürüşü)
- [x] Eşik değerine göre buzzer (v2.1)
- [ ] Bağlantı durumu için LED ve buzzer göstergeleri
- [ ] Telefon uygulamasından USB ile kontrol
- [ ] Uzun menzil için LoRa'ya geçiş
