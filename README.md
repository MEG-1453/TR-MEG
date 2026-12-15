# TR-MEG

![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0078D4)
![Dil](https://img.shields.io/badge/dil-saf%20C%20%2B%20Win32-555555)
![3. parti](https://img.shields.io/badge/3.%20parti%20k%C3%BCt%C3%BCphane-0-brightgreen)
![Ağ](https://img.shields.io/badge/internet%20eri%C5%9Fimi-yok-brightgreen)
![Boyut](https://img.shields.io/badge/boyut-~15%20KB-blue)
![Lisans](https://img.shields.io/badge/lisans-MIT-yellow)

### Ekran görüntüsü ve Türkçe karakter. 15 KB. Sıfır üçüncü parti. Sıfır internet.

Klavye programlarının çoğu her tuşunu dinler. Ekran görüntüsü araçlarının çoğu buluta yükler, hesap ister, arka planda güncelleme kontrol eder. **TR-MEG bunların hiçbirini yapmaz.**

| | |
|---|---|
| 📸 **`Ctrl + Alt + S`** | Ekranda bir alan seç, görüntü **panoya** kopyalansın. Win tuşuna ve Ekran Alıntısı Aracı'na bağlı değildir, her uygulamada ve sitede çalışır. |
| ⌨️ **`Alt + harf`** | ABD (US) klavyede **ç ğ ı ö ş ü / Ç Ğ İ Ö Ş Ü** yaz. |

## 🔒 Neden güvenli?

| | TR-MEG |
|---|---|
| **Üçüncü parti kod** | ❌ Yok. Tek bir `.c` dosyası, yalnızca Windows'un kendi API'si. Microsoft'un C çalışma zamanı bile bağlanmıyor. |
| **İnternet** | ❌ Yok. Ağ kütüphanesi kodda da yok, exe'de de. Güncelleme kontrolü, telemetri ve analitik de yok. |
| **Klavye dinleme** | ❌ Yok. Keylogger tekniği (hook, Raw Input, tuş yoklama) kullanılmıyor. Windows programa yalnızca kayıtlı 13 kısayoldan birine basıldığını söylüyor. |
| **Kayıt / log** | ❌ Yok. Hiçbir tuş, karakter, zaman ya da kullanım bilgisi saklanmıyor. |
| **Ekran görüntüleri** | 🔐 Yalnızca senin panonda. Diske yazılmıyor, ağa gönderilmiyor, Windows bulut panosuna yüklenmesi de engelleniyor. |
| **Yönetici izni** | ❌ İstemiyor. Sistem dosyalarına dokunmuyor. |
| **Kaynak** | ✅ Açık. Tamamı tek dosyada, her bölümü Türkçe yorumlarla anlatılmış. |
| **Kaynak tüketimi** | ✅ ~15 KB exe, boşta birkaç yüz KB RAM, %0 CPU. |

**Bize güvenmek zorunda değilsin, kendin doğrula:** exe'nin kullandığı her DLL'i tek komutla listeleyebilir ([Doğrulama](#doğrulama)) ya da programı kaynaktan kendin derleyebilirsin ([Derleme](#derleme)).

*English: TR-MEG is a tiny Windows 10/11 tray app. Ctrl+Alt+S takes a region screenshot to the clipboard (independent of the Win key and Snipping Tool). Alt+letter types Turkish characters on a US keyboard layout. Pure C/Win32, no CRT, no keyboard hooks, no logging, no network, about 15 KB.*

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

## Kurulum

1. [Releases](../../releases) sayfasından `TR-MEG.exe` dosyasını indir ya da [kaynaktan derle](#derleme).
2. Exe'yi kalıcı bir klasöre koy ve çalıştır. Saatin yanında kırmızı **ş** simgesi belirir.
3. Simgeye sağ tıkla → **Windows açılınca başlat** seçeneğini işaretle.

> İmzasız bir exe olduğu için Windows SmartScreen ilk açılışta uyarı gösterebilir. Güvenmiyorsan kaynaktan kendin derle; tek dosya ve tek komut.

### Tepsi menüsü

- **Windows açılınca başlat:** `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` altına exe yolunu yazar ya da siler. Yönetici izni istemez.
- **Çıkış:** kısayol kayıtlarını ve tepsi simgesini temizleyip kapanır.

Başlangıç kaydı **Görev Yöneticisi (`Ctrl + Shift + Esc`) → Başlangıç uygulamaları** sekmesinde de görünür ve oradan etkinleştirilip devre dışı bırakılabilir. Menüdeki onay kutusu Görev Yöneticisi'ndeki seçimi de okur, ikisi her zaman aynı durumu gösterir.

> **v1.0.0'dan (eski adı "TurkceKarakter") geçenler için:** TR-MEG ilk açılışta eski başlangıç kaydını bulur, siler ve yeni adla yazar. Eski kayıt Görev Yöneticisi'nde devre dışıysa yeni kayıt oluşturulmaz.

## Nasıl çalışır?

- **Kısayollar** yalnızca `RegisterHotKey` ile kaydedilir. Windows programa sadece "kayıtlı kısayola basıldı" (`WM_HOTKEY`) der. Program başka hiçbir tuşu görmez.
- **Ekran görüntüsü:** sanal masaüstü (bütün monitörler) `BitBlt` ile belleğe alınır. Karartılmış kopyası tam ekran bir seçim penceresinde gösterilir. Seçilen alan 24 bit DIB olarak panoya konur. 32 bit verilmez, çünkü bazı programlar alfa kanalı 0 olan görüntüyü saydam sanıp boş yapıştırır.
- **Türkçe karakter:** `SendInput` + `KEYEVENTF_UNICODE` ile gönderilir, bu yöntem klavye düzeninden bağımsızdır.
- **Alt sorunu:** Alt basılıyken gönderilen karakter uygulamada menü kısayolu sanılır. Ayrıca harf tuşu kısayol tarafından yutulduğu için Alt bırakılınca menü çubuğu açılır. Program bu yüzden önce atanmamış bir tuşu (`0xE8`, "menü maskesi") basıp bırakır, sonra Alt'ı mantıksal olarak bırakır, en son karakteri gönderir. Hepsi tek, bölünmez bir `SendInput` çağrısında olur.
- **Boşta hiçbir şey yapmaz:** zamanlayıcı ya da döngü yok. `GetMessage` bir mesaj gelene kadar iş parçacığını uyutur.
- **Tek kopya:** adlandırılmış bir mutex ile aynı anda yalnızca bir kopya çalışır.

Ayrıntılı açıklamalar kaynak kodda Türkçe yorumlar olarak var.

## Derleme

Gereken: Visual Studio 2022 Build Tools, **"C++ ile masaüstü geliştirme"** iş yükü.

```
derle.bat
```

Ya da **x64 Native Tools Command Prompt for VS** içinde:

```
cl /nologo /utf-8 /O1 /GS- /W4 /Zl TR-MEG.c /link /SUBSYSTEM:WINDOWS /ENTRY:Giris /NODEFAULTLIB /MANIFEST:EMBED kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib
```

## Doğrulama

Exe'nin hangi DLL'leri kullandığını gör:

```
dumpbin /imports TR-MEG.exe | findstr /i ".dll"
```

Beklenen çıktı yalnızca şu 5 Windows sistem DLL'idir:

```
KERNEL32.dll
USER32.dll
GDI32.dll
SHELL32.dll
ADVAPI32.dll
```

Listede `WS2_32`, `WINHTTP`, `WININET`, `URLMON` (ağ) ya da `VCRUNTIME`/`MSVCR` (çalışma zamanı) görürsen kurallar bozulmuş demektir. Fonksiyon düzeyinde kontrol için `findstr` olmadan çalıştır: `SetWindowsHookEx`, `GetAsyncKeyState`, `GetKeyState`, `RegisterRawInputDevices`, `CreateFile` ve `WriteFile` listede olmamalı.

## Bilinen sınırlar

- **Bellek:** ekran görüntüsü alınırken geçici olarak ekran başına ~2 × (genişlik × yükseklik × 4) bayt bellek kullanılır (1920×1080 için ~16 MB). Seçim bitince hemen serbest bırakılır.
- **Kopya korumalı videolar** (DRM) ekran görüntüsünde siyah görünür.
- **Pano geçmişi:** Windows'un yerel pano geçmişi (`Win + V`) açıksa, Windows görüntüleri bu bilgisayarda kendi geçmişinde tutar. Bu Windows'un ayarıdır.
- **Art arda iki Türkçe harf** (örneğin "öğ") yazarken arada Alt'ı bırakıp yeniden basmak gerekir. Bu, Alt tuşunun takılı kalmasını önlemek için bilinçli bir seçim: Alt'ın hâlâ basılı olup olmadığını bilmek için klavyeyi izlemek gerekirdi.
- `Ctrl + Alt + S` ve `Alt + C/G/I/O/S/U` diğer uygulamalara ulaşmaz. Başka bir program bunlardan birini önceden almışsa, hangisinin kaydedilemediği bir kez bildirimle gösterilir. Diğerleri çalışmaya devam eder.
- Windows güvenlik gereği, **yönetici olarak çalışan** pencerelere (ör. yönetici terminali) karakter gönderilemez.

## Test listesi

- [ ] `Ctrl + Alt + S` ile alan seç, `Ctrl + V` ile yapıştır. `Esc` ile iptal panoyu değiştirmemeli.
- [ ] Not Defteri, bir tarayıcı, VS Code ve Windows Terminal'de 12 Türkçe karakter kombinasyonunu dene. Alt bırakıldıktan sonra menü açılmamalı.
- [ ] Görev Yöneticisi → Ayrıntılar: CPU 0, bellek birkaç yüz KB.
- [ ] Tepsi menüsünde başlangıç onay kutusunu değiştir ve Görev Yöneticisi → Başlangıç uygulamaları sekmesinde aynı durumu gör.

## Lisans

[MIT](LICENSE)
