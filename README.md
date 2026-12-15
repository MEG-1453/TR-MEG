# Türkçe Karakter

ABD (US) klavye düzeninde **Alt + harf** ile Türkçe karakter yazan, ayrıca **Ctrl + Alt + S** ile alan seçerek ekran görüntüsü alan, çok küçük bir Windows tepsi programı.

- **Saf C + Win32 API.** Hiçbir üçüncü parti kütüphane yok. Microsoft'un C çalışma zamanı (CRT) bile bağlanmıyor.
- **~15 KB exe, boşta ~100–400 KB RAM, %0 CPU.**
- **Klavye dinlemez, kayıt tutmaz, internete bağlanmaz.** Bunu aşağıdaki [Doğrulama](#doğrulama) adımlarıyla kendin kontrol edebilirsin.

*English summary: a tiny tray app for Windows 10/11 that types Turkish characters with Alt+letter on a US keyboard layout and takes region screenshots to the clipboard with Ctrl+Alt+S. Pure C/Win32, no CRT, no keyboard hooks, no logging, no network. About 15 KB.*

---

## Kısayollar

| Kısayol | Karakter | Kısayol | Karakter |
|---|---|---|---|
| `Alt + C` | ç | `Alt + Shift + C` | Ç |
| `Alt + G` | ğ | `Alt + Shift + G` | Ğ |
| `Alt + I` | ı | `Alt + Shift + I` | İ |
| `Alt + O` | ö | `Alt + Shift + O` | Ö |
| `Alt + S` | ş | `Alt + Shift + S` | Ş |
| `Alt + U` | ü | `Alt + Shift + U` | Ü |

**`Ctrl + Alt + S`: ekran görüntüsü.** Ekran donar ve kararır. Fareyle bir alan çizersin, o alan **panoya** kopyalanır. `Esc`, sağ tık ya da başka pencereye geçmek işlemi iptal eder. Win tuşuna ve Windows'un Ekran Alıntısı Aracı'na bağlı değildir, tüm monitörlerde çalışır.

Karakterler Not Defteri, Word, tarayıcılar, VS Code ve Windows Terminal dahil her uygulamada yazılır.

## Kurulum

1. [Releases](../../releases) sayfasından `TurkceKarakter.exe` dosyasını indir ya da [kaynaktan derle](#derleme).
2. Exe'yi kalıcı bir klasöre koy ve çalıştır. Saatin yanında kırmızı **ş** simgesi belirir.
3. Simgeye sağ tıkla → **Windows açılınca başlat** seçeneğini işaretle.

> İmzasız bir exe olduğu için Windows SmartScreen ilk açılışta uyarı gösterebilir. Güvenmiyorsan kaynaktan kendin derle; tek dosya ve tek komut.

### Tepsi menüsü

- **Windows açılınca başlat:** `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` altına exe yolunu yazar ya da siler. Yönetici izni istemez.
- **Çıkış:** kısayol kayıtlarını ve tepsi simgesini temizleyip kapanır.

Başlangıç kaydı **Görev Yöneticisi (`Ctrl + Shift + Esc`) → Başlangıç uygulamaları** sekmesinde de görünür ve oradan etkinleştirilip devre dışı bırakılabilir. Menüdeki onay kutusu Görev Yöneticisi'ndeki seçimi de okur, ikisi her zaman aynı durumu gösterir.

## Nasıl çalışır?

- **Kısayollar** yalnızca `RegisterHotKey` ile kaydedilir. Windows programa sadece "kayıtlı kısayola basıldı" (`WM_HOTKEY`) der. Program başka hiçbir tuşu görmez.
- **Karakter** `SendInput` + `KEYEVENTF_UNICODE` ile gönderilir, bu yöntem klavye düzeninden bağımsızdır.
- **Alt sorunu:** Alt basılıyken gönderilen karakter uygulamada menü kısayolu sanılır. Ayrıca harf tuşu kısayol tarafından yutulduğu için Alt bırakılınca menü çubuğu açılır. Program bu yüzden önce atanmamış bir tuşu (`0xE8`, "menü maskesi") basıp bırakır, sonra Alt'ı mantıksal olarak bırakır, en son karakteri gönderir. Hepsi tek, bölünmez bir `SendInput` çağrısında olur. Ayrıntılı açıklama kaynak kodda.
- **Ekran görüntüsü:** ekran `BitBlt` ile belleğe alınır, seçilen alan 24 bit DIB olarak panoya konur. Diske hiçbir şey yazılmaz.
- **Boşta hiçbir şey yapmaz:** zamanlayıcı ya da döngü yok. `GetMessage` bir mesaj gelene kadar iş parçacığını uyutur.
- **Tek kopya:** adlandırılmış bir mutex ile aynı anda yalnızca bir kopya çalışır.

## Derleme

Gereken: Visual Studio 2022 Build Tools, **"C++ ile masaüstü geliştirme"** iş yükü.

```
derle.bat
```

Ya da **x64 Native Tools Command Prompt for VS** içinde:

```
cl /nologo /utf-8 /O1 /GS- /W4 /Zl TurkceKarakter.c /link /SUBSYSTEM:WINDOWS /ENTRY:Giris /NODEFAULTLIB /MANIFEST:EMBED kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib
```

## Doğrulama

Exe'nin hangi DLL'leri kullandığını gör:

```
dumpbin /imports TurkceKarakter.exe | findstr /i ".dll"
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

- **Art arda iki Türkçe harf** (örneğin "öğ") yazarken arada Alt'ı bırakıp yeniden basmak gerekir. Bu, Alt tuşunun takılı kalmasını önlemek için bilinçli bir seçim: Alt'ın hâlâ basılı olup olmadığını bilmek için klavyeyi izlemek gerekirdi.
- `Alt + C/G/I/O/S/U` ve `Ctrl + Alt + S` kısayolları diğer uygulamalara ulaşmaz. Başka bir program bunlardan birini önceden almışsa, hangisinin kaydedilemediği bir kez bildirimle gösterilir. Diğerleri çalışmaya devam eder.
- Windows güvenlik gereği, **yönetici olarak çalışan** pencerelere (ör. yönetici terminali) karakter gönderilemez.
- Ekran görüntüsü sırasında geçici olarak ekran başına ~2 × (genişlik × yükseklik × 4) bayt bellek kullanılır (1920×1080 için ~16 MB). Seçim bitince serbest bırakılır.
- Windows'un pano geçmişi (`Win + V`) açıksa, Windows görüntüleri kendi geçmişinde tutar. Bu Windows'un ayarıdır.
- Kopya korumalı videolar (DRM) ekran görüntüsünde siyah görünür.

## Test listesi

- [ ] Not Defteri, bir tarayıcı, VS Code ve Windows Terminal'de 12 kombinasyonu dene. Alt bırakıldıktan sonra menü açılmamalı.
- [ ] `Ctrl + Alt + S` ile alan seç, `Ctrl + V` ile yapıştır. `Esc` ile iptal panoyu değiştirmemeli.
- [ ] Görev Yöneticisi → Ayrıntılar: CPU 0, bellek birkaç yüz KB.
- [ ] Tepsi menüsünde başlangıç onay kutusunu değiştir ve Görev Yöneticisi → Başlangıç uygulamaları sekmesinde aynı durumu gör.

## Lisans

[MIT](LICENSE)
