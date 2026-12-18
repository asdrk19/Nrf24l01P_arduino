# ESP32-CAM ile canlı görüntü: adım adım kurulum

Bu rehber, araca takılan ESP32-CAM'in görüntüsünü Wi-Fi üzerinden bilgisayara aktarmayı anlatıyor. ESP32-CAM araçtaki Arduino'ya bağlanmaz; kendi işlemcisi ve Wi-Fi'si olan bağımsız bir karttır. Araç yine nRF24 kumandasıyla sürülür, görüntü ayrı yoldan gelir:

```
Kumanda ──nRF24──> Arduino ──> motorlar
ESP32-CAM ──Wi-Fi──> bilgisayar (tarayıcı)
```

## 1. Gerekenler

- ESP32-CAM (AI-Thinker tipi, USB girişi olmayan çıplak kart)
- Kod yüklemek için: bir Arduino Uno (geçici olarak programlayıcı olarak kullanılır) ya da ESP32-CAM-MB programlama kartı
- 6 jumper kablo
- Evde 2,4 GHz Wi-Fi ağı (ESP32 5 GHz ağlara bağlanamaz)

## 2. Arduino IDE'ye ESP32 desteğini ekleme (bir kerelik)

1. **File → Preferences** → *Additional boards manager URLs* kutusuna ekleyin:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. **Tools → Board → Boards Manager** → `esp32` arayın → **esp32 by Espressif Systems** → **Install**.

## 3. Arduino Uno'yu programlayıcı olarak bağlama

Çıplak ESP32-CAM'de USB girişi yok. Uno'nun üzerindeki USB çipini aracı olarak kullanıyoruz. Toplam 6 kablo:

**Uno'dan ESP32-CAM'e giden 4 kablo**

| Arduino Uno | ESP32-CAM |
|---|---|
| 5V | 5V |
| GND | GND |
| 0 (RX) | U0R |
| 1 (TX) | U0T |

Kablolar ters değil, **düz** bağlanır (RX → U0R, TX → U0T).

**Aynı kartın üstünde iki pini birleştiren 2 köprü kablo**

| Kart | Bağlantı | Neden |
|---|---|---|
| Uno | RESET → GND | Uno'nun kendi işlemcisi devre dışı kalır, sadece USB aracı olarak çalışır |
| ESP32-CAM | IO0 → GND | ESP32-CAM kod alma moduna geçer |

> Uno'nun içindeki kod silinmez. Kablolar çıkarılınca Uno eski koduyla çalışmaya devam eder.
>
> Not: Uno'nun veri hatları 5 V, ESP32 ise 3,3 V ile çalışır. Kısa süreli kod yükleme için yaygın kullanılan bir yöntemdir, ama kalıcı kullanım için 3,3 V'a ayarlı bir USB-TTL çevirici ya da ESP32-CAM-MB kartı daha doğrudur.

## 4. Arduino IDE ayarları

- **Tools → Board → esp32 → AI Thinker ESP32-CAM**
- **Tools → Port** → Uno'nun portu
- **Tools → Upload Speed → 115200** (Uno üzerinden yüklerken daha güvenilir)

## 5. Örnek kodu açma ve üç değişiklik

**File → Examples → ESP32 → Camera → CameraWebServer** örneğini açın ve şu üç değişikliği yapın:

**a) Kamera modeli** (`board_config.h` sekmesi)
Varsayılan olarak açık olan `#define CAMERA_MODEL_...` satırının başına `//` koyun. Bu satırdaki `//`'yi silin:

```cpp
#define CAMERA_MODEL_AI_THINKER
```

**b) Görüntü formatı** (`CameraWebServer.ino`, sadece kameranız JPEG desteklemiyorsa)
Bazı ESP32-CAM'lerle gelen kameralar JPEG formatını desteklemiyor. Bu durumda Serial Monitor'de şu hata çıkar:

```
E (42) camera: Detected camera not supported.
Camera init failed with error 0x106
```

Çözüm: JPEG satırını kapatıp RGB565 satırını açın.

```cpp
//config.pixel_format = PIXFORMAT_JPEG;  // for streaming
config.pixel_format = PIXFORMAT_RGB565; // for face detection/recognition
```

Bu çözümü [Samet1911'in videosunda](https://www.youtube.com/watch?v=UyJsd1ci4IY) bulduk: sadece kamera modelini değiştirmek yetmiyor, formatın da değişmesi gerekiyor.

**c) Wi-Fi bilgileri** (`CameraWebServer.ino`)

```cpp
const char *ssid = "AgAdi";
const char *password = "AgSifresi";
```

## 6. Yükleme

1. IO0–GND köprüsünün takılı olduğundan emin olun.
2. **Upload**'a basın. Ekranda `Connecting...` yazınca ESP32-CAM'in **RST** butonuna bir kez basın.
3. `Hash of data verified` satırlarını görünce yükleme tamamdır.
4. **IO0–GND köprüsünü çıkarın** (diğer kablolar kalabilir).
5. Serial Monitor'ü **115200** baud ile açın ve RST'ye tekrar basın.
6. Ekranda şuna benzer bir satır çıkar:

