# TR-MEG

![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0078D4)
![Dil](https://img.shields.io/badge/dil-saf%20C%20%2B%20Win32-555555)
![3. parti](https://img.shields.io/badge/3.%20parti%20k%C3%BCt%C3%BCphane-0-brightgreen)
![Ağ](https://img.shields.io/badge/internet%20eri%C5%9Fimi-yok-brightgreen)
![Boyut](https://img.shields.io/badge/boyut-~33%20KB-blue)
![Lisans](https://img.shields.io/badge/lisans-MIT-yellow)

### Ekran görüntüsü, Türkçe karakter ve pencere araçları. 33 KB. Sıfır üçüncü parti. Sıfır internet.

Klavye programlarının çoğu her tuşunu dinler. Ekran görüntüsü araçlarının çoğu buluta yükler, hesap ister ve arka planda güncelleme kontrol eder. Pencere yöneticileri çoğu zaman yüzlerce MB'lık paketlerle gelir. **TR-MEG bunların hiçbirini yapmaz.** Her şey bu bilgisayarda kalır.

| | |
|---|---|
| 📸 **`Ctrl + Alt + S`** | Ekranda bir alan seç, görüntü **panoya** kopyalansın. Win tuşuna ya da Ekran Alıntısı Aracı'na bağlı değildir. Her uygulamada ve her sitede çalışır. |
| ⌨️ **`Alt + harf`** | ABD (US) klavyede **ç ğ ı ö ş ü / Ç Ğ İ Ö Ş Ü** yaz. |
| 📌 **`Ctrl + Alt + T`** | Öndeki pencereyi **tuttur**: hep üstte kalır, kenarlığı kırmızı olur. Bir daha basınca bırakır. |
| 👀 **`Ctrl + Alt + G`** | **Göz at:** tutturulan pencereleri geçici olarak en alta indir, altlarındakine bak. Bir daha basınca geri gelirler. |
| 🔎 **`Ctrl + Alt + W`** | **Pencere değiştirici:** açık pencereler listesi. Yazarak ara, `Enter` ile geç. |
| ↕️ **`Ctrl + Alt + ↓ / ↑`** | **Sırayla geçiş:** öndeki pencereyi en alta gönder ve sıradakine geç, ya da en alttakini geri getir. |

Hepsi küçük, klasik bir **kontrol panelinden** tek tek açılıp kapatılabilir. Geniş (ultrawide) ekranda çok sayıda terminal ve tarayıcı penceresiyle çalışırken yerini bulmak, hep görünür tutmak ve aralarında hızla geçmek için tasarlandı.

## 🔒 Neden güvenli?

| | TR-MEG |
|---|---|
| **Üçüncü parti kod** | ❌ Yok. Tek bir `.c` dosyası, yalnızca Windows'un kendi API'si. Microsoft'un C çalışma zamanı bile bağlanmıyor. |
| **İnternet** | ❌ Yok. Ağ kütüphanesi kodda da yok, exe'de de. Güncelleme kontrolü, telemetri ve analitik de yok. |
| **Klavye dinleme** | ❌ Yok. Keylogger tekniği (hook, Raw Input, tuş yoklama) kullanılmıyor. Windows programa yalnızca kayıtlı 18 kısayoldan birine basıldığını söylüyor. |
| **Kayıt / log** | ❌ Yok. Hiçbir tuş, karakter, pencere başlığı, zaman ya da kullanım bilgisi saklanmıyor. Kayıt defterine yalnızca kontrol panelinde değiştirdiğin açık/kapalı ayarları yazılıyor. |
| **Ekran görüntüleri** | 🔐 Yalnızca senin panonda. Diske yazılmıyor, ağa gönderilmiyor, Windows bulut panosuna yüklenmesi de engelleniyor. |
| **Pencere başlıkları** | 🔐 Yalnızca pencere değiştirici ya da kontrol paneli açıkken okunuyor, kapanınca bellekten siliniyor. |
| **Yönetici izni** | ❌ İstemiyor. Sistem dosyalarına dokunmuyor. |
| **Kaynak** | ✅ Açık. Tamamı tek dosyada, her bölümü Türkçe yorumlarla anlatılmış. |
| **Kaynak tüketimi** | ✅ ~33 KB exe, boşta birkaç yüz KB RAM, %0 CPU. |

**Bize güvenmek zorunda değilsin, kendin doğrula:** exe'nin kullandığı her DLL'i tek komutla listeleyebilir ([Doğrulama](#doğrulama)) ya da programı kaynaktan kendin derleyebilirsin ([Derleme](#derleme)).

*English: TR-MEG is a tiny Windows 10/11 tray app. Ctrl+Alt+S takes a region screenshot to the clipboard. Alt+letter types Turkish characters on a US keyboard layout. Ctrl+Alt+T pins a window always-on-top, Ctrl+Alt+G peeks behind pinned windows, Ctrl+Alt+W opens a searchable window switcher and Ctrl+Alt+Down/Up cycles windows. A small classic control panel turns each feature on or off. Pure C/Win32, no CRT, no keyboard hooks, no logging, no network, about 33 KB.*

---

## 📸 Ekran görüntüsü: `Ctrl + Alt + S`

1. `Ctrl + Alt + S`'ye bas. Ekran o anki haliyle donar ve kararır, imleç artı (+) şekline döner.
2. Fareyle bir alan çiz ve bırak. Seçilen alan panoya kopyalanır.
3. İstediğin yere `Ctrl + V` ile yapıştır. Claude Code gibi terminal uygulamalarında `Alt + V` kullanılır.

`Esc`, sağ tık ya da başka pencereye geçmek işlemi iptal eder. Bu durumda pano değişmez. Tüm monitörlerde ve farklı ölçekli (DPI) ekranlarda gerçek piksel çözünürlüğüyle çalışır.

**Gizlilik:** görüntü yalnızca bu bilgisayarın panosuna konur. Diske yazılmaz, ağa gönderilmez. Windows'un "bulut panosu" (cihazlar arası eşitleme) açık olsa bile yüklenmemesi için Microsoft'un `CanUploadToCloudClipboard = 0` işareti eklenir.

## ⌨️ Türkçe karakterler: `Alt + harf`

| Kısayol | Karakter | Kısayol | Karakter |
|---|---|---|---|
| `Alt + C` | ç | `Alt + Shift + C` | Ç |
| `Alt + G` | ğ | `Alt + Shift + G` | Ğ |
| `Alt + I` | ı | `Alt + Shift + I` | İ |
| `Alt + O` | ö | `Alt + Shift + O` | Ö |
| `Alt + S` | ş | `Alt + Shift + S` | Ş |
| `Alt + U` | ü | `Alt + Shift + U` | Ü |

Not Defteri, Word, tarayıcılar, VS Code ve Windows Terminal dahil her uygulamada çalışır.

## 🪟 Pencere araçları

### 📌 Tuttur: `Ctrl + Alt + T`

Öndeki pencere **hep üstte** kalır. Başka pencereye geçsen de onun üstünde durur. Örneğin bir terminali ya da dokümantasyonu tutturup altında kod yazabilirsin.

- Tutturulan pencerenin kenarlığı **kırmızı** olur (Windows 11). Kontrol panelinden kapatılabilir.
- Aynı anda 16 pencereye kadar tutturulabilir. Tepsi simgesinin ipucu kaç pencerenin tutturulduğunu gösterir.
- Aynı kısayol bir daha basılınca pencere bırakılır. TR-MEG kapanırken tutturduğu bütün pencereleri bırakır ve kenarlıklarını eski haline getirir.
- Zaten kendisi "hep üstte" olan pencereler (ör. bazı oynatıcılar) TR-MEG bırakınca da hep üstte kalır.

### 👀 Göz at: `Ctrl + Alt + G`

Tutturulan pencereler geçici olarak normal pencereye döner ve en alta iner. Böylece altlarında kalan pencereyi görebilir ve tıklayabilirsin. Bir daha basınca hepsi yeniden üste çıkar. Göz at açıkken bir pencereyi tutturursan göz at kendiliğinden kapanır.

### 🔎 Pencere değiştirici: `Ctrl + Alt + W`

Ekranın ortasında küçük bir liste açılır. Liste `Alt + Tab`'deki pencereleri en son kullanılandan başlayarak gösterir: **pencere başlığı — program adı**. Tutturulan pencerelerin başında `[T]` yazar.

- Seçim baştan **bir önceki pencerededir**. Bu yüzden `Ctrl + Alt + W`, `Enter` iki pencere arasında gidip gelir.
- **Yazarak ara:** yalnızca başlığında ya da program adında yazdığın metin geçen pencereler kalır (ör. `brave`, `terminal`, `README`). Büyük/küçük harf fark etmez.
- `↑ ↓`, `PgUp`/`PgDn` seçer, `Enter` ya da çift tık o pencereye geçer. Küçültülmüş pencere geri açılır.
- Pencere açıkken `Ctrl + Alt + W` tekrar basılırsa seçim bir aşağı iner.
- `Esc` ya da başka yere tıklamak kapatır.

### ↕️ Sırayla geçiş: `Ctrl + Alt + ↓` / `Ctrl + Alt + ↑`

- **`↓`**: öndeki pencere en alta iner, ondan sonraki pencere öne gelir. Art arda basarak bütün pencereleri sırayla dolaşabilirsin.
- **`↑`**: en alttaki pencere öne gelir. `↓` ile gönderdiğini geri getirmek için kullanılır.
- Küçültülmüş ve "hep üstte" olan pencereler atlanır. Tutturulan pencere `↓` ile alta gönderilmez.

## 🎛️ Kontrol paneli

Tepsideki simgeye **sol tıkla** (ya da sağ tık → **Kontrol paneli**) veya TR-MEG zaten çalışırken `TR-MEG.exe`'yi bir kez daha çalıştır.

- **Özellikler:** her özelliğin onay kutusu, kısayolu ve durumu. Kapalı bir özelliğin kısayolu Windows'a hiç kaydedilmez, yani o tuş başka programlar için tamamen serbest kalır. Kısayolu başka bir program almışsa durumda kırmızıyla **"Başka program kullanıyor"** yazar.
- **Tutturulmuş pencereler:** liste, **Bırak** ve **Tümünü bırak**. Bir satıra çift tıklamak o pencereyi öne getirir.
- **Genel:** kırmızı kenarlık ve **Windows açılınca başlat**.

Klavyeyle de kullanılır: `Tab` denetimler arasında gezer, `Boşluk` onay kutusunu değiştirir, `Esc` paneli kapatır. Panel kapalıyken bellekte yer kaplamaz.

Ayarlar `HKCU\Software\TR-MEG` altında açık/kapalı (`1`/`0`) değerleri olarak tutulur. Yalnızca panelde bir şeyi değiştirdiğinde yazılır. Hiç değiştirmediysen bu anahtar oluşmaz, her şey açık gelir.

## Kurulum

1. [Releases](../../releases) sayfasından `TR-MEG.exe` dosyasını indir ya da [kaynaktan derle](#derleme).
2. Exe'yi kalıcı bir klasöre koy ve çalıştır. Saatin yanında kırmızı **ş** simgesi belirir.
3. Simgeye tıklayıp kontrol panelinde **Windows açılınca başlat** seçeneğini işaretle.

> İmzasız bir exe olduğu için Windows SmartScreen ilk açılışta uyarı gösterebilir. Güvenmiyorsan kaynaktan kendin derle; tek dosya ve tek komut.

### Tepsi simgesi

- **Sol tık:** kontrol paneli.
- **Sağ tık:** Kontrol paneli · Tutturulanların tümünü bırak (tutturulan pencere varsa) · Windows açılınca başlat · Çıkış.
- **Çıkış:** tutturulan pencereleri bırakır, kısayol kayıtlarını ve tepsi simgesini temizleyip kapanır.

**Windows açılınca başlat**, `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` altına exe yolunu yazar ya da siler. Yönetici izni istemez. Bu kayıt **Görev Yöneticisi (`Ctrl + Shift + Esc`) → Başlangıç uygulamaları** sekmesinde de görünür ve oradan etkinleştirilip devre dışı bırakılabilir. Menü ve panel Görev Yöneticisi'ndeki seçimi de okur, hepsi her zaman aynı durumu gösterir.

> **v1.0.0'dan (eski adı "TurkceKarakter") geçenler için:** TR-MEG ilk açılışta eski başlangıç kaydını bulur, siler ve yeni adla yazar. Eski kayıt Görev Yöneticisi'nde devre dışıysa yeni kayıt oluşturulmaz.

## Nasıl çalışır?

- **Kısayollar** yalnızca `RegisterHotKey` ile kaydedilir. Windows programa sadece "kayıtlı kısayola basıldı" (`WM_HOTKEY`) der. Program başka hiçbir tuşu görmez. Pencere değiştiricinin arama kutusu ve kontrol paneli TR-MEG'in kendi pencereleridir, yalnızca onlar öndeyken yazılanı alırlar.
- **Ekran görüntüsü:** sanal masaüstü (bütün monitörler) `BitBlt` ile belleğe alınır. Karartılmış kopyası tam ekran bir seçim penceresinde gösterilir. Seçilen alan 24 bit DIB olarak panoya konur. 32 bit verilmez, çünkü bazı programlar alfa kanalı 0 olan görüntüyü saydam sanıp boş yapıştırır.
- **Türkçe karakter:** `SendInput` + `KEYEVENTF_UNICODE` ile gönderilir. Bu yöntem klavye düzeninden bağımsızdır.
- **Alt sorunu:** Alt basılıyken gönderilen karakter uygulamada menü kısayolu sanılır. Ayrıca harf tuşu kısayol tarafından yutulduğu için Alt bırakılınca menü çubuğu açılır. Program bu yüzden önce atanmamış bir tuşu (`0xE8`, "menü maskesi") basıp bırakır, sonra Alt'ı mantıksal olarak bırakır, en son karakteri gönderir. Hepsi tek, bölünmez bir `SendInput` çağrısında olur.
- **Tuttur / Göz at:** `SetWindowPos(HWND_TOPMOST / HWND_NOTOPMOST)`. Kırmızı kenarlık Windows 11'in `DwmSetWindowAttribute(DWMWA_BORDER_COLOR)` özelliğiyle çizilir. Ekstra pencere ya da zamanlayıcı yoktur. Toplu işlemlerde `SWP_ASYNCWINDOWPOS` kullanılır, böylece donmuş bir program TR-MEG'i bekletemez.
- **Pencere değiştirici:** `EnumWindows` pencereleri en üstteki pencereden başlayarak sıralar, yani en son kullanılan önce gelir. `Alt + Tab`'in kurallarıyla süzülür: görünür, gizlenmemiş (cloaked değil), başlığı olan, görev çubuğunda yer alan pencereler. Başlıklar `GetWindowTextW` ile okunur. Bu, donmuş programlara mesaj göndermez. Program adı `QueryFullProcessImageNameW` ile alınır.
- **Öne getirme:** kısayola basıldığında Windows, kısayolu alan programa öndeki pencereyi değiştirme hakkı verir. TR-MEG bu hakkı yalnızca o an kullanır.
- **Boşta hiçbir şey yapmaz:** zamanlayıcı ya da döngü yok. `GetMessage` bir mesaj gelene kadar iş parçacığını uyutur.
- **Tek kopya:** adlandırılmış bir mutex ile aynı anda yalnızca bir kopya çalışır. İkinci kopya yalnızca çalışan kopyaya "paneli aç" der ve kapanır.

Ayrıntılı açıklamalar kaynak kodda Türkçe yorumlar olarak var.

## Derleme

Gereken: Visual Studio 2022 Build Tools, **"C++ ile masaüstü geliştirme"** iş yükü.

```
derle.bat
```

Ya da **x64 Native Tools Command Prompt for VS** içinde:

```
cl /nologo /utf-8 /O1 /GS- /W4 /Zl TR-MEG.c /link /SUBSYSTEM:WINDOWS /ENTRY:Giris /NODEFAULTLIB /MANIFEST:EMBED kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib dwmapi.lib
```

## Doğrulama

Exe'nin hangi DLL'leri kullandığını gör:

```
dumpbin /imports TR-MEG.exe | findstr /i ".dll"
```

Beklenen çıktı yalnızca şu 6 Windows sistem DLL'idir:

```
KERNEL32.dll
USER32.dll
GDI32.dll
SHELL32.dll
ADVAPI32.dll
dwmapi.dll
```

`dwmapi.dll` Windows'un pencere çizim (Masaüstü Pencere Yöneticisi) kütüphanesidir. Yalnızca kırmızı kenarlık ve gizlenmiş pencereleri ayırt etmek için kullanılır.

Listede `WS2_32`, `WINHTTP`, `WININET`, `URLMON` (ağ) ya da `VCRUNTIME`/`MSVCR` (çalışma zamanı) görürsen kurallar bozulmuş demektir. Fonksiyon düzeyinde kontrol için `findstr` olmadan çalıştır: `SetWindowsHookEx`, `GetAsyncKeyState`, `GetKeyState`, `RegisterRawInputDevices`, `CreateFile` ve `WriteFile` listede olmamalı.

## Bilinen sınırlar

- **Tarayıcı sekmeleri pencere değildir.** Pencere değiştirici ve sırayla geçiş pencereler arasında çalışır. Bir tarayıcı penceresinin içindeki sekmeleri tek tek göremez. Her pencerenin yalnızca o an açık olan sekmesinin başlığı görünür.
- **Yönetici olarak çalışan pencereler** (ör. yönetici terminali) Windows güvenliği gereği tutturulamaz, öne getirilemeyebilir ve onlara karakter gönderilemez. Tutturma başarısız olursa bildirim gösterilir. Bunun yolu TR-MEG'i de yönetici olarak çalıştırmaktır, ama önerilmez.
- **Ekranı kaplayan (büyütülmüş) pencerelerde** Windows 11 kenarlık çizmez, bu yüzden kırmızı kenarlık görünmez. Tutturma yine çalışır.
- **Kırmızı kenarlık** yalnızca Windows 11'de vardır. Windows 10'da tutturma çalışır, renk değişmez.
- **Kısayol çakışmaları:** bazı eski Intel grafik sürücüleri `Ctrl + Alt + ↓ / ↑` ile ekranı döndürür. Türkçe Q gibi AltGr kullanan klavye düzenlerinde Windows `Ctrl + Alt + harf`'i `AltGr + harf` sayar. Bunlardan biri işini bozuyorsa ilgili özelliği kontrol panelinden kapat. Kısayol sana geri döner.
- **Bellek:** ekran görüntüsü alınırken geçici olarak ekran başına ~2 × (genişlik × yükseklik × 4) bayt bellek kullanılır (1920×1080 için ~16 MB, 3440×1440 için ~40 MB). Seçim bitince hemen serbest bırakılır.
- **Kopya korumalı videolar** (DRM) ekran görüntüsünde siyah görünür.
- **Pano geçmişi:** Windows'un yerel pano geçmişi (`Win + V`) açıksa, Windows görüntüleri bu bilgisayarda kendi geçmişinde tutar. Bu Windows'un ayarıdır.
- **Art arda iki Türkçe harf** (örneğin "öğ") yazarken arada Alt'ı bırakıp yeniden basmak gerekir. Bu, Alt tuşunun takılı kalmasını önlemek için bilinçli bir seçim: Alt'ın hâlâ basılı olup olmadığını bilmek için klavyeyi izlemek gerekirdi.
- Kayıtlı kısayollar diğer uygulamalara ulaşmaz. Başka bir program bunlardan birini önceden almışsa, hangisinin kaydedilemediği bir kez bildirimle ve kontrol panelinde gösterilir. Diğerleri çalışmaya devam eder.

## Test listesi

- [ ] `Ctrl + Alt + S` ile alan seç, `Ctrl + V` ile yapıştır. `Esc` ile iptal panoyu değiştirmemeli.
- [ ] Not Defteri, bir tarayıcı, VS Code ve Windows Terminal'de 12 Türkçe karakter kombinasyonunu dene. Alt bırakıldıktan sonra menü açılmamalı.
- [ ] Bir pencereyi `Ctrl + Alt + T` ile tuttur, başka pencereye geç: tutturulan üstte kalmalı, kenarlığı kırmızı olmalı. `Ctrl + Alt + G` ile inmeli ve geri gelmeli. TR-MEG'den çıkınca normale dönmeli.
- [ ] `Ctrl + Alt + W`, `Enter` bir önceki pencereye geçmeli. Bir kelime yazınca liste süzülmeli.
- [ ] `Ctrl + Alt + ↓` sıradaki pencereye geçmeli, `Ctrl + Alt + ↑` alta gidenini geri getirmeli.
- [ ] Kontrol panelinde bir özelliği kapat: kısayolu artık hiçbir şey yapmamalı ve başka programlara ulaşmalı.
- [ ] Görev Yöneticisi → Ayrıntılar: CPU 0, bellek birkaç yüz KB.
- [ ] Panelde başlangıç onay kutusunu değiştir ve Görev Yöneticisi → Başlangıç uygulamaları sekmesinde aynı durumu gör.

## Lisans

[MIT](LICENSE)