```
Camera Ready! Use 'http://192.168.1.100' to connect
```

7. İşiniz bitince bütün kabloları ve Uno'daki RESET–GND köprüsünü çıkarın.

## 7. Görüntüyü izleme

- **Ayar sayfası:** `http://IP_ADRESI` → **Start Stream**. Çözünürlük, parlaklık, ayna/çevirme (H-Mirror, V-Flip) gibi ayarlar buradadır.
- **Sadece görüntü:** `http://IP_ADRESI:81/stream`
- **Tam ekran:** Bu klasördeki `arac_kamera.html` dosyasını tarayıcıda açıp **F11**'e basın. IP adresi değişirse dosyadaki adresi güncelleyin.

## 8. Akıcılığı artırma

Kamera JPEG desteklemediğinde ESP32 her kareyi kendisi JPEG'e çevirir; bu da görüntüyü yavaşlatır.

1. **Çözünürlüğü düşürün:** Ayar sayfasında QVGA (320×240) ya da daha küçüğü.
2. **Çözünürlüğü kalıcı yapın:** `CameraWebServer.ino`'da `FRAMESIZE_240X240` geçen yeri istediğiniz değerle (`FRAMESIZE_QVGA`, `FRAMESIZE_VGA`) değiştirin. Ayar sayfasındaki seçim yeniden başlatınca sıfırlanır.
3. **JPEG kalitesini düşürün:** `app_httpd.cpp`'de `frame2jpg(fb, 80, ...)` satırlarındaki `80`'i `40` yapın.
4. **Görüş alanı dar görünüyorsa:** 240×240 kare formatta kenarlar kırpılır; daha büyük ve 4:3 bir çözünürlük deneyin. Kalıcı çözüm geniş açılı bir kamera.
5. **Kalıcı çözüm:** JPEG'i donanımda yapan **OV2640** kamera kullanmak. O zaman `pixel_format` yeniden JPEG yapılabilir.

## 9. Araçta besleme

ESP32-CAM Wi-Fi yayını sırasında anlık olarak 400 mA'in üstüne çıkabilir. Arduino ve nRF24 ile aynı 5 V hattından beslenirse hem kendisi resetlenebilir hem de nRF24 bağlantısını bozabilir. Bu yüzden motor pilinden, L298N'in kendi 5 V regülatöründen besleniyor:

| L298N | ESP32-CAM |
|---|---|
| +5V terminali (5V jumper'ı takılıyken çıkıştır) | 5V |
| GND | GND |

- ESP32-CAM'in GND'si L298N'e bağlanır, Arduino'ya değil. Akım kaynağına en kısa yoldan döner, Wi-Fi'nin akım dalgalanmaları Arduino'nun GND'sine ve nRF24'e taşınmaz (yıldız bağlantı).
- **3V3 pinine 5 V vermeyin**, kart yanar.
- ESP32-CAM'in 5V ve GND pinleri arasına 470–1000 µF bir kondansatör koymak ani akım çekişlerini yumuşatır.

## 10. Sık karşılaşılan hatalar

| Mesaj / durum | Sebep | Çözüm |
|---|---|---|
| Yüklemeden sonra Serial Monitor boş | IO0 hâlâ GND'ye bağlı | IO0–GND'yi çıkarıp RST'ye basın |
| `Failed to connect` | Kod alma modunda değil | IO0–GND takılı mı bakın, `Connecting...` sırasında RST'ye basın, kabloları kontrol edin |
| `Detected camera not supported` / `0x106` | Kamera JPEG desteklemiyor | 5b adımı |
| `Camera init failed` (başka kod) | Şerit kablo oturmamış / model yanlış | Şeridi yeniden takın, AI_THINKER seçili mi bakın |
| `Brownout detector was triggered` | Besleme yetmiyor | Daha güçlü 5 V kaynak, kısa ve kalın kablo, kondansatör |
| Sadece `....` akıyor | Wi-Fi'ye bağlanamıyor | Ağ adı/şifre, ağın 2,4 GHz olması |
| Kart çok ısınıyor | Wi-Fi + yazılımsal JPEG dönüşümü | Çözünürlüğü ve JPEG kalitesini düşürün, kartı kapalı kutuya koymayın |

## İsteğe bağlı: harici anten

Kartın üzerindeki IPEX soketine harici 2,4 GHz anten takılabilir, ama sinyalin hangi antene gideceğini soketin yanındaki 0 Ω'luk küçük bir direnç belirler. Harici antenin çalışması için bu direncin dahili anten tarafından IPEX tarafına taşınması gerekir. Parça çok küçük olduğu için ince uçlu havya ve dikkat ister; iki anteni aynı anda bağlamayın.
