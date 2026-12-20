/*
 * TR-MEG.c
 * ----------------------------------------------------------------------------
 * Küçük bir Windows tepsi aracı:
 *   1) Ctrl + Alt + S ile alan seçerek ekran görüntüsü alır (yalnızca panoya).
 *   2) ABD (US) klavye düzeninde Alt + harf ile Türkçe karakter yazar.
 *   3) Pencere araçları:
 *        Ctrl + Alt + T        öndeki pencereyi tuttur / bırak (hep üstte)
 *        Ctrl + Alt + G        göz at: tutturulanları geçici olarak alta indir
 *        Ctrl + Alt + W        pencere değiştirici (yazarak arama)
 *        Ctrl + Alt + Aşağı    öndeki pencereyi alta gönder, sıradakine geç
 *        Ctrl + Alt + Yukarı   en alttaki pencereyi öne getir
 *   4) Klasik bir kontrol paneli: her özellik açılıp kapatılabilir
 *      (tepsi simgesine sol tık ya da exe'yi ikinci kez çalıştırmak).
 *
 *   Alt + C = ç    Alt + Shift + C = Ç
 *   Alt + G = ğ    Alt + Shift + G = Ğ
 *   Alt + I = ı    Alt + Shift + I = İ
 *   Alt + O = ö    Alt + Shift + O = Ö
 *   Alt + S = ş    Alt + Shift + S = Ş
 *   Alt + U = ü    Alt + Shift + U = Ü
 *
 *   Ctrl + Alt + S = ekran görüntüsü: ekran donar ve kararır, fareyle bir alan
 *                    seçilir, seçilen alan panoya kopyalanır (Esc/sağ tık =
 *                    iptal). Win tuşuna ve Ekran Alıntısı Aracı'na bağlı değildir.
 *                    Görüntü diske YAZILMAZ, yalnızca panoya konur.
 *
 * TASARIM KURALLARI
 *   - Saf C + yalnızca Win32 API. C çalışma zamanı (CRT) bile bağlanmaz
 *     (/NODEFAULTLIB); bu yüzden exe yalnızca Windows'un kendi DLL'lerini
 *     içe aktarır: kernel32, user32, gdi32, shell32, advapi32, dwmapi.
 *   - Klavye DİNLENMEZ. Hook, Raw Input veya GetAsyncKeyState yoktur. Program
 *     yalnızca RegisterHotKey ile kaydettiği 18 kombinasyondan haberdar olur;
 *     Windows ona sadece "şu kısayola basıldı" (WM_HOTKEY) mesajı gönderir.
 *   - Hiçbir tuş, karakter, pencere başlığı ya da kullanım bilgisi
 *     kaydedilmez; log yoktur, ağ kodu yoktur. Kayıt defterine yalnızca
 *     kullanıcının kontrol panelinde değiştirdiği açık/kapalı ayarları yazılır
 *     (HKCU\Software\TR-MEG).
 *   - Tek pencere bildirimi: yalnızca tutturulmuş pencere varken Windows'tan
 *     "öndeki pencere değişti" bildirimi alınır (SetWinEventHook,
 *     EVENT_SYSTEM_FOREGROUND), çünkü bazı programlar (ör. Windows Terminal)
 *     odak değişince kenarlık rengimizi siler. Bildirimde yalnızca pencere
 *     tanıtıcısı gelir: tuş, başlık, içerik yok; hiçbir şey saklanmaz.
 *   - Görünür pencere, sürekli zamanlayıcı ve meşgul döngü yoktur: GetMessage
 *     mesaj gelene kadar iş parçacığını uyutur, boşta CPU %0'dır.
 *
 * Derleme (x64 Native Tools Command Prompt for VS):
 *   cl /nologo /utf-8 /O1 /GS- /W4 /Zl TR-MEG.c /link /SUBSYSTEM:WINDOWS /ENTRY:Giris /NODEFAULTLIB /MANIFEST:EMBED kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib dwmapi.lib
 * ----------------------------------------------------------------------------
 */

#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <intrin.h>

/* Eski SDK'larda tanımlı olmayabilecek DWM sabitleri (Windows 11, 22000+). */
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR  34
#endif
#ifndef DWMWA_COLOR_DEFAULT
#define DWMWA_COLOR_DEFAULT 0xFFFFFFFF
#endif

/* ============================================================================
 * 1) CRT'SİZ ÇALIŞMA İÇİN GEREKEN İKİ YARDIMCI
 * ----------------------------------------------------------------------------
 * CRT bağlanmadığı için derleyicinin yapı sıfırlama/kopyalama sırasında
 * kendiliğinden çağırabileceği memset ve memcpy'yi biz sağlıyoruz.
 * __stosb / __movsb tek bir "rep stosb / rep movsb" komutuna dönüşen derleyici
 * yerleşikleridir (intrinsic); kütüphane değildir.
 * ========================================================================== */
#pragma function(memset)
void * __cdecl memset(void *hedef, int deger, size_t adet)
{
    __stosb((unsigned char *)hedef, (unsigned char)deger, adet);
    return hedef;
}

#pragma function(memcpy)
void * __cdecl memcpy(void *hedef, const void *kaynak, size_t adet)
{
    __movsb((unsigned char *)hedef, (const unsigned char *)kaynak, adet);
    return hedef;
}

/* ============================================================================
 * 2) SABİTLER
 * ========================================================================== */
#define UYGULAMA_ADI        L"TR-MEG"
#define PENCERE_SINIFI      L"TR-MEG_GizliPencere"
/* "Local\" öneki: mutex yalnızca bu kullanıcı oturumunda geçerlidir. */
#define MUTEX_ADI           L"Local\\TR-MEG_TekKopya_Mutex"
/* v1.0.0'daki eski ad: başlangıç kaydı bu adla duruyorsa yeni ada taşınır. */
#define ESKI_AD             L"TurkceKarakter"

#define RUN_ANAHTARI        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
/* Görev Yöneticisi > Başlangıç uygulamaları sekmesinde "Devre dışı bırak"
 * dendiğinde Windows bu anahtara, aynı ada sahip ikili (binary) bir değer
 * yazar. İlk baytın en düşük biti 1 ise (ör. 0x03) giriş devre dışıdır. */
#define ONAY_ANAHTARI       L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run"

#define WM_TEPSI            (WM_APP + 1)   /* tepsi simgesi geri çağrı mesajı      */
#define WM_ZATEN_CALISIYOR  (WM_APP + 2)   /* ikinci kopya açılmaya çalışınca       */
#define TEPSI_ID            1
#define KMT_BASLANGIC       100            /* menü: Windows açılınca başlat         */
#define KMT_CIKIS           101            /* menü: Çıkış                           */

#define SECIM_SINIFI        L"TR-MEG_EkranSecimi"
#define DEGISTIRICI_SINIFI  L"TR-MEG_PencereDegistirici"
#define WM_DEG_GEC          (WM_APP + 3)   /* değiştirici: seçili pencereye geç     */
#define PANEL_SINIFI        L"TR-MEG_KontrolPaneli"
#define SURUM               L"1.2.0"
#define KMT_PANEL           102            /* menü: Kontrol paneli                  */
#define KMT_TUMUNU_BIRAK    103            /* menü: Tümünü bırak                    */

/* Kullanıcının açıp kapattığı özellik ayarları burada DWORD olarak durur.
 * Yalnızca kullanıcı bir ayarı değiştirdiğinde yazılır; kullanım verisi değildir. */
#define AYAR_ANAHTARI       L"Software\\TR-MEG"

/* "Menü maskeleme" tuşu: 0xE8 Windows'ta hiçbir tuşa atanmamış sanal tuş
 * kodudur. Uygulamalar onu tanımaz, karakter üretmez, kısayol tetiklemez.
 * Nerede ve neden kullanıldığı KarakterGonder() içinde anlatılıyor. */
#define MASKE_TUSU          0xE8

/* ============================================================================
 * 3) ÖZELLİKLER VE KISAYOL TABLOSU
 * ----------------------------------------------------------------------------
 * Program birkaç bağımsız özellikten oluşur. Her özellik kontrol panelinden
 * açılıp kapatılabilir; kapalı bir özelliğin kısayolları Windows'a hiç
 * kaydedilmez (o tuşlar diğer programlara serbest kalır).
 *
 * Kısayol tablosundaki her satır: değiştiriciler, tuş, ait olduğu özellik,
 * yapılacak işlem, (Türkçe karakterler için) gönderilecek karakter ve
 * kullanıcıya gösterilecek ad. Kısayol kimliği (id) = tablodaki sıra + 1.
 * ========================================================================== */
typedef enum {
    OZ_EKRAN,           /* Ctrl+Alt+S: ekran görüntüsü           */
    OZ_TURKCE,          /* Alt+harf: Türkçe karakterler          */
    OZ_TUTTUR,          /* Ctrl+Alt+T: pencereyi hep üstte tut    */
    OZ_GOZAT,           /* Ctrl+Alt+G: tutturulanları geçici indir */
    OZ_DEGISTIRICI,     /* Ctrl+Alt+W: pencere değiştirici        */
    OZ_SIRALI,          /* Ctrl+Alt+Aşağı/Yukarı: sırayla geçiş   */
    OZ_SAYISI
} OZELLIK;

typedef enum {
    IS_KARAKTER, IS_EKRAN, IS_TUTTUR, IS_GOZAT, IS_DEGISTIRICI, IS_ASAGI, IS_YUKARI
} ISLEM;

typedef struct {
    const WCHAR *ad;        /* panelde görünen ad                      */
    const WCHAR *kisayol;   /* panelde görünen kısayol                 */
    const WCHAR *ayar;      /* HKCU\Software\TR-MEG altındaki değer adı */
} OZELLIK_BILGI;

static const OZELLIK_BILGI g_ozellikler[OZ_SAYISI] = {
    { L"Ekran görüntüsü (alan seç, panoya kopyala)", L"Ctrl+Alt+S",        L"EkranGoruntusu"     },
    { L"Türkçe karakterler (ç ğ ı ö ş ü)",           L"Alt + C G I O S U", L"TurkceKarakter"     },
    { L"Pencereyi tuttur / bırak (hep üstte)",        L"Ctrl+Alt+T",        L"Tuttur"             },
    { L"Göz at (tutturulanları geçici indir)",        L"Ctrl+Alt+G",        L"GozAt"              },
    { L"Pencere değiştirici (listeden seç)",          L"Ctrl+Alt+W",        L"PencereDegistirici" },
    { L"Sırayla geçiş (alttaki pencereye)",           L"Ctrl+Alt+Aşağı/Yukarı", L"SiraylaGecis"   },
};

typedef struct {
    UINT         degistirici;   /* MOD_ALT / MOD_CONTROL / MOD_SHIFT birleşimi */
    UINT         tus;
    int          ozellik;
    int          islem;
    WCHAR        karakter;
    const WCHAR *ad;
} KISAYOL;

#define CA (MOD_CONTROL | MOD_ALT)
#define AS (MOD_ALT | MOD_SHIFT)
static const KISAYOL g_kisayollar[] = {
    { CA,      'S', OZ_EKRAN,  IS_EKRAN,    0,      L"Ctrl+Alt+S"  },
    { MOD_ALT, 'C', OZ_TURKCE, IS_KARAKTER, 0x00E7, L"Alt+C"       },  /* ç */
    { AS,      'C', OZ_TURKCE, IS_KARAKTER, 0x00C7, L"Alt+Shift+C" },  /* Ç */
    { MOD_ALT, 'G', OZ_TURKCE, IS_KARAKTER, 0x011F, L"Alt+G"       },  /* ğ */
    { AS,      'G', OZ_TURKCE, IS_KARAKTER, 0x011E, L"Alt+Shift+G" },  /* Ğ */
    { MOD_ALT, 'I', OZ_TURKCE, IS_KARAKTER, 0x0131, L"Alt+I"       },  /* ı */
    { AS,      'I', OZ_TURKCE, IS_KARAKTER, 0x0130, L"Alt+Shift+I" },  /* İ */
    { MOD_ALT, 'O', OZ_TURKCE, IS_KARAKTER, 0x00F6, L"Alt+O"       },  /* ö */
    { AS,      'O', OZ_TURKCE, IS_KARAKTER, 0x00D6, L"Alt+Shift+O" },  /* Ö */
    { MOD_ALT, 'S', OZ_TURKCE, IS_KARAKTER, 0x015F, L"Alt+S"       },  /* ş */
    { AS,      'S', OZ_TURKCE, IS_KARAKTER, 0x015E, L"Alt+Shift+S" },  /* Ş */
    { MOD_ALT, 'U', OZ_TURKCE, IS_KARAKTER, 0x00FC, L"Alt+U"       },  /* ü */
    { AS,      'U', OZ_TURKCE, IS_KARAKTER, 0x00DC, L"Alt+Shift+U" },  /* Ü */
    { CA,      'T', OZ_TUTTUR, IS_TUTTUR,   0,      L"Ctrl+Alt+T"  },
    { CA,      'G', OZ_GOZAT,  IS_GOZAT,    0,      L"Ctrl+Alt+G"  },
    { CA,      'W',     OZ_DEGISTIRICI, IS_DEGISTIRICI, 0, L"Ctrl+Alt+W"     },
    { CA,      VK_DOWN, OZ_SIRALI,      IS_ASAGI,       0, L"Ctrl+Alt+Aşağı" },
    { CA,      VK_UP,   OZ_SIRALI,      IS_YUKARI,      0, L"Ctrl+Alt+Yukarı" },
};
#undef CA
#undef AS
#define KISAYOL_SAYISI ((int)(sizeof(g_kisayollar) / sizeof(g_kisayollar[0])))

/* ============================================================================
 * 4) GENEL DURUM
 * ----------------------------------------------------------------------------
 * Yalnızca çalışma için gereken durum tutulur. Tuş, karakter, zaman veya
 * kullanım bilgisi hiçbir yerde saklanmaz.
 * ========================================================================== */
static HWND  g_pencere;
static HICON g_ikon;
static BOOL  g_ikonBizim;                    /* ikonu biz mi oluşturduk?        */
static UINT  g_taskbarCreated;               /* Gezgin yeniden başlayınca gelir */
static BOOL  g_kayitli[KISAYOL_SAYISI];      /* hangi kısayol kaydedilebildi    */
static BOOL  g_ozellikAcik[OZ_SAYISI];       /* kontrol panelindeki açık/kapalı */
static BOOL  g_cerceveAcik;                  /* tutturulan pencereye yeşil çerçeve */
static HWINEVENTHOOK g_onPlanBildirimi;      /* yalnızca tutturulan varken açık */
static int   g_renkTekrari;                  /* pencere değişiminden sonra kalan yenileme */
static BOOL  g_balonBekliyor;                /* hata balonu henüz gösterilmedi  */
static WCHAR g_balonMetni[256];
static BOOL  g_yolGecerli;                   /* exe yolu okunabildi mi          */

/* Tutturulmuş pencereler: yalnızca pencere tanıtıcısı (HWND) tutulur;
 * pencerenin içeriği, başlığı ya da sahibi saklanmaz. */
#define TUTTURMA_EN_FAZLA   16
typedef struct {
    HWND pencere;
    BOOL zatenUstteydi;      /* biz tutturmadan önce de "hep üstte" miydi? */
} TUTTURULAN;
static TUTTURULAN g_tutturulan[TUTTURMA_EN_FAZLA];
static int        g_tutturulanSayisi;
static BOOL       g_gozAtAcik;               /* tutturulanlar şu an geçici olarak aşağıda mı */

static void MetinEkle(WCHAR *hedef, int kapasite, const WCHAR *ek);   /* bölüm 8  */
static void PanelYenile(void);                                        /* bölüm 15 */
static void PanelAc(void);                                            /* bölüm 15 */
static void TumunuBirak(void);                                        /* bölüm 12 */
static WCHAR g_runDegeri[MAX_PATH * 2 + 4];  /* "C:\...\TR-MEG.exe"             */

/* ============================================================================
 * 5) KARAKTER GÖNDERME
 * ----------------------------------------------------------------------------
 * SORUN: WM_HOTKEY geldiğinde kullanıcı Alt'ı hâlâ basılı tutuyor. Bu durumda
 *   (a) Alt basılıyken gönderilen karakter uygulamaya WM_SYSCHAR olarak gider;
 *       uygulama bunu menü kısayolu (mnemonic) sanar, bip sesi çıkarır ya da
 *       bir menü açar, karakter yazılmaz. VS Code / tarayıcılar da onu Alt+x
 *       kısayolu olarak yorumlayabilir.
 *   (b) Harf tuşunu RegisterHotKey "yuttuğu" için uygulama yalnızca "Alt
 *       basıldı ... Alt bırakıldı" görür. Arada başka tuş görmediğinden, Alt
 *       bırakılınca menü çubuğunu etkinleştirir (Not Defteri, Word, VS Code).
 *
 * ÇÖZÜM (tek ve bölünmez bir SendInput çağrısı ile, sırasıyla):
 *   1. Atanmamış 0xE8 tuşuna bas-bırak ("menü maskeleme"). Uygulama artık
 *      "Alt ile birlikte başka bir tuşa basıldı" görür; Alt bırakıldığında
 *      menü AÇILMAZ. 0xE8 hiçbir karakter ya da kısayol üretmez.
 *   2. Sol ve sağ Alt için "bırakıldı" olayı gönder. Böylece Alt mantıksal
 *      olarak kalkar ve karakter WM_SYSCHAR değil normal WM_CHAR olarak gider.
 *   3. Karakteri KEYEVENTF_UNICODE ile gönder. Bu yöntem klavye düzeninden
 *      bağımsızdır; Shift basılı olsa bile karakter değişmez.
 *
 * NEDEN "Alt'ın bırakılmasını BEKLEMİYORUZ"? Beklemek için klavyeyi izlemek
 * (hook ya da GetAsyncKeyState yoklaması) gerekirdi; bu kurallara aykırı.
 *
 * NEDEN Alt'ı sonra TEKRAR BASILI HALE GETİRMİYORUZ? Kullanıcı Alt'ı o anda
 * çoktan bırakmışsa Alt "takılı" kalır ve sonraki her harf Alt+harf olur.
 * Bunu bilmek için yine klavye durumunu okumak gerekirdi. Takılı tuş riskini
 * sıfırlamak için Alt'ı bırakılmış bırakıyoruz. Bedeli: iki Türkçe karakteri
 * art arda yazarken (ör. "öğ") Alt'ı bırakıp yeniden basmak gerekir.
 *
 * Gereksiz "bırakıldı" olayları (ör. basılı olmayan sağ Alt için) zararsızdır;
 * Windows bu durumda tuş durumunu zaten "yukarıda" olarak tutar.
 * ========================================================================== */
static void KarakterGonder(WCHAR karakter)
{
    INPUT g[6];
    memset(g, 0, sizeof(g));

    /* 1) Menü maskeleme tuşu: bas, bırak */
    g[0].type = INPUT_KEYBOARD; g[0].ki.wVk = MASKE_TUSU;
    g[1].type = INPUT_KEYBOARD; g[1].ki.wVk = MASKE_TUSU;
    g[1].ki.dwFlags = KEYEVENTF_KEYUP;

    /* 2) Sol Alt ve sağ Alt bırakıldı (sağ Alt "genişletilmiş" tuştur) */
    g[2].type = INPUT_KEYBOARD; g[2].ki.wVk = VK_LMENU; g[2].ki.wScan = 0x38;
    g[2].ki.dwFlags = KEYEVENTF_KEYUP;
    g[3].type = INPUT_KEYBOARD; g[3].ki.wVk = VK_RMENU; g[3].ki.wScan = 0x38;
    g[3].ki.dwFlags = KEYEVENTF_KEYUP | KEYEVENTF_EXTENDEDKEY;

    /* 3) Unicode karakter: bas, bırak (wVk 0, karakter wScan alanında) */
    g[4].type = INPUT_KEYBOARD; g[4].ki.wScan = karakter;
    g[4].ki.dwFlags = KEYEVENTF_UNICODE;
    g[5].type = INPUT_KEYBOARD; g[5].ki.wScan = karakter;
    g[5].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;

    /* Tek çağrı: araya kullanıcının ya da başka programın girdisi giremez. */
    SendInput(6, g, sizeof(INPUT));
}

/* ============================================================================
 * 6) BELLEK
 * ----------------------------------------------------------------------------
 * Başlangıçta yüklenen ama sonra gerekmeyen sayfaları (ikon çizimi, menü vb.)
 * çalışma kümesinden çıkarır. Program bir şeye ihtiyaç duyarsa Windows onu
 * diskten değil bekleme listesinden mikro saniyeler içinde geri getirir.
 * ========================================================================== */
static void BellekKirp(void)
{
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

/* ============================================================================
 * 7) TEPSİ SİMGESİ
 * ========================================================================== */

/* Kaynak (.rc) dosyası olmadan, çalışma anında 32 bit renkli küçük bir ikon
 * çizer: kırmızı yuvarlak köşeli kare üzerinde beyaz "ş". */
static HICON IkonOlustur(void)
{
    int         cx = GetSystemMetrics(SM_CXSMICON);
    int         cy = GetSystemMetrics(SM_CYSMICON);
    BITMAPINFO  bi;
    void       *bitler = NULL;
    HDC         ekranDC, dc;
    HBITMAP     renk, maske;
    HICON       ikon = NULL;

    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth       = cx;
    bi.bmiHeader.biHeight      = -cy;            /* yukarıdan aşağı satırlar */
    bi.bmiHeader.biPlanes      = 1;
    bi.bmiHeader.biBitCount    = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    ekranDC = GetDC(NULL);
    dc      = CreateCompatibleDC(ekranDC);
    renk    = CreateDIBSection(ekranDC, &bi, DIB_RGB_COLORS, &bitler, NULL, 0);
    maske   = CreateBitmap(cx, cy, 1, 1, NULL);  /* tamamı 0 = opak; alfa kanalı kullanılır */

    if (dc && renk && maske && bitler) {
        HGDIOBJ eskiBmp, eskiFirca, eskiKalem, eskiFont;
        HBRUSH  firca = CreateSolidBrush(RGB(200, 16, 46));
        HFONT   font  = CreateFontW(-cy, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                    CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                    DEFAULT_PITCH, L"Segoe UI");
        RECT    r;
        DWORD  *piksel = (DWORD *)bitler;
        int     i;

        memset(bitler, 0, (size_t)cx * (size_t)cy * 4);   /* tamamen saydam */

        eskiBmp   = SelectObject(dc, renk);
        eskiFirca = SelectObject(dc, firca);
        eskiKalem = SelectObject(dc, GetStockObject(NULL_PEN));
        RoundRect(dc, 0, 0, cx + 1, cy + 1, cx / 2, cy / 2);

        eskiFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        SetRect(&r, 0, 0, cx, cy);
        DrawTextW(dc, L"ş", 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        GdiFlush();

        /* GDI alfa kanalını yazmaz: boyanmış her pikseli opak yap,
         * boyanmamış (tam siyah) pikseller saydam kalsın. */
        for (i = 0; i < cx * cy; ++i)
            piksel[i] = (piksel[i] & 0x00FFFFFF) ? (piksel[i] | 0xFF000000) : 0;

        SelectObject(dc, eskiFont);
        SelectObject(dc, eskiKalem);
        SelectObject(dc, eskiFirca);
        SelectObject(dc, eskiBmp);
        if (font)  DeleteObject(font);
        if (firca) DeleteObject(firca);

        {
            ICONINFO ii;
            memset(&ii, 0, sizeof(ii));
            ii.fIcon    = TRUE;
            ii.hbmMask  = maske;
            ii.hbmColor = renk;
            ikon = CreateIconIndirect(&ii);   /* bitmap'lerin kopyasını alır */
        }
    }

    if (maske)   DeleteObject(maske);
    if (renk)    DeleteObject(renk);
    if (dc)      DeleteDC(dc);
    if (ekranDC) ReleaseDC(NULL, ekranDC);
    return ikon;
}

/* Tepsiye balon (Windows 10/11'de bildirim) gönderir. */
static void BalonGoster(const WCHAR *baslik, const WCHAR *metin, DWORD tur)
{
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize      = sizeof(nid);
    nid.hWnd        = g_pencere;
    nid.uID         = TEPSI_ID;
    nid.uFlags      = NIF_INFO;
    nid.dwInfoFlags = tur;
    lstrcpynW(nid.szInfoTitle, baslik, ARRAYSIZE(nid.szInfoTitle));
    lstrcpynW(nid.szInfo,      metin,  ARRAYSIZE(nid.szInfo));
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

/* Fare simgenin üstüne gelince görünen ipucu: o anki durumu özetler. */
static void IpucuMetni(WCHAR *hedef, int kapasite)
{
    WCHAR sayi[64];
    lstrcpynW(hedef, L"TR-MEG  (sol tık: kontrol paneli)\nEkran görüntüsü: Ctrl+Alt+S\nTuttur: Ctrl+Alt+T", kapasite);
    if (g_tutturulanSayisi > 0) {
        wsprintfW(sayi, L"\nTutturulmuş pencere: %d%s", g_tutturulanSayisi,
                  g_gozAtAcik ? L" (göz at açık)" : L"");
        MetinEkle(hedef, kapasite, sayi);
    }
}

static void TepsiIpucuGuncelle(void)
{
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd   = g_pencere;
    nid.uID    = TEPSI_ID;
    nid.uFlags = NIF_TIP;
    IpucuMetni(nid.szTip, ARRAYSIZE(nid.szTip));
    Shell_NotifyIconW(NIM_MODIFY, &nid);
    PanelYenile();                       /* panel açıksa tutturulanlar listesi de güncellensin */
}

/* Simgeyi tepsiye ekler. Windows açılırken görev çubuğu henüz hazır
 * değilse başarısız olabilir; o zaman "TaskbarCreated" gelince yeniden
 * denenir. Bekleyen hata balonu, simge ilk kez eklenince bir kez gösterilir. */
static void TepsiSimgesiEkle(void)
{
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize           = sizeof(nid);
    nid.hWnd             = g_pencere;
    nid.uID              = TEPSI_ID;
    nid.uFlags           = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TEPSI;
    nid.hIcon            = g_ikon;
    IpucuMetni(nid.szTip, ARRAYSIZE(nid.szTip));

    if (Shell_NotifyIconW(NIM_ADD, &nid) && g_balonBekliyor) {
        g_balonBekliyor = FALSE;
        BalonGoster(L"Bazı kısayollar kaydedilemedi", g_balonMetni, NIIF_WARNING);
    }
}

static void TepsiSimgesiSil(void)
{
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd   = g_pencere;
    nid.uID    = TEPSI_ID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

/* ============================================================================
 * 8) KISAYOLLARI KAYDETME / SİLME
 * ----------------------------------------------------------------------------
 * MOD_NOREPEAT: tuş basılı tutulunca kısayol tekrar tekrar tetiklenmez.
 * Bir kombinasyon başka bir programda kayıtlıysa RegisterHotKey başarısız
 * olur; program çökmez, diğerleri çalışmaya devam eder ve başarısız olanların
 * adları tek bir balon bildirimi için toplanır.
 * ========================================================================== */
/* Taşma güvenli metin ekleme: hedefin kapasitesini (karakter) asla aşmaz. */
static void MetinEkle(WCHAR *hedef, int kapasite, const WCHAR *ek)
{
    int dolu = lstrlenW(hedef);
    if (dolu < kapasite - 1)
        lstrcpynW(hedef + dolu, ek, kapasite - dolu);
}

/* Bir özelliğin kısayollarını kaydeder. Kaydedilemeyenlerin adları
 * (hataListesi NULL değilse) listeye eklenir. Kaç tanesinin başarısız
 * olduğunu döndürür. */
static int OzellikKisayollariniKaydet(int oz, WCHAR *hataListesi, int kapasite)
{
    int i, hata = 0;
    for (i = 0; i < KISAYOL_SAYISI; ++i) {
        if (g_kisayollar[i].ozellik != oz || g_kayitli[i]) continue;
        g_kayitli[i] = RegisterHotKey(g_pencere, i + 1,
                                      g_kisayollar[i].degistirici | MOD_NOREPEAT,
                                      g_kisayollar[i].tus);
        if (!g_kayitli[i]) {
            if (hataListesi) {
                if (hataListesi[0]) MetinEkle(hataListesi, kapasite, L", ");
                MetinEkle(hataListesi, kapasite, g_kisayollar[i].ad);
            }
            ++hata;
        }
    }
    return hata;
}

static void OzellikKisayollariniSil(int oz)
{
    int i;
    for (i = 0; i < KISAYOL_SAYISI; ++i) {
        if (g_kisayollar[i].ozellik == oz && g_kayitli[i]) {
            UnregisterHotKey(g_pencere, i + 1);
            g_kayitli[i] = FALSE;
        }
    }
}

/* Açık bir özelliğin kısayollarından en az biri başka programda mı? */
static BOOL OzellikteCakismaVar(int oz)
{
    int i;
    if (!g_ozellikAcik[oz]) return FALSE;
    for (i = 0; i < KISAYOL_SAYISI; ++i)
        if (g_kisayollar[i].ozellik == oz && !g_kayitli[i]) return TRUE;
    return FALSE;
}

/* Başlangıçta: açık olan bütün özelliklerin kısayollarını kaydet,
 * kaydedilemeyenleri tek bir balon bildirimi için topla. */
static void KisayollariKaydet(void)
{
    static WCHAR liste[200];
    int oz, hata = 0;

    liste[0] = L'\0';
    for (oz = 0; oz < OZ_SAYISI; ++oz)
        if (g_ozellikAcik[oz])
            hata += OzellikKisayollariniKaydet(oz, liste, ARRAYSIZE(liste));

    lstrcpyW(g_balonMetni, L"Başka bir program kullandığı için kaydedilemedi: ");
    MetinEkle(g_balonMetni, ARRAYSIZE(g_balonMetni), liste);
    g_balonBekliyor = (hata > 0);
}

static void KisayollariSil(void)
{
    int oz;
    for (oz = 0; oz < OZ_SAYISI; ++oz)
        OzellikKisayollariniSil(oz);
}

/* ----------------------------------------------------------------------------
 * AYARLAR (HKCU\Software\TR-MEG)
 * Yalnızca açık/kapalı bilgileri DWORD olarak tutulur. Değer yoksa
 * varsayılan "açık"tır; kullanıcı bir ayarı değiştirmedikçe anahtar
 * oluşturulmaz bile.
 * -------------------------------------------------------------------------- */
static DWORD AyarOku(const WCHAR *ad, DWORD varsayilan)
{
    HKEY  k;
    DWORD deger, boyut = sizeof(deger), tur = 0, sonuc = varsayilan;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, AYAR_ANAHTARI, 0, KEY_QUERY_VALUE, &k) == ERROR_SUCCESS) {
        if (RegQueryValueExW(k, ad, NULL, &tur, (BYTE *)&deger, &boyut) == ERROR_SUCCESS
            && tur == REG_DWORD)
            sonuc = deger;
        RegCloseKey(k);
    }
    return sonuc;
}

static void AyarYaz(const WCHAR *ad, DWORD deger)
{
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, AYAR_ANAHTARI, 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &k, NULL) == ERROR_SUCCESS) {
        RegSetValueExW(k, ad, 0, REG_DWORD, (const BYTE *)&deger, sizeof(deger));
        RegCloseKey(k);
    }
}

static void AyarlariYukle(void)
{
    int oz;
    for (oz = 0; oz < OZ_SAYISI; ++oz)
        g_ozellikAcik[oz] = AyarOku(g_ozellikler[oz].ayar, 1) != 0;
    g_cerceveAcik = AyarOku(L"RenkliCerceve", 1) != 0;
}

static void OzellikKapanirken(int oz);   /* özelliğe özgü temizlik (aşağıda) */

/* Kontrol panelinden bir özelliği aç/kapat: kısayollarını kaydet ya da sil,
 * seçimi sakla. Kaydedilemeyen kısayol olursa panel bunu gösterir. */
static void OzellikAyarla(int oz, BOOL acik)
{
    if (oz < 0 || oz >= OZ_SAYISI || g_ozellikAcik[oz] == acik) return;
    g_ozellikAcik[oz] = acik;
    if (acik) {
        OzellikKisayollariniKaydet(oz, NULL, 0);
    } else {
        OzellikKisayollariniSil(oz);
        OzellikKapanirken(oz);
    }
    AyarYaz(g_ozellikler[oz].ayar, acik ? 1 : 0);
}

/* ============================================================================
 * 9) "WINDOWS AÇILINCA BAŞLAT" (HKCU\...\Run)
 * ----------------------------------------------------------------------------
 * HKEY_CURRENT_USER yalnızca bu kullanıcıya aittir; yönetici izni gerekmez.
 * Aynı giriş Görev Yöneticisi (Ctrl+Shift+Esc) > "Başlangıç uygulamaları"
 * sekmesinde de görünür ve oradan etkinleştirilip devre dışı bırakılabilir.
 * Görev Yöneticisi'ndeki seçim StartupApproved anahtarında tutulduğu için
 * onay kutusu hem Run değerine hem de bu anahtara bakar; ikisi her zaman
 * aynı durumu gösterir.
 * ========================================================================== */

/* Görev Yöneticisi'nde "Devre dışı" olarak işaretlenmiş mi? */
static BOOL GorevYoneticisindeKapaliMi(void)
{
    HKEY  k;
    BYTE  veri[16];
    DWORD boyut = sizeof(veri), tur = 0;
    BOOL  kapali = FALSE;

    if (RegOpenKeyExW(HKEY_CURRENT_USER, ONAY_ANAHTARI, 0, KEY_QUERY_VALUE, &k) != ERROR_SUCCESS)
        return FALSE;
    if (RegQueryValueExW(k, UYGULAMA_ADI, NULL, &tur, veri, &boyut) == ERROR_SUCCESS
        && tur == REG_BINARY && boyut >= 1)
        kapali = (veri[0] & 1) != 0;          /* 0x02 = etkin, 0x03 = devre dışı */
    RegCloseKey(k);
    return kapali;
}

/* Onay kutusu işaretli mi gösterilmeli? Run değeri bu exe'yi göstermeli ve
 * Görev Yöneticisi'nde devre dışı bırakılmamış olmalı. Exe başka bir yere
 * taşındıysa eski yol "işaretsiz" sayılır; tıklanınca yeni yol yazılır. */
static BOOL OtomatikBaslatmaAcikMi(void)
{
    static WCHAR deger[MAX_PATH * 2 + 8];
    HKEY  k;
    DWORD boyut = sizeof(deger) - sizeof(WCHAR), tur = 0;
    BOOL  acik = FALSE;

    if (!g_yolGecerli) return FALSE;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_ANAHTARI, 0, KEY_QUERY_VALUE, &k) != ERROR_SUCCESS)
        return FALSE;
    if (RegQueryValueExW(k, UYGULAMA_ADI, NULL, &tur, (BYTE *)deger, &boyut) == ERROR_SUCCESS
        && (tur == REG_SZ || tur == REG_EXPAND_SZ)) {
        deger[boyut / sizeof(WCHAR)] = L'\0';   /* sonlandırıcıyı garanti et */
        acik = (lstrcmpiW(deger, g_runDegeri) == 0);
    }
    RegCloseKey(k);
    return acik && !GorevYoneticisindeKapaliMi();
}

static void OtomatikBaslatmaAyarla(BOOL ac)
{
    HKEY k;
    LONG sonuc;

    if (RegCreateKeyExW(HKEY_CURRENT_USER, RUN_ANAHTARI, 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &k, NULL) != ERROR_SUCCESS) {
        BalonGoster(UYGULAMA_ADI, L"Kayıt defterine erişilemedi.", NIIF_ERROR);
        return;
    }
    if (ac) {
        sonuc = RegSetValueExW(k, UYGULAMA_ADI, 0, REG_SZ, (const BYTE *)g_runDegeri,
                               (DWORD)((lstrlenW(g_runDegeri) + 1) * sizeof(WCHAR)));
    } else {
        sonuc = RegDeleteValueW(k, UYGULAMA_ADI);
        if (sonuc == ERROR_FILE_NOT_FOUND) sonuc = ERROR_SUCCESS;
    }
    RegCloseKey(k);

    /* Görev Yöneticisi'nin "devre dışı" işaretini temizle. Değer yoksa
     * Windows girişi "etkin" kabul eder; kapatırken de artık gereksizdir. */
    if (RegOpenKeyExW(HKEY_CURRENT_USER, ONAY_ANAHTARI, 0, KEY_SET_VALUE, &k) == ERROR_SUCCESS) {
        RegDeleteValueW(k, UYGULAMA_ADI);
        RegCloseKey(k);
    }

    if (sonuc != ERROR_SUCCESS)
        BalonGoster(UYGULAMA_ADI, L"Başlangıç ayarı değiştirilemedi.", NIIF_ERROR);
}

/* Ad değişikliği (TurkceKarakter -> TR-MEG) için bir kerelik taşıma:
 * eski adla bir başlangıç kaydı varsa silinir; Görev Yöneticisi'nde devre
 * dışı bırakılmamışsa aynı kayıt yeni adla ve bu exe'nin yoluyla yazılır.
 * Eski kayıt yoksa hiçbir şey yapılmaz (kayıt defterine dokunulmaz). */
static void EskiBaslangicKaydiniTasi(void)
{
    HKEY  k;
    DWORD tur = 0, boyut = 0;
    BOOL  vardi = FALSE, kapaliydi = FALSE;

    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_ANAHTARI, 0,
                      KEY_QUERY_VALUE | KEY_SET_VALUE, &k) != ERROR_SUCCESS)
        return;
    if (RegQueryValueExW(k, ESKI_AD, NULL, &tur, NULL, &boyut) == ERROR_SUCCESS) {
        vardi = TRUE;
        RegDeleteValueW(k, ESKI_AD);
    }
    RegCloseKey(k);
    if (!vardi) return;

    if (RegOpenKeyExW(HKEY_CURRENT_USER, ONAY_ANAHTARI, 0,
                      KEY_QUERY_VALUE | KEY_SET_VALUE, &k) == ERROR_SUCCESS) {
        BYTE  veri[16];
        DWORD b = sizeof(veri);
        if (RegQueryValueExW(k, ESKI_AD, NULL, &tur, veri, &b) == ERROR_SUCCESS
            && tur == REG_BINARY && b >= 1)
            kapaliydi = (veri[0] & 1) != 0;
        RegDeleteValueW(k, ESKI_AD);
        RegCloseKey(k);
    }

    if (!kapaliydi && g_yolGecerli)
        OtomatikBaslatmaAyarla(TRUE);
}

/* ============================================================================
 * 10) SAĞ TIK MENÜSÜ
 * ----------------------------------------------------------------------------
 * Menü her açılışta yeniden oluşturulur, böylece onay kutusu kayıt defterinin
 * o anki durumunu gösterir. SetForegroundWindow + WM_NULL, menünün dışına
 * tıklanınca kapanması için Microsoft'un önerdiği yöntemdir.
 * ========================================================================== */
static void MenuGoster(void)
{
    HMENU menu = CreatePopupMenu();
    POINT p;
    BOOL  acik;
    int   secim;

    if (!menu) return;

    acik = OtomatikBaslatmaAcikMi();
    AppendMenuW(menu, MF_STRING, KMT_PANEL, L"Kontrol paneli");
    SetMenuDefaultItem(menu, KMT_PANEL, FALSE);          /* kalın: sol tık da bunu açar */
    if (g_tutturulanSayisi > 0)
        AppendMenuW(menu, MF_STRING, KMT_TUMUNU_BIRAK, L"Tutturulanların tümünü bırak");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (acik ? MF_CHECKED : MF_UNCHECKED)
                      | (g_yolGecerli ? 0 : MF_GRAYED),
                KMT_BASLANGIC, L"Windows açılınca başlat");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, KMT_CIKIS, L"Çıkış");

    GetCursorPos(&p);
    SetForegroundWindow(g_pencere);
    secim = (int)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON
                                      | TPM_LEFTALIGN | TPM_BOTTOMALIGN,
                                p.x, p.y, 0, g_pencere, NULL);
    PostMessageW(g_pencere, WM_NULL, 0, 0);
    DestroyMenu(menu);

    if (secim == KMT_PANEL)
        PanelAc();
    else if (secim == KMT_TUMUNU_BIRAK)
        TumunuBirak();
    else if (secim == KMT_BASLANGIC)
        OtomatikBaslatmaAyarla(!acik);
    else if (secim == KMT_CIKIS)
        DestroyWindow(g_pencere);          /* temizlik WM_DESTROY içinde */

    BellekKirp();
}

/* ============================================================================
 * 11) EKRAN GÖRÜNTÜSÜ (Ctrl+Alt+S)
 * ----------------------------------------------------------------------------
 * AKIŞ
 *   1. Kısayola basılınca tüm sanal masaüstü (bütün monitörler) tek seferde
 *      belleğe kopyalanır (BitBlt). Ekran bu andaki haliyle "donar"; seçim
 *      sırasında açılan/kapanan pencereler görüntüyü bozmaz.
 *   2. Bu görüntünün %50 karartılmış bir kopyası hazırlanır.
 *   3. Tüm monitörleri kaplayan, en üstte duran bir seçim penceresi açılır:
 *      karartılmış görüntüyü gösterir, fareyle çizilen dikdörtgenin içini
 *      orijinal parlaklıkta gösterir.
 *   4. Fare bırakılınca seçilen alan 24 bit DIB olarak panoya konur.
 *      Esc, sağ tık ya da başka pencereye geçmek işlemi iptal eder.
 *   5. Seçim penceresi kapanır, iki görüntü de bellekten silinir.
 *
 * GİZLİLİK: Görüntü hiçbir zaman diske yazılmaz, ağa gönderilmez; yalnızca
 * bu bilgisayarın panosuna konur. Windows'un bulut panosu açık olsa bile
 * yüklenmemesi için "CanUploadToCloudClipboard = 0" işareti eklenir.
 * (Yerel "Pano geçmişi" (Win+V) açıksa Windows onu bu bilgisayarda tutar;
 * bu, Windows ayarıdır ve programın kayıt tutması değildir.)
 *
 * KLAVYE: Esc tuşu yalnızca seçim penceresi açıkken, odaktaki KENDİ
 * penceremize gelen sıradan WM_KEYDOWN mesajıyla okunur. Bu genel bir
 * klavye dinleme değildir; pencere kapanınca hiçbir tuş görülmez.
 *
 * BELLEK: Görüntü geçici olarak ekran başına ~2 x (genişlik x yükseklik x 4)
 * bayt tutar (1920x1080 için ~16 MB). Seçim bitince hepsi serbest bırakılır,
 * program boşta yine birkaç yüz KB'a döner.
 * ========================================================================== */

typedef struct {
    HWND    pencere;          /* seçim penceresi (açıkken NULL değil)        */
    int     x, y, w, h;       /* sanal masaüstünün konumu ve boyutu          */
    HDC     dcAcik;           /* orijinal görüntü                            */
    HBITMAP bmpAcik, eskiAcik;
    DWORD  *bitAcik;
    HDC     dcKoyu;           /* karartılmış kopya                           */
    HBITMAP bmpKoyu, eskiKoyu;
    HBRUSH  cerceve;          /* seçim çerçevesi rengi                       */
    BOOL    surukleniyor;
    POINT   bas, son;         /* sürükleme başlangıç ve bitiş noktası        */
} SECIM;

static SECIM g_secim;

/* SEÇİM İMLECİ: Windows'un hazır artı imleci (IDC_CROSS) kendi rengine sahip
 * değildir; altındaki pikselin rengini TERS çevirir. Karartılmış beyaz orta
 * gridir (~127) ve tersi de orta gri (~128) olduğundan imleç beyaz alanların
 * üstünde kaybolur. Bu yüzden kendi artımızı çiziyoruz: siyah çizgi, iki
 * yanında beyaz kenar. Siyah açık zeminde, beyaz koyu zeminde görünür.
 * Tek renkli (1 bit) imleç kodlaması, piksel başına iki maske biti:
 *   VE=0, XOR=0 -> siyah    VE=0, XOR=1 -> beyaz    VE=1, XOR=0 -> saydam */
static HCURSOR ArtiImlecOlustur(HINSTANCE hi)
{
    BYTE ve[64 * 64 / 8], xr[64 * 64 / 8];
    int n = GetSystemMetrics(SM_CXCURSOR), c, x, y, dx, dy, satir, bayt;
    BYTE bit;
    HCURSOR imlec;

    if (n < 16 || n > 64) n = 32;
    n &= ~15;                     /* satırlar 16 bitin katı olmalı */
    satir = n / 8;
    c = n / 2;                    /* sıcak nokta: tam orta */
    memset(ve, 0xFF, sizeof(ve)); /* başta her yer saydam */
    memset(xr, 0x00, sizeof(xr));

    for (y = 1; y < n - 1; y++) {
        for (x = 1; x < n - 1; x++) {
            dx = x - c; dy = y - c;
            if (dx < -1 || dx > 1) { if (dy < -1 || dy > 1) continue; }
            bayt = y * satir + x / 8;
            bit  = (BYTE)(0x80 >> (x & 7));
            ve[bayt] &= (BYTE)~bit;  /* görünür piksel */
            if (!((dx == 0 && y > 1 && y < n - 2) || (dy == 0 && x > 1 && x < n - 2)))
                xr[bayt] |= bit;     /* çizgi değilse beyaz kenar */
        }
    }
    imlec = CreateCursor(hi, c, c, n, n, ve, xr);
    return imlec ? imlec : LoadCursorW(NULL, IDC_CROSS);
}

/* 32 bit, yukarıdan aşağı (top-down) bir DIB oluşturur; piksellere doğrudan
 * erişilebilir (bitler). */
static HBITMAP DibOlustur(int w, int h, DWORD **bitler)
{
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth       = w;
    bi.bmiHeader.biHeight      = -h;
    bi.bmiHeader.biPlanes      = 1;
    bi.bmiHeader.biBitCount    = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    *bitler = NULL;
    return CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)bitler, NULL, 0);
}

/* Seçim penceresini kapatır ve tüm geçici görüntüleri bellekten siler. */
static void SecimKapat(void)
{
    if (g_secim.pencere) {
        HWND p = g_secim.pencere;
        g_secim.pencere = NULL;
        DestroyWindow(p);
    }
    if (g_secim.dcAcik) { SelectObject(g_secim.dcAcik, g_secim.eskiAcik); DeleteDC(g_secim.dcAcik); }
    if (g_secim.dcKoyu) { SelectObject(g_secim.dcKoyu, g_secim.eskiKoyu); DeleteDC(g_secim.dcKoyu); }
    if (g_secim.bmpAcik) DeleteObject(g_secim.bmpAcik);
    if (g_secim.bmpKoyu) DeleteObject(g_secim.bmpKoyu);
    if (g_secim.cerceve) DeleteObject(g_secim.cerceve);
    memset(&g_secim, 0, sizeof(g_secim));
    BellekKirp();
}

/* Sürüklenen dikdörtgeni (pencere koordinatlarında) düzgün ve ekran
 * sınırları içinde döndürür. Henüz sürükleme yoksa boş dikdörtgen. */
static RECT SecimDikdortgeni(void)
{
    RECT r;
    SetRectEmpty(&r);
    if (!g_secim.surukleniyor) return r;
    r.left   = min(g_secim.bas.x, g_secim.son.x);
    r.top    = min(g_secim.bas.y, g_secim.son.y);
    r.right  = max(g_secim.bas.x, g_secim.son.x);
    r.bottom = max(g_secim.bas.y, g_secim.son.y);
    if (r.left < 0) r.left = 0;
    if (r.top  < 0) r.top  = 0;
    if (r.right  > g_secim.w) r.right  = g_secim.w;
    if (r.bottom > g_secim.h) r.bottom = g_secim.h;
    return r;
}

/* Windows'un "bulut panosu" (Ayarlar > Sistem > Pano > Cihazlar arasında
 * eşitle) açık olsa bile ekran görüntüsünün Microsoft hesabı üzerinden diğer
 * cihazlara YÜKLENMEMESİ için Microsoft'un belgelediği işaret:
 * "CanUploadToCloudClipboard" biçimi, değeri 0 olan bir DWORD.
 * Pano açıkken (OpenClipboard ile EmptyClipboard sonrası) çağrılmalıdır. */
static void BulutaYuklemeyiEngelle(void)
{
    UINT    bicim = RegisterClipboardFormatW(L"CanUploadToCloudClipboard");
    HGLOBAL h;
    if (!bicim) return;
    h = GlobalAlloc(GHND, sizeof(DWORD));   /* GHND sıfırlar: değer = 0 = yükleme */
    if (!h) return;
    if (!SetClipboardData(bicim, h)) GlobalFree(h);
}

/* Seçilen alanı panoya CF_DIB (24 bit) olarak koyar. 24 bit seçildi çünkü
 * ekran görüntüsünün alfa baytı 0'dır; 32 bit verilirse bazı programlar
 * görüntüyü tamamen saydam sanıp boş yapıştırır. */
static BOOL PanoyaKopyala(RECT r)
{
    int     w = r.right - r.left, h = r.bottom - r.top, x, y, deneme;
    DWORD   satir = ((DWORD)w * 3 + 3) & ~3u;          /* satırlar 4 bayta hizalı */
    SIZE_T  boyut = sizeof(BITMAPINFOHEADER) + (SIZE_T)satir * (SIZE_T)h;
    HGLOBAL bellek = GlobalAlloc(GHND, boyut);         /* sıfırlanmış, taşınabilir */
    BYTE   *p;
    BOOL    basarili = FALSE;

    if (!bellek) return FALSE;
    p = (BYTE *)GlobalLock(bellek);
    if (!p) { GlobalFree(bellek); return FALSE; }

    {
        BITMAPINFOHEADER *bh = (BITMAPINFOHEADER *)p;
        bh->biSize        = sizeof(BITMAPINFOHEADER);
        bh->biWidth       = w;
        bh->biHeight      = h;                         /* pozitif = aşağıdan yukarı */
        bh->biPlanes      = 1;
        bh->biBitCount    = 24;
        bh->biCompression = BI_RGB;
        bh->biSizeImage   = satir * (DWORD)h;
    }
    for (y = 0; y < h; ++y) {
        BYTE        *hedef  = p + sizeof(BITMAPINFOHEADER) + (SIZE_T)(h - 1 - y) * satir;
        const DWORD *kaynak = g_secim.bitAcik + (SIZE_T)(r.top + y) * (SIZE_T)g_secim.w + r.left;
        for (x = 0; x < w; ++x) {
            DWORD px = kaynak[x];                      /* bellekte sıra: B G R A */
            hedef[x * 3 + 0] = (BYTE)(px);
            hedef[x * 3 + 1] = (BYTE)(px >> 8);
            hedef[x * 3 + 2] = (BYTE)(px >> 16);
        }
    }
    GlobalUnlock(bellek);

    /* Pano o an başka bir programda açıksa birkaç kez kısa süre bekleyip
     * yeniden dene (en fazla ~100 ms; sürekli döngü değildir). */
    for (deneme = 0; deneme < 5 && !basarili; ++deneme) {
        if (OpenClipboard(g_secim.pencere)) {
            EmptyClipboard();
            if (SetClipboardData(CF_DIB, bellek)) {
                basarili = TRUE;
                bellek = NULL;            /* sahiplik artık panoda */
                BulutaYuklemeyiEngelle();
            }
            CloseClipboard();
        } else {
            Sleep(20);
        }
    }
    if (bellek) GlobalFree(bellek);
    return basarili;
}

/* Seçim çerçevesinin çizildiği alanı (çerçeve dahil) yeniden çizdirir. */
static void SecimAlaniniYenile(RECT r)
{
    if (IsRectEmpty(&r)) return;
    InflateRect(&r, 3, 3);
    InvalidateRect(g_secim.pencere, &r, FALSE);
}

static LRESULT CALLBACK SecimIslevi(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;                             /* arka planı WM_PAINT çizer: titreme olmaz */

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC  dc = BeginPaint(h, &ps);
        RECT s  = SecimDikdortgeni();
        BOOL var = !IsRectEmpty(&s);
        int  kayit = SaveDC(dc);

        /* Seçimin dışını karartılmış görüntüyle boya */
        if (var) ExcludeClipRect(dc, s.left, s.top, s.right, s.bottom);
        BitBlt(dc, ps.rcPaint.left, ps.rcPaint.top,
               ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top,
               g_secim.dcKoyu, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
        RestoreDC(dc, kayit);

        /* Seçimin içini orijinal görüntüyle boya, dışına 2 piksel çerçeve çiz */
        if (var) {
            RECT c = s;
            BitBlt(dc, s.left, s.top, s.right - s.left, s.bottom - s.top,
                   g_secim.dcAcik, s.left, s.top, SRCCOPY);
            InflateRect(&c, 1, 1); FrameRect(dc, &c, g_secim.cerceve);
            InflateRect(&c, 1, 1); FrameRect(dc, &c, g_secim.cerceve);
        }
        EndPaint(h, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN:
        SetCapture(h);                        /* fare pencere dışına çıksa da izlensin */
        g_secim.surukleniyor = TRUE;
        g_secim.bas.x = g_secim.son.x = (int)(short)LOWORD(l);
        g_secim.bas.y = g_secim.son.y = (int)(short)HIWORD(l);
        return 0;

    case WM_MOUSEMOVE:
        if (g_secim.surukleniyor) {
            RECT eski = SecimDikdortgeni();
            g_secim.son.x = (int)(short)LOWORD(l);
            g_secim.son.y = (int)(short)HIWORD(l);
            SecimAlaniniYenile(eski);
            SecimAlaniniYenile(SecimDikdortgeni());
        }
        return 0;

    case WM_LBUTTONUP:
        if (g_secim.surukleniyor) {
            RECT r = SecimDikdortgeni();
            ReleaseCapture();
            /* Sürüklemeden tıklamak (2 pikselden küçük alan) iptal sayılır. */
            if (r.right - r.left >= 2 && r.bottom - r.top >= 2)
                PanoyaKopyala(r);
            SecimKapat();
        }
        return 0;

    case WM_RBUTTONUP:
        PostMessageW(h, WM_CLOSE, 0, 0);
        return 0;

    case WM_KEYDOWN:
        if (w == VK_ESCAPE) PostMessageW(h, WM_CLOSE, 0, 0);
        return 0;

    case WM_ACTIVATE:
        /* Kullanıcı başka pencereye geçerse (Alt+Tab vb.) seçimi iptal et.
         * Mesajı kendi kuyruğumuza bırakıyoruz: etkinleştirme sırasında
         * pencereyi yok etmek güvenli değildir. */
        if (LOWORD(w) == WA_INACTIVE && g_secim.pencere == h)
            PostMessageW(h, WM_CLOSE, 0, 0);
        break;                                /* varsayılan işlem odağı ayarlar */

    case WM_CLOSE:
        if (g_secim.pencere == h) SecimKapat();
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}

/* Ctrl+Alt+S: ekranı dondur, seçim penceresini aç. */
static void EkranGoruntusuBaslat(void)
{
    HDC   ekran;
    DWORD i, adet;

    if (g_secim.pencere) return;              /* zaten açık */

    memset(&g_secim, 0, sizeof(g_secim));
    g_secim.x = GetSystemMetrics(SM_XVIRTUALSCREEN);
    g_secim.y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    g_secim.w = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    g_secim.h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (g_secim.w <= 0 || g_secim.h <= 0) return;

    /* 1) Ekranı yakala */
    g_secim.bmpAcik = DibOlustur(g_secim.w, g_secim.h, &g_secim.bitAcik);
    g_secim.dcAcik  = CreateCompatibleDC(NULL);
    {
        DWORD *bitKoyu;
        g_secim.bmpKoyu = DibOlustur(g_secim.w, g_secim.h, &bitKoyu);
        g_secim.dcKoyu  = CreateCompatibleDC(NULL);
        if (!g_secim.bmpAcik || !g_secim.dcAcik || !g_secim.bmpKoyu || !g_secim.dcKoyu || !bitKoyu) {
            SecimKapat();
            return;
        }
        g_secim.eskiAcik = SelectObject(g_secim.dcAcik, g_secim.bmpAcik);
        g_secim.eskiKoyu = SelectObject(g_secim.dcKoyu, g_secim.bmpKoyu);

        ekran = GetDC(NULL);
        /* CAPTUREBLT: katmanlı pencereler (araç ipuçları, bazı menüler) da gelsin */
        BitBlt(g_secim.dcAcik, 0, 0, g_secim.w, g_secim.h, ekran,
               g_secim.x, g_secim.y, SRCCOPY | CAPTUREBLT);
        ReleaseDC(NULL, ekran);
        GdiFlush();

        /* 2) %50 karartılmış kopya: her renk kanalını yarıya indir */
        adet = (DWORD)g_secim.w * (DWORD)g_secim.h;
        for (i = 0; i < adet; ++i)
            bitKoyu[i] = (g_secim.bitAcik[i] >> 1) & 0x007F7F7F;
    }
    g_secim.cerceve = CreateSolidBrush(RGB(232, 17, 35));

    /* 3) Seçim penceresi: tüm monitörleri kaplar, en üstte durur, görev
     *    çubuğunda görünmez. İmleç artı (+) şeklindedir (sınıfta ayarlı). */
    g_secim.pencere = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, SECIM_SINIFI, L"",
                                      WS_POPUP, g_secim.x, g_secim.y, g_secim.w, g_secim.h,
                                      NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!g_secim.pencere) { SecimKapat(); return; }

    ShowWindow(g_secim.pencere, SW_SHOW);
    /* Kısayol mesajı alan süreç ön plana geçebilir; Esc'in bize gelmesi
     * için seçim penceresini etkinleştiriyoruz. */
    SetForegroundWindow(g_secim.pencere);
    SetFocus(g_secim.pencere);
    UpdateWindow(g_secim.pencere);
}

/* ============================================================================
 * 12) PENCERE TUTTURMA (Ctrl+Alt+T) VE GÖZ AT (Ctrl+Alt+G)
 * ----------------------------------------------------------------------------
 * TUTTUR: Öndeki pencereyi "hep üstte" yapar (SetWindowPos + HWND_TOPMOST).
 *   Aynı kısayol tekrar basılınca bırakır. Tutturulan pencerenin kenarlığı
 *   zümrüt yeşiline boyanır: bunu Windows'un pencere yöneticisi (DWM) çizer
 *   ve pencere taşınınca kendiliğinden onunla gider. (Windows 11'de görünür;
 *   Windows 10'da kenarlık rengi desteklenmez, pencere yine tutturulur.)
 *   Geri bildirim olarak pencere ve görev çubuğu düğmesi kısaca yanıp söner;
 *   bu zamanlamayı Windows yapar.
 *
 * RENK KORUMA: Bazı programlar (ör. Windows Terminal) fareyle başka
 *   pencereye geçilince kendi kenarlık rengini yeniden yazar ve bizim
 *   rengimiz kaybolur. Bu yüzden YALNIZCA tutturulmuş pencere varken Windows'tan
 *   "öndeki pencere değişti" bildirimi (SetWinEventHook +
 *   EVENT_SYSTEM_FOREGROUND, süreç dışı) alınır ve renk yeniden yazılır.
 *   Bu bir klavye kancası DEĞİLDİR: Windows yalnızca öne gelen pencerenin
 *   tanıtıcısını bildirir; tuş, başlık ya da içerik gelmez, hiçbir şey
 *   saklanmaz. Program rengi bizden sonra da yazabildiği için ardından
 *   0,5 sn boyunca 100 ms arayla 5 kez daha yazılır; zamanlayıcı sonra
 *   kendini kapatır (sürekli çalışan zamanlayıcı yoktur).
 *   Son tutturulan pencere bırakılınca bildirim de kapatılır.
 *
 * GÖZ AT: Tutturulmuş pencereleri geçici olarak en alta indirir; alttaki
 *   pencerelerle rahatça çalışılır. Tekrar basılınca hepsi yine hep üstte
 *   olarak geri gelir.
 *
 * GÜVENLİK / TEMİZLİK
 *   - Yalnızca pencere tanıtıcısı (HWND) tutulur; içerik okunmaz.
 *   - Program kapanırken ya da özellik panelden kapatılırken tutturulan
 *     bütün pencereler bırakılır ve kenarlık rengi varsayılana döner.
 *   - Kapanmış pencereler listeden yalnızca bir işlem yapılırken ayıklanır;
 *     arka planda yoklama yoktur.
 *   - Kendisi zaten "hep üstte" olan bir pencerenin (ör. Görev Yöneticisi)
 *     bu ayarına bırakırken dokunulmaz.
 *   - Yönetici olarak çalışan pencerelere Windows güvenliği gereği
 *     erişilemeyebilir; o durumda kullanıcıya bildirilir.
 * ========================================================================== */
#define CERCEVE_RENGI  RGB(80, 200, 120)       /* zümrüt yeşili, #50C878 */
#define ZMN_RENK       1                       /* tek seferlik renk yenileme */
#define SWP_SADECE_SIRA (SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER)
/* Toplu işlemlerde (bırak, göz at, çıkış) isteği karşı pencereye gönderip
 * BEKLEMEYİZ: o program donmuşsa TR-MEG de donmasın. */
#define SWP_BEKLEMEDEN  (SWP_SADECE_SIRA | SWP_ASYNCWINDOWPOS)

static BOOL UstteMi(HWND h)
{
    return (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
}

/* TR-MEG'in kendi pencerelerinden biri mi? */
static BOOL BizimPencereMi(HWND h)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    return pid == GetCurrentProcessId();
}

/* Masaüstü, görev çubuğu gibi kabuk pencereleri tutturulmaz. */
static BOOL KabukPenceresiMi(HWND h)
{
    WCHAR sinif[64];
    if (h == GetShellWindow() || h == GetDesktopWindow()) return TRUE;
    if (!GetClassNameW(h, sinif, ARRAYSIZE(sinif))) return TRUE;
    return lstrcmpW(sinif, L"Shell_TrayWnd") == 0
        || lstrcmpW(sinif, L"Shell_SecondaryTrayWnd") == 0
        || lstrcmpW(sinif, L"Progman") == 0
        || lstrcmpW(sinif, L"WorkerW") == 0;
}

/* Kenarlığı yeşil yap ya da varsayılana döndür. */
static void CerceveAyarla(HWND h, BOOL renkli)
{
    COLORREF renk = (renkli && g_cerceveAcik) ? CERCEVE_RENGI : DWMWA_COLOR_DEFAULT;
    DwmSetWindowAttribute(h, DWMWA_BORDER_COLOR, &renk, sizeof(renk));
}

/* Tutturulan bütün pencerelerin rengini yeniden yaz. */
static void RenkleriYenile(void)
{
    int i;
    for (i = 0; i < g_tutturulanSayisi; ++i)
        if (IsWindow(g_tutturulan[i].pencere))
            CerceveAyarla(g_tutturulan[i].pencere, TRUE);
}

/* Windows: "öndeki pencere değişti". Yalnızca pencere tanıtıcısı gelir;
 * onu da kullanmıyoruz, yalnızca rengi yeniden yazıyoruz. */
static void CALLBACK OnPlanDegisti(HWINEVENTHOOK kanca, DWORD olay, HWND h, LONG nesne,
                                   LONG cocuk, DWORD isParcacigi, DWORD zaman)
{
    (void)kanca; (void)olay; (void)h; (void)nesne; (void)cocuk; (void)isParcacigi; (void)zaman;
    RenkleriYenile();
    /* Program rengi bizden sonra da yazabilir: 0,5 sn boyunca 100 ms arayla
     * 5 kez daha yaz, sonra zamanlayıcı kendini kapatır. */
    g_renkTekrari = 5;
    SetTimer(g_pencere, ZMN_RENK, 100, NULL);
}

/* Bildirimi yalnızca gerektiğinde aç: tutturulmuş pencere var ve renk açık. */
static void RenkKorumayiGuncelle(void)
{
    BOOL gerekli = g_tutturulanSayisi > 0 && g_cerceveAcik;
    if (gerekli && !g_onPlanBildirimi) {
        g_onPlanBildirimi = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
                                            NULL, OnPlanDegisti, 0, 0, WINEVENT_OUTOFCONTEXT);
    } else if (!gerekli && g_onPlanBildirimi) {
        UnhookWinEvent(g_onPlanBildirimi);
        g_onPlanBildirimi = NULL;
        KillTimer(g_pencere, ZMN_RENK);
    }
}

static void YanipSondur(HWND h, UINT kez)
{
    FLASHWINFO f;
    memset(&f, 0, sizeof(f));
    f.cbSize  = sizeof(f);
    f.hwnd    = h;
    f.dwFlags = FLASHW_ALL;
    f.uCount  = kez;
    FlashWindowEx(&f);
}

/* Kapanmış pencereleri listeden çıkar. */
static void TutturulanlariAyikla(void)
{
    int i, j = 0;
    for (i = 0; i < g_tutturulanSayisi; ++i)
        if (IsWindow(g_tutturulan[i].pencere))
            g_tutturulan[j++] = g_tutturulan[i];
    g_tutturulanSayisi = j;
    if (j == 0) g_gozAtAcik = FALSE;
    RenkKorumayiGuncelle();
}

static int TutturulanBul(HWND h)
{
    int i;
    for (i = 0; i < g_tutturulanSayisi; ++i)
        if (g_tutturulan[i].pencere == h) return i;
    return -1;
}

static void GozAtKapat(void);

static void PencereyiTuttur(HWND h)
{
    BOOL zatenUstte;

    if (g_tutturulanSayisi >= TUTTURMA_EN_FAZLA) {
        BalonGoster(UYGULAMA_ADI, L"En fazla 16 pencere tutturulabilir.", NIIF_WARNING);
        return;
    }
    if (g_gozAtAcik) GozAtKapat();           /* önce hepsini geri getir */

    zatenUstte = UstteMi(h);
    SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_SADECE_SIRA);
    if (!UstteMi(h)) {
        BalonGoster(UYGULAMA_ADI,
                    L"Bu pencere tutturulamadı. Yönetici olarak çalışıyor olabilir.",
                    NIIF_WARNING);
        return;
    }
    g_tutturulan[g_tutturulanSayisi].pencere       = h;
    g_tutturulan[g_tutturulanSayisi].zatenUstteydi = zatenUstte;
    ++g_tutturulanSayisi;
    CerceveAyarla(h, TRUE);
    RenkKorumayiGuncelle();
    YanipSondur(h, 2);
}

static void PencereyiBirak(int i)
{
    HWND h;
    if (i < 0 || i >= g_tutturulanSayisi) return;
    h = g_tutturulan[i].pencere;
    if (IsWindow(h)) {
        if (!g_tutturulan[i].zatenUstteydi)
            SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_BEKLEMEDEN);
        CerceveAyarla(h, FALSE);
    }
    for (; i < g_tutturulanSayisi - 1; ++i)
        g_tutturulan[i] = g_tutturulan[i + 1];
    --g_tutturulanSayisi;
    if (g_tutturulanSayisi == 0) g_gozAtAcik = FALSE;
    RenkKorumayiGuncelle();
}

static void TumunuBirak(void)
{
    while (g_tutturulanSayisi > 0)
        PencereyiBirak(g_tutturulanSayisi - 1);
    g_gozAtAcik = FALSE;
    TepsiIpucuGuncelle();
}

/* Ctrl+Alt+T: öndeki pencereyi tuttur; zaten tutturulmuşsa bırak. */
static void TutturDegistir(void)
{
    HWND h = GetForegroundWindow();
    int  i;

    TutturulanlariAyikla();
    if (!h || !IsWindowVisible(h) || BizimPencereMi(h) || KabukPenceresiMi(h)) return;

    i = TutturulanBul(h);
    if (i >= 0) {
        PencereyiBirak(i);
        YanipSondur(h, 1);
    } else {
        PencereyiTuttur(h);
    }
    TepsiIpucuGuncelle();
}

/* Göz at'ı kapat: tutturulanları yeniden hep üstte yap. */
static void GozAtKapat(void)
{
    int i;
    for (i = 0; i < g_tutturulanSayisi; ++i)
        SetWindowPos(g_tutturulan[i].pencere, HWND_TOPMOST, 0, 0, 0, 0, SWP_BEKLEMEDEN);
    g_gozAtAcik = FALSE;
}

/* Ctrl+Alt+G: tutturulanları geçici olarak en alta indir / geri getir. */
static void GozAtDegistir(void)
{
    int i;

    TutturulanlariAyikla();
    if (g_tutturulanSayisi == 0) {
        BalonGoster(UYGULAMA_ADI, L"Tutturulmuş pencere yok. Önce Ctrl+Alt+T ile bir pencere tutturun.", NIIF_INFO);
        return;
    }
    if (g_gozAtAcik) {
        GozAtKapat();
    } else {
        for (i = 0; i < g_tutturulanSayisi; ++i) {
            HWND h = g_tutturulan[i].pencere;
            SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_BEKLEMEDEN);
            SetWindowPos(h, HWND_BOTTOM,    0, 0, 0, 0, SWP_BEKLEMEDEN);
        }
        g_gozAtAcik = TRUE;
    }
    TepsiIpucuGuncelle();
}

/* Panelden "renkli kenarlık" ayarı değişince tutturulanlara uygula. */
static void CerceveAyariniUygula(BOOL acik)
{
    g_cerceveAcik = acik;
    AyarYaz(L"RenkliCerceve", acik ? 1 : 0);
    TutturulanlariAyikla();
    RenkleriYenile();
    RenkKorumayiGuncelle();
}

/* ============================================================================
 * 13) KLASİK GÖRÜNÜM YARDIMCILARI (pencere değiştirici ve kontrol paneli)
 * ----------------------------------------------------------------------------
 * Pencereler Windows'un yerleşik klasik denetimleriyle (EDIT, LISTBOX,
 * BUTTON) ve XP'nin yazı tipi Tahoma ile çizilir. Ölçüler ekranın DPI
 * değerine göre büyütülür; yüksek çözünürlükte de net görünür.
 * ========================================================================== */
static UINT PencereDpi(HWND h)
{
    typedef UINT (WINAPI *DPI_OKU)(HWND);
    static DPI_OKU islev;
    static BOOL    denendi;
    UINT dpi = 0;
    if (!denendi) {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        islev   = u ? (DPI_OKU)GetProcAddress(u, "GetDpiForWindow") : NULL;  /* Win10 1607+ */
        denendi = TRUE;
    }
    if (islev && h) dpi = islev(h);
    if (!dpi) {
        HDC dc = GetDC(NULL);
        dpi = (UINT)GetDeviceCaps(dc, LOGPIXELSY);
        ReleaseDC(NULL, dc);
    }
    return dpi ? dpi : 96;
}

static int Olcek(int deger, UINT dpi) { return MulDiv(deger, (int)dpi, 96); }

static HFONT KlasikFont(UINT dpi, int punto, BOOL kalin)
{
    return CreateFontW(-MulDiv(punto, (int)dpi, 72), 0, 0, 0, kalin ? FW_BOLD : FW_NORMAL,
                       FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
}

static HWND DenetimOlustur(HWND ebeveyn, DWORD exStil, const WCHAR *sinif, const WCHAR *metin,
                           DWORD stil, int id, HFONT font)
{
    HWND h = CreateWindowExW(exStil, sinif, metin, WS_CHILD | WS_VISIBLE | stil, 0, 0, 0, 0,
                             ebeveyn, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    if (h && font) SendMessageW(h, WM_SETFONT, (WPARAM)font, FALSE);
    return h;
}

/* ============================================================================
 * 14) PENCERE DEĞİŞTİRİCİ (Ctrl+Alt+W) VE SIRAYLA GEÇİŞ (Ctrl+Alt+Aşağı/Yukarı)
 * ----------------------------------------------------------------------------
 * HANGİ PENCERELER: Alt+Tab'deki kurallar (Microsoft'tan Raymond Chen'in
 *   anlattığı ve ReactOS'un uyguladığı biçimde): görünür, başka sanal
 *   masaüstünde gizlenmemiş (DWMWA_CLOAKED), araç penceresi değil, sahipli
 *   değil (WS_EX_APPWINDOW hariç), başlığı olan pencereler.
 *
 * DEĞİŞTİRİCİ: Ekranın ortasında küçük bir liste. Pencereler ekrandaki
 *   sırasıyla (en üstteki önce) gelir; ikinci sıradaki (bir önceki pencere)
 *   seçili açılır, yani Ctrl+Alt+W ardından Enter "bir önceki pencereye dön"
 *   demektir. Yazdıkça başlık ve program adına göre süzülür. Yukarı/Aşağı
 *   ile seçilir, Enter ya da çift tıkla geçilir, Esc ile kapanır. Liste
 *   açıkken Ctrl+Alt+W'ye tekrar basmak seçimi bir aşağı kaydırır.
 *
 * SIRAYLA GEÇİŞ: Ctrl+Alt+Aşağı öndeki pencereyi en alta gönderip altındakini
 *   öne getirir; Ctrl+Alt+Yukarı en alttakini öne getirir. Tutturulmuş ve
 *   "hep üstte" pencereler bu sıralamaya katılmaz, yerlerinde kalır.
 *   Simge durumundaki (küçültülmüş) pencereler atlanır.
 *
 * GİZLİLİK: Pencere başlıkları ve program adları yalnızca liste ekrandayken
 *   okunur, hiçbir yere yazılmaz; liste kapanınca bellekten silinir.
 *   Başlık GetWindowTextW ile okunur: başka programa mesaj gönderilmez, o
 *   program donmuş olsa bile değiştirici kilitlenmez. Program adı için süreç
 *   en düşük yetkiyle (PROCESS_QUERY_LIMITED_INFORMATION) açılır; yalnızca
 *   exe adı okunur.
 * ========================================================================== */
#define LISTE_EN_FAZLA  128
#define ID_ARAMA        10
#define ID_LISTE        11

typedef struct {
    HWND  h;
    BOOL  ustte;               /* TR-MEG ile tutturulmuş: yeşil "ÜSTTE" etiketi */
    WCHAR metin[240];          /* "Başlık   —   program" */
} PENCERE_OGESI;

static struct {
    HWND           pencere, arama, liste, ipucu;
    HFONT          font;
    WNDPROC        eskiAramaIslevi;
    PENCERE_OGESI *ogeler;
    int            sayi;
} g_deg;

static HWND g_sira[LISTE_EN_FAZLA];         /* sırayla geçiş için geçici liste */

static BOOL AltTabPenceresiMi(HWND h)
{
    LONG_PTR ex;
    DWORD    gizli = 0;
    WCHAR    ilk[2];

    if (!IsWindowVisible(h) || BizimPencereMi(h)) return FALSE;
    ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if (ex & WS_EX_NOACTIVATE) return FALSE;
    if ((ex & WS_EX_TOOLWINDOW) && !(ex & WS_EX_APPWINDOW)) return FALSE;
    if (GetWindow(h, GW_OWNER) && !(ex & WS_EX_APPWINDOW)) return FALSE;
    if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &gizli, sizeof(gizli))) && gizli)
        return FALSE;
    if (GetWindowTextW(h, ilk, ARRAYSIZE(ilk)) == 0) return FALSE;     /* başlıksız */
    return !KabukPenceresiMi(h);
}

/* Pencerenin ait olduğu programın adı ("brave", "WindowsTerminal" ...). */
static void ProgramAdi(HWND h, WCHAR *hedef, int kapasite)
{
    static WCHAR yol[MAX_PATH];
    DWORD  pid = 0, boyut = ARRAYSIZE(yol);
    HANDLE surec;
    hedef[0] = L'\0';
    GetWindowThreadProcessId(h, &pid);
    surec = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!surec) return;
    if (QueryFullProcessImageNameW(surec, 0, yol, &boyut)) {
        const WCHAR *ad = yol, *p;
        int uzunluk;
        for (p = yol; *p; ++p) if (*p == L'\\') ad = p + 1;
        lstrcpynW(hedef, ad, kapasite);
        uzunluk = lstrlenW(hedef);
        if (uzunluk > 4 && lstrcmpiW(hedef + uzunluk - 4, L".exe") == 0)
            hedef[uzunluk - 4] = L'\0';
    }
    CloseHandle(surec);
}

static BOOL CALLBACK DegistiriciTopla(HWND h, LPARAM l)
{
    PENCERE_OGESI *o;
    WCHAR baslik[180], program[48];
    (void)l;
    if (g_deg.sayi >= LISTE_EN_FAZLA || !AltTabPenceresiMi(h)) return TRUE;
    GetWindowTextW(h, baslik, ARRAYSIZE(baslik));
    ProgramAdi(h, program, ARRAYSIZE(program));
    o = &g_deg.ogeler[g_deg.sayi++];
    o->h     = h;
    o->ustte = TutturulanBul(h) >= 0;
    wsprintfW(o->metin, L"%s   \x2014   %s", baslik, program[0] ? program : L"?");
    return TRUE;
}

/* Liste satırını çiz: tutturulmuş pencerelerin başında zümrüt yeşili
 * "ÜSTTE" etiketi; diğerleri aynı hizadan başlar. */
static void DegistiriciSatirCiz(const DRAWITEMSTRUCT *d)
{
    static const WCHAR ETIKET[] = L"ÜSTTE";
    RECT    r = d->rcItem, etiket, yazi;
    BOOL    secili = (d->itemState & ODS_SELECTED) != 0;
    int     pay = Olcek(6, PencereDpi(d->hwndItem));
    HGDIOBJ eskiFont;
    LRESULT i;
    SIZE    boyut;

    FillRect(d->hDC, &r, GetSysColorBrush(secili ? COLOR_HIGHLIGHT : COLOR_WINDOW));
    if (d->itemID == (UINT)-1) return;
    i = SendMessageW(d->hwndItem, LB_GETITEMDATA, d->itemID, 0);
    if (i < 0 || i >= g_deg.sayi) return;

    eskiFont = SelectObject(d->hDC, g_deg.font);
    SetBkMode(d->hDC, TRANSPARENT);
    GetTextExtentPoint32W(d->hDC, ETIKET, ARRAYSIZE(ETIKET) - 1, &boyut);
    etiket.left   = r.left + pay;
    etiket.right  = etiket.left + boyut.cx + 2 * pay;
    etiket.top    = r.top + pay / 2;
    etiket.bottom = r.bottom - pay / 2;
    if (g_deg.ogeler[i].ustte) {
        SetDCBrushColor(d->hDC, CERCEVE_RENGI);
        FillRect(d->hDC, &etiket, (HBRUSH)GetStockObject(DC_BRUSH));
        SetTextColor(d->hDC, RGB(0, 0, 0));
        DrawTextW(d->hDC, ETIKET, -1, &etiket, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    yazi       = r;
    yazi.left  = etiket.right + pay;
    yazi.right = r.right - pay;
    SetTextColor(d->hDC, GetSysColor(secili ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
    DrawTextW(d->hDC, g_deg.ogeler[i].metin, -1, &yazi,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(d->hDC, eskiFont);
}

/* Büyük/küçük harf duyarsız "içinde geçiyor mu?" (aranan zaten küçük harf). */
static BOOL IcindeGeciyor(const WCHAR *metin, const WCHAR *aranan)
{
    WCHAR kucuk[240];          /* yığında: işlev bitince başlık kopyası kalmaz */
    int i, j, n;
    lstrcpynW(kucuk, metin, ARRAYSIZE(kucuk));
    n = lstrlenW(kucuk);
    CharLowerBuffW(kucuk, (DWORD)n);
    for (i = 0; kucuk[i]; ++i) {
        for (j = 0; aranan[j] && kucuk[i + j] == aranan[j]; ++j) ;
        if (!aranan[j]) return TRUE;
    }
    return aranan[0] == L'\0';
}

static void DegistiriciListeyiDoldur(void)
{
    WCHAR filtre[128];
    int   i, n, uzunluk;

    uzunluk = GetWindowTextW(g_deg.arama, filtre, ARRAYSIZE(filtre));
    CharLowerBuffW(filtre, (DWORD)uzunluk);

    SendMessageW(g_deg.liste, WM_SETREDRAW, FALSE, 0);
    SendMessageW(g_deg.liste, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_deg.sayi; ++i) {
        if (uzunluk == 0 || IcindeGeciyor(g_deg.ogeler[i].metin, filtre)) {
            LRESULT sira = SendMessageW(g_deg.liste, LB_ADDSTRING, 0, (LPARAM)g_deg.ogeler[i].metin);
            if (sira >= 0) SendMessageW(g_deg.liste, LB_SETITEMDATA, (WPARAM)sira, i);
        }
    }
    SendMessageW(g_deg.liste, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_deg.liste, NULL, TRUE);

    n = (int)SendMessageW(g_deg.liste, LB_GETCOUNT, 0, 0);
    SendMessageW(g_deg.liste, LB_SETCURSEL, (uzunluk == 0 && n > 1) ? 1 : 0, 0);
}

static void DegistiriciKapat(void)
{
    if (g_deg.pencere) {
        HWND p = g_deg.pencere;
        g_deg.pencere = NULL;
        DestroyWindow(p);
    }
    if (g_deg.font)   DeleteObject(g_deg.font);
    if (g_deg.ogeler) {
        /* Pencere başlıklarını serbest bırakmadan önce sil: bellekte iz kalmasın. */
        SecureZeroMemory(g_deg.ogeler, sizeof(PENCERE_OGESI) * LISTE_EN_FAZLA);
        HeapFree(GetProcessHeap(), 0, g_deg.ogeler);
    }
    memset(&g_deg, 0, sizeof(g_deg));
    BellekKirp();
}

/* Seçili pencereye geç. Önce hedefi öne getiriyoruz (tuşa basan biz
 * olduğumuz için Windows buna izin verir), sonra listeyi kapatıyoruz. */
static void DegistiriciSeciliyeGec(void)
{
    LRESULT sira = SendMessageW(g_deg.liste, LB_GETCURSEL, 0, 0);
    HWND    hedef = NULL;
    if (sira != LB_ERR) {
        LRESULT i = SendMessageW(g_deg.liste, LB_GETITEMDATA, (WPARAM)sira, 0);
        if (i >= 0 && i < g_deg.sayi) hedef = g_deg.ogeler[i].h;
    }
    if (hedef && IsWindow(hedef)) {
        if (IsIconic(hedef)) ShowWindowAsync(hedef, SW_RESTORE);
        SetForegroundWindow(hedef);
    }
    DegistiriciKapat();
}

/* Arama kutusu: yazılan karakterler kutuya gider; Yukarı/Aşağı listeye
 * aktarılır, Enter geçer, Esc kapatır. Bu tuşlar yalnızca bizim kutumuz
 * odaktayken gelir. */
static LRESULT CALLBACK AramaIslevi(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    if (msg == WM_KEYDOWN) {
        switch (w) {
        case VK_UP: case VK_DOWN: case VK_PRIOR: case VK_NEXT:
            SendMessageW(g_deg.liste, WM_KEYDOWN, w, l);
            return 0;
        case VK_RETURN:
            PostMessageW(g_deg.pencere, WM_DEG_GEC, 0, 0);
            return 0;
        case VK_ESCAPE:
            PostMessageW(g_deg.pencere, WM_CLOSE, 0, 0);
            return 0;
        }
    } else if (msg == WM_CHAR && (w == L'\r' || w == 27)) {
        return 0;                              /* bip sesini engelle */
    }
    return CallWindowProcW(g_deg.eskiAramaIslevi, h, msg, w, l);
}

static LRESULT CALLBACK DegistiriciIslevi(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(w) == ID_ARAMA && HIWORD(w) == EN_CHANGE)  DegistiriciListeyiDoldur();
        if (LOWORD(w) == ID_LISTE && HIWORD(w) == LBN_DBLCLK) PostMessageW(h, WM_DEG_GEC, 0, 0);
        return 0;
    case WM_DEG_GEC:
        if (g_deg.pencere == h) DegistiriciSeciliyeGec();
        return 0;
    case WM_MEASUREITEM: {                      /* satır yüksekliği: yazı + pay */
        MEASUREITEMSTRUCT *m = (MEASUREITEMSTRUCT *)l;
        if (m->CtlID == ID_LISTE && g_deg.font) {
            TEXTMETRICW tm;
            HDC     dc = GetDC(h);
            HGDIOBJ eski = SelectObject(dc, g_deg.font);
            GetTextMetricsW(dc, &tm);
            SelectObject(dc, eski);
            ReleaseDC(h, dc);
            m->itemHeight = (UINT)(tm.tmHeight + Olcek(8, PencereDpi(h)));
            return TRUE;
        }
        break;
    }
    case WM_DRAWITEM:
        if (((const DRAWITEMSTRUCT *)l)->CtlID == ID_LISTE) {
            DegistiriciSatirCiz((const DRAWITEMSTRUCT *)l);
            return TRUE;
        }
        break;
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE && g_deg.pencere == h)
            PostMessageW(h, WM_CLOSE, 0, 0);
        break;
    case WM_CLOSE:
        if (g_deg.pencere == h) DegistiriciKapat();
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}

static void DegistiriciAc(void)
{
    MONITORINFO mi;
    RECT  alan;
    UINT  dpi;
    int   bosluk, genislik, kutuY, satir, listeY, ipucuY, yukseklik;
    HWND  on = GetForegroundWindow();

    if (g_deg.pencere) {                         /* açıkken: seçimi bir aşağı kaydır */
        int n = (int)SendMessageW(g_deg.liste, LB_GETCOUNT, 0, 0);
        int s = (int)SendMessageW(g_deg.liste, LB_GETCURSEL, 0, 0);
        if (n > 0) SendMessageW(g_deg.liste, LB_SETCURSEL, (WPARAM)((s + 1) % n), 0);
        return;
    }

    g_deg.ogeler = (PENCERE_OGESI *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
                                              sizeof(PENCERE_OGESI) * LISTE_EN_FAZLA);
    if (!g_deg.ogeler) return;
    TutturulanlariAyikla();
    EnumWindows(DegistiriciTopla, 0);            /* ekrandaki sırayla: en üstteki önce */

    /* Öndeki pencerenin bulunduğu ekranın ortasına yerleş. */
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(on, MONITOR_DEFAULTTOPRIMARY), &mi);
    alan = mi.rcWork;

    g_deg.pencere = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_DLGMODALFRAME,
                                    DEGISTIRICI_SINIFI, L"Pencere değiştirici",
                                    WS_POPUP | WS_DLGFRAME,
                                    alan.left, alan.top, 100, 100, NULL, NULL,
                                    GetModuleHandleW(NULL), NULL);
    if (!g_deg.pencere) { DegistiriciKapat(); return; }

    dpi        = PencereDpi(g_deg.pencere);
    g_deg.font = KlasikFont(dpi, 11, FALSE);
    g_deg.arama = DenetimOlustur(g_deg.pencere, WS_EX_CLIENTEDGE, L"EDIT", L"",
                                 ES_AUTOHSCROLL, ID_ARAMA, g_deg.font);
    g_deg.liste = DenetimOlustur(g_deg.pencere, WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                                 WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_HASSTRINGS
                                 | LBS_OWNERDRAWFIXED,
                                 ID_LISTE, g_deg.font);
    g_deg.ipucu = DenetimOlustur(g_deg.pencere, 0, L"STATIC",
                                 L"Yazarak ara   \x00B7   Yukarı/Aşağı: seç   \x00B7   Enter: geç   \x00B7   Esc: kapat   \x00B7   ÜSTTE: tutturulmuş",
                                 SS_LEFT, 0, g_deg.font);
    if (!g_deg.arama || !g_deg.liste) { DegistiriciKapat(); return; }
    g_deg.eskiAramaIslevi = (WNDPROC)SetWindowLongPtrW(g_deg.arama, GWLP_WNDPROC, (LONG_PTR)AramaIslevi);

    /* Yerleşim (DPI'ya göre ölçeklenir) */
    bosluk   = Olcek(8, dpi);
    genislik = Olcek(760, dpi);
    satir    = (int)SendMessageW(g_deg.liste, LB_GETITEMHEIGHT, 0, 0);
    kutuY    = bosluk;
    listeY   = kutuY + Olcek(26, dpi) + bosluk;
    ipucuY   = listeY + satir * 14 + Olcek(6, dpi) + bosluk;
    yukseklik = ipucuY + Olcek(18, dpi) + bosluk;
    MoveWindow(g_deg.arama, bosluk, kutuY,  genislik - 2 * bosluk, Olcek(26, dpi), FALSE);
    MoveWindow(g_deg.liste, bosluk, listeY, genislik - 2 * bosluk, satir * 14 + Olcek(6, dpi), FALSE);
    MoveWindow(g_deg.ipucu, bosluk, ipucuY, genislik - 2 * bosluk, Olcek(18, dpi), FALSE);
    {
        RECT r = { 0, 0, genislik, yukseklik };
        AdjustWindowRectEx(&r, WS_POPUP | WS_DLGFRAME, FALSE, WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_DLGMODALFRAME);
        genislik  = r.right - r.left;
        yukseklik = r.bottom - r.top;
    }
    SetWindowPos(g_deg.pencere, HWND_TOPMOST,
                 alan.left + (alan.right - alan.left - genislik) / 2,
                 alan.top  + (alan.bottom - alan.top - yukseklik) / 3,
                 genislik, yukseklik, 0);

    DegistiriciListeyiDoldur();
    ShowWindow(g_deg.pencere, SW_SHOW);
    SetForegroundWindow(g_deg.pencere);       /* kısayol bize ön plan hakkı verir */
    SetFocus(g_deg.arama);
}

static BOOL CALLBACK SiraTopla(HWND h, LPARAM l)
{
    int *n = (int *)l;
    if (*n < LISTE_EN_FAZLA && AltTabPenceresiMi(h) && !IsIconic(h) && !UstteMi(h))
        g_sira[(*n)++] = h;
    return TRUE;
}

/* Ctrl+Alt+Aşağı / Yukarı */
static void SiraylaGec(BOOL asagi)
{
    HWND on = GetForegroundWindow(), hedef = NULL;
    int  n = 0, i;

    EnumWindows(SiraTopla, (LPARAM)&n);
    if (n == 0) return;
    if (asagi) {
        for (i = 0; i < n; ++i)
            if (g_sira[i] != on) { hedef = g_sira[i]; break; }
    } else {
        hedef = g_sira[n - 1];
    }
    if (!hedef || hedef == on) return;

    SetForegroundWindow(hedef);
    /* Aşağı: öndeki pencereyi en alta gönder (tutturulmuş/hep üstte değilse). */
    if (asagi && on && TutturulanBul(on) < 0 && !UstteMi(on) && AltTabPenceresiMi(on))
        SetWindowPos(on, HWND_BOTTOM, 0, 0, 0, 0, SWP_BEKLEMEDEN);
}

/* ============================================================================
 * 15) KONTROL PANELİ
 * ----------------------------------------------------------------------------
 * İsteğe bağlı, küçük, klasik (XP tadında) bir ayar penceresi. Açmak için:
 * tepsi simgesine sol tık, sağ tık menüsünde "Kontrol paneli" ya da
 * TR-MEG.exe'yi ikinci kez çalıştırmak.
 *
 *   - Her özellik bir onay kutusuyla açılıp kapatılır; kapalı özelliğin
 *     kısayolu Windows'a hiç kaydedilmez. Durum sütunu "Açık", "Kapalı" ya
 *     da "Başka program kullanıyor" gösterir.
 *   - Tutturulmuş pencereler listelenir; buradan bırakılabilir, çift tıkla
 *     öne getirilebilir. (Başlıklar yalnızca panel açıkken okunur.)
 *   - Genel: yeşil kenarlık, Windows açılınca başlat.
 *
 * Tab ile denetimler arasında gezilir, Boşluk onay kutusunu değiştirir,
 * Esc paneli kapatır (IsDialogMessage).
 * ========================================================================== */
#define ID_OZ          100      /* 100..105: özellik onay kutuları */
#define ID_KISAYOL     120      /* 120..125: kısayol yazıları      */
#define ID_DURUM       140      /* 140..145: durum yazıları        */
#define ID_TLISTE      200
#define ID_BIRAK       201
#define ID_TUMUNU      202
#define ID_CERCEVE     300
#define ID_BASLANGIC   301
#define ID_BASLIK      400
#define ID_ALTBASLIK   401
#define ID_GIZLILIK    402
#define ID_SURUM       403
#define ID_GRUP_OZ     410
#define ID_GRUP_TUT    411
#define ID_GRUP_GENEL  412

#define PANEL_STIL     (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#define PANEL_GENISLIK 680      /* DIP (96 DPI'daki piksel) */
#define PANEL_YUKSEKLIK 586

static struct {
    HWND  pencere;
    HFONT font, kalin;
    int   durum[OZ_SAYISI];     /* 0 açık, 1 kapalı, 2 çakışma */
} g_panel;

static void PanelKapat(void)
{
    if (g_panel.pencere) {
        HWND p = g_panel.pencere;
        g_panel.pencere = NULL;
        DestroyWindow(p);
    }
    if (g_panel.font)  DeleteObject(g_panel.font);
    if (g_panel.kalin) DeleteObject(g_panel.kalin);
    memset(&g_panel, 0, sizeof(g_panel));
    BellekKirp();
}

/* Paneldeki her şeyi programın o anki durumuna göre günceller. */
static void PanelYenile(void)
{
    static const WCHAR *durumMetni[3] = { L"Açık", L"Kapalı", L"Başka program kullanıyor" };
    HWND  p = g_panel.pencere, liste, secili;
    WCHAR satir[220], baslik[180];
    int   oz, i, seciliSira = -1;

    if (!p) return;
    for (oz = 0; oz < OZ_SAYISI; ++oz) {
        CheckDlgButton(p, ID_OZ + oz, g_ozellikAcik[oz] ? BST_CHECKED : BST_UNCHECKED);
        g_panel.durum[oz] = OzellikteCakismaVar(oz) ? 2 : (g_ozellikAcik[oz] ? 0 : 1);
        SetDlgItemTextW(p, ID_DURUM + oz, durumMetni[g_panel.durum[oz]]);
    }
    CheckDlgButton(p, ID_CERCEVE,   g_cerceveAcik ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(p, ID_BASLANGIC, OtomatikBaslatmaAcikMi() ? BST_CHECKED : BST_UNCHECKED);
    EnableWindow(GetDlgItem(p, ID_BASLANGIC), g_yolGecerli);

    /* Yenilerken listedeki seçim kaybolmasın: seçili pencereyi hatırla. */
    liste = GetDlgItem(p, ID_TLISTE);
    {
        LRESULT s = SendMessageW(liste, LB_GETCURSEL, 0, 0);
        LRESULT k = (s == LB_ERR) ? -1 : SendMessageW(liste, LB_GETITEMDATA, (WPARAM)s, 0);
        secili = (k >= 0 && k < g_tutturulanSayisi) ? g_tutturulan[k].pencere : NULL;
    }
    TutturulanlariAyikla();
    SendMessageW(liste, LB_RESETCONTENT, 0, 0);
    if (g_tutturulanSayisi == 0) {
        LRESULT s = SendMessageW(liste, LB_ADDSTRING, 0,
                                 (LPARAM)L"(Tutturulmuş pencere yok. Bir pencereyi Ctrl+Alt+T ile tutturun.)");
        SendMessageW(liste, LB_SETITEMDATA, (WPARAM)s, (LPARAM)-1);
    }
    for (i = 0; i < g_tutturulanSayisi; ++i) {
        LRESULT s;
        GetWindowTextW(g_tutturulan[i].pencere, baslik, ARRAYSIZE(baslik));
        wsprintfW(satir, L"%s%s", g_gozAtAcik ? L"(göz at) " : L"", baslik[0] ? baslik : L"(başlıksız pencere)");
        s = SendMessageW(liste, LB_ADDSTRING, 0, (LPARAM)satir);
        SendMessageW(liste, LB_SETITEMDATA, (WPARAM)s, i);
        if (g_tutturulan[i].pencere == secili) seciliSira = (int)s;
    }
    /* Önceki seçim yoksa ilk tutturulan seçili gelsin; "Bırak" hep bir şeyle çalışsın. */
    if (g_tutturulanSayisi > 0)
        SendMessageW(liste, LB_SETCURSEL, (WPARAM)(seciliSira >= 0 ? seciliSira : 0), 0);
    /* Odaktaki düğme devre dışı kalacaksa odağı listeye ver; yoksa odak
     * kaybolur ve Tab/Esc çalışmaz. */
    if (g_tutturulanSayisi == 0 &&
        (GetFocus() == GetDlgItem(p, ID_BIRAK) || GetFocus() == GetDlgItem(p, ID_TUMUNU)))
        SetFocus(liste);
    EnableWindow(GetDlgItem(p, ID_BIRAK),  g_tutturulanSayisi > 0);
    EnableWindow(GetDlgItem(p, ID_TUMUNU), g_tutturulanSayisi > 0);
}

/* Denetimleri DPI'ya göre yerleştirir; konum verilmezse panel ekranın
 * ortasına konur. DPI değişince (başka ölçekli monitöre taşıma) de çağrılır. */
static void PanelYerlesim(UINT dpi, int x, int y)
{
    HWND  p = g_panel.pencere, c;
    HFONT eskiFont = g_panel.font, eskiKalin = g_panel.kalin;
    RECT  r;
    int   oz, gy, m = 12, w = PANEL_GENISLIK;

#define YER(id, X, Y, W, H) MoveWindow(GetDlgItem(p, (id)), Olcek((X), dpi), Olcek((Y), dpi), \
                                       Olcek((W), dpi), Olcek((H), dpi), FALSE)
    g_panel.font  = KlasikFont(dpi, 9, FALSE);
    g_panel.kalin = KlasikFont(dpi, 14, TRUE);
    for (c = GetWindow(p, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
        SendMessageW(c, WM_SETFONT, (WPARAM)(GetDlgCtrlID(c) == ID_BASLIK ? g_panel.kalin : g_panel.font), FALSE);
    if (eskiFont)  DeleteObject(eskiFont);
    if (eskiKalin) DeleteObject(eskiKalin);

    YER(ID_BASLIK,    m, 10, w - 2 * m, 28);
    YER(ID_ALTBASLIK, m, 40, w - 2 * m, 18);

    gy = 66;                                                   /* Özellikler */
    YER(ID_GRUP_OZ, m, gy, w - 2 * m, 24 + OZ_SAYISI * 26 + 8);
    for (oz = 0; oz < OZ_SAYISI; ++oz) {
        int sy = gy + 22 + oz * 26;
        YER(ID_OZ + oz,      m + 12,  sy,     290, 22);
        YER(ID_KISAYOL + oz, m + 310, sy + 3, 150, 18);
        YER(ID_DURUM + oz,   m + 466, sy + 3, w - 2 * m - 478, 18);
    }

    gy += 24 + OZ_SAYISI * 26 + 8 + 10;                         /* Tutturulmuş pencereler */
    YER(ID_GRUP_TUT, m, gy, w - 2 * m, 150);
    YER(ID_TLISTE,   m + 12, gy + 22, w - 2 * m - 24, 82);
    YER(ID_BIRAK,    m + 12, gy + 112, 110, 26);
    YER(ID_TUMUNU,   m + 128, gy + 112, 130, 26);

    gy += 150 + 10;                                            /* Genel */
    YER(ID_GRUP_GENEL, m, gy, w - 2 * m, 78);
    YER(ID_CERCEVE,    m + 12, gy + 22, w - 2 * m - 24, 22);
    YER(ID_BASLANGIC,  m + 12, gy + 46, w - 2 * m - 24, 22);

    gy += 78 + 10;
    YER(ID_GIZLILIK, m, gy, w - 2 * m, 18);
    YER(ID_SURUM,    m, gy + 30, 300, 18);
    YER(IDOK,        w - m - 100, gy + 24, 100, 28);
#undef YER

    SetRect(&r, 0, 0, Olcek(w, dpi), Olcek(PANEL_YUKSEKLIK, dpi));
    AdjustWindowRectEx(&r, PANEL_STIL, FALSE, 0);
    if (x < 0) {                                               /* ekranın ortası */
        MONITORINFO mi;
        memset(&mi, 0, sizeof(mi));
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(p, MONITOR_DEFAULTTOPRIMARY), &mi);
        x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - (r.right - r.left)) / 2;
        y = mi.rcWork.top  + (mi.rcWork.bottom - mi.rcWork.top - (r.bottom - r.top)) / 2;
    }
    SetWindowPos(p, NULL, x, y, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
    InvalidateRect(p, NULL, TRUE);
}

static LRESULT CALLBACK PanelIslevi(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg) {
    case WM_COMMAND: {
        int  id = LOWORD(w);
        BOOL isaretli = IsDlgButtonChecked(h, id) == BST_CHECKED;
        if (id >= ID_OZ && id < ID_OZ + OZ_SAYISI && HIWORD(w) == BN_CLICKED) {
            OzellikAyarla(id - ID_OZ, isaretli);
            PanelYenile();
        } else if (id == ID_CERCEVE && HIWORD(w) == BN_CLICKED) {
            CerceveAyariniUygula(isaretli);
        } else if (id == ID_BASLANGIC && HIWORD(w) == BN_CLICKED) {
            OtomatikBaslatmaAyarla(isaretli);
            PanelYenile();
        } else if (id == ID_BIRAK || (id == ID_TLISTE && HIWORD(w) == LBN_DBLCLK)) {
            HWND    liste = GetDlgItem(h, ID_TLISTE);
            LRESULT s = SendMessageW(liste, LB_GETCURSEL, 0, 0);
            LRESULT i = (s == LB_ERR) ? -1 : SendMessageW(liste, LB_GETITEMDATA, (WPARAM)s, 0);
            if (i >= 0 && i < g_tutturulanSayisi) {
                if (id == ID_BIRAK) {
                    PencereyiBirak((int)i);
                    TepsiIpucuGuncelle();
                } else {
                    SetForegroundWindow(g_tutturulan[i].pencere);    /* çift tık: öne getir */
                }
            }
        } else if (id == ID_TUMUNU) {
            TumunuBirak();
        } else if (id == IDOK || id == IDCANCEL) {
            PanelKapat();
        }
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        int id = GetDlgCtrlID((HWND)l);
        if (id >= ID_DURUM && id < ID_DURUM + OZ_SAYISI) {
            static const COLORREF renk[3] = { RGB(0, 128, 0), RGB(128, 128, 128), RGB(200, 0, 0) };
            SetTextColor((HDC)w, renk[g_panel.durum[id - ID_DURUM]]);
            SetBkColor((HDC)w, GetSysColor(COLOR_BTNFACE));
            return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
        }
        break;
    }
    case WM_ACTIVATE:
        if (LOWORD(w) != WA_INACTIVE) {
            HWND odak = GetFocus();
            PanelYenile();                              /* dışarıda değişen durumu yansıt */
            if (!odak || !IsChild(h, odak) || !IsWindowEnabled(odak))
                SetFocus(GetDlgItem(h, ID_OZ));         /* odak hep panelin içinde kalsın */
            return 0;
        }
        break;
    case WM_DPICHANGED: {
        const RECT *onerilen = (const RECT *)l;
        PanelYerlesim(HIWORD(w), onerilen->left, onerilen->top);
        return 0;
    }
    case WM_CLOSE:
        PanelKapat();
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}

static void PanelAc(void)
{
    POINT       imlec;
    MONITORINFO mi;
    HWND        p;
    int         oz;

    if (g_panel.pencere) {
        ShowWindow(g_panel.pencere, SW_RESTORE);
        SetForegroundWindow(g_panel.pencere);
        PanelYenile();
        return;
    }

    /* Fare imlecinin bulunduğu ekranda aç. */
    GetCursorPos(&imlec);
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(imlec, MONITOR_DEFAULTTOPRIMARY), &mi);

    p = CreateWindowExW(0, PANEL_SINIFI, L"TR-MEG Kontrol Paneli", PANEL_STIL,
                        mi.rcWork.left, mi.rcWork.top, 100, 100, NULL, NULL,
                        GetModuleHandleW(NULL), NULL);
    if (!p) return;
    g_panel.pencere = p;
    SendMessageW(p, WM_SETICON, ICON_SMALL, (LPARAM)g_ikon);
    SendMessageW(p, WM_SETICON, ICON_BIG,   (LPARAM)g_ikon);

    /* Denetimler (sekme sırası = oluşturma sırası). Grup kutuları en sonda
     * oluşturulur ki içlerindeki denetimlerin altında kalsınlar. */
    DenetimOlustur(p, 0, L"STATIC", L"TR-MEG", SS_LEFT, ID_BASLIK, NULL);
    DenetimOlustur(p, 0, L"STATIC",
                   L"Ekran görüntüsü, Türkçe karakter ve pencere araçları. Her şey bu bilgisayarda kalır.",
                   SS_LEFT, ID_ALTBASLIK, NULL);
    for (oz = 0; oz < OZ_SAYISI; ++oz) {
        DenetimOlustur(p, 0, L"BUTTON", g_ozellikler[oz].ad, BS_AUTOCHECKBOX | WS_TABSTOP, ID_OZ + oz, NULL);
        DenetimOlustur(p, 0, L"STATIC", g_ozellikler[oz].kisayol, SS_LEFT, ID_KISAYOL + oz, NULL);
        DenetimOlustur(p, 0, L"STATIC", L"", SS_LEFT, ID_DURUM + oz, NULL);
    }
    DenetimOlustur(p, WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                   WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_HASSTRINGS,
                   ID_TLISTE, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Bırak",        BS_PUSHBUTTON | WS_TABSTOP, ID_BIRAK, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Tümünü bırak", BS_PUSHBUTTON | WS_TABSTOP, ID_TUMUNU, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Tutturulan pencerenin kenarlığını yeşil yap (Windows 11)",
                   BS_AUTOCHECKBOX | WS_TABSTOP, ID_CERCEVE, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Windows açılınca başlat",
                   BS_AUTOCHECKBOX | WS_TABSTOP, ID_BASLANGIC, NULL);
    DenetimOlustur(p, 0, L"STATIC",
                   L"İnternet bağlantısı yok  \x00B7  Klavye dinlenmez  \x00B7  Kayıt tutulmaz  \x00B7  Görüntüler yalnızca panoya",
                   SS_LEFT, ID_GIZLILIK, NULL);
    DenetimOlustur(p, 0, L"STATIC", L"TR-MEG v" SURUM L"  \x00B7  Açık kaynak (MIT)", SS_LEFT, ID_SURUM, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Kapat", BS_DEFPUSHBUTTON | WS_TABSTOP, IDOK, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Özellikler",             BS_GROUPBOX, ID_GRUP_OZ, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Tutturulmuş pencereler", BS_GROUPBOX, ID_GRUP_TUT, NULL);
    DenetimOlustur(p, 0, L"BUTTON", L"Genel",                  BS_GROUPBOX, ID_GRUP_GENEL, NULL);

    PanelYerlesim(PencereDpi(p), -1, -1);
    PanelYenile();
    ShowWindow(p, SW_SHOW);
    SetForegroundWindow(p);
    SetFocus(GetDlgItem(p, ID_OZ));
}

/* ============================================================================
 * 16) KISAYOL YÖNLENDİRME VE ÖZELLİK TEMİZLİĞİ
 * ========================================================================== */
static void KisayolCalistir(const KISAYOL *k)
{
    switch (k->islem) {
    case IS_KARAKTER: KarakterGonder(k->karakter); break;
    case IS_EKRAN:    EkranGoruntusuBaslat();      break;
    case IS_TUTTUR:   TutturDegistir();            break;
    case IS_GOZAT:    GozAtDegistir();             break;
    case IS_DEGISTIRICI: DegistiriciAc();          break;
    case IS_ASAGI:    SiraylaGec(TRUE);            break;
    case IS_YUKARI:   SiraylaGec(FALSE);           break;
    }
}

/* Bir özellik panelden kapatılınca, o özelliğin bıraktığı izleri temizler. */
static void OzellikKapanirken(int oz)
{
    if (oz == OZ_DEGISTIRICI) {
        DegistiriciKapat();
    } else if (oz == OZ_TUTTUR) {
        TumunuBirak();
    } else if (oz == OZ_GOZAT && g_gozAtAcik) {
        GozAtKapat();
        TepsiIpucuGuncelle();
    }
}

/* ============================================================================
 * 17) GİZLİ PENCERENİN MESAJ İŞLEYİCİSİ
 * ----------------------------------------------------------------------------
 * Pencere hiç gösterilmez; yalnızca mesaj almak için vardır. HWND_MESSAGE
 * yerine gizli bir üst düzey pencere kullanılmasının nedeni: Gezgin
 * (explorer.exe) yeniden başlarsa yayınlanan "TaskbarCreated" mesajı yalnızca
 * üst düzey pencerelere ulaşır; simgeyi yeniden eklemek için bu gerekir.
 * ========================================================================== */
static LRESULT CALLBACK PencereIslevi(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    if (g_taskbarCreated != 0 && msg == g_taskbarCreated) {
        TepsiSimgesiEkle();
        return 0;
    }

    switch (msg) {
    case WM_TIMER:
        /* Kısa süreli renk yenileme (bölüm 12, "renk koruma"): en fazla
         * 5 kez çalışır, sonra kendini kapatır. */
        if (w == ZMN_RENK) {
            if (--g_renkTekrari <= 0) KillTimer(h, ZMN_RENK);
            RenkleriYenile();
        }
        return 0;

    case WM_HOTKEY: {
        /* Windows bize yalnızca kısayol kimliğini söyler; başka tuş görmeyiz. */
        int i = (int)w - 1;
        if (i >= 0 && i < KISAYOL_SAYISI && g_ozellikAcik[g_kisayollar[i].ozellik])
            KisayolCalistir(&g_kisayollar[i]);
        return 0;
    }

    case WM_TEPSI:
        if (LOWORD(l) == WM_RBUTTONUP || LOWORD(l) == WM_CONTEXTMENU)
            MenuGoster();
        else if (LOWORD(l) == WM_LBUTTONUP)
            PanelAc();
        return 0;

    case WM_ZATEN_CALISIYOR:
        /* TR-MEG.exe ikinci kez çalıştırıldı: kontrol panelini aç. */
        PanelAc();
        return 0;

    case WM_CLOSE:
        DestroyWindow(h);
        return 0;

    case WM_DESTROY:
        /* Çıkış temizliği: açık seçim ekranı, tutturulan pencereler,
         * kısayol kayıtları, tepsi simgesi. */
        PanelKapat();
        SecimKapat();
        DegistiriciKapat();
        TumunuBirak();
        KisayollariSil();
        TepsiSimgesiSil();
        if (g_ikonBizim && g_ikon) DestroyIcon(g_ikon);
        g_ikon = NULL;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}

/* ============================================================================
 * 18) ANA AKIŞ
 * ========================================================================== */

/* Monitör başına DPI farkındalığı (Per-Monitor V2). Farklı ölçekli
 * monitörlerde ekran görüntüsü gerçek piksellerle, bulanıklaşmadan alınır.
 * İşlev Windows 10 1703'ten beri var; daha eskiyse eski yönteme düşülür.
 * GetProcAddress ile çağrılır ki eski sistemde program açılmamazlık etmesin. */
static void DpiFarkindaligiAc(void)
{
    typedef BOOL (WINAPI *DPI_ISLEVI)(DPI_AWARENESS_CONTEXT);
    HMODULE    user32 = GetModuleHandleW(L"user32.dll");
    DPI_ISLEVI islev  = user32 ? (DPI_ISLEVI)GetProcAddress(user32, "SetProcessDpiAwarenessContext") : NULL;
    if (!islev || !islev(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
        SetProcessDPIAware();
}

/* "TR-MEG.exe /panel": masaüstü kısayolu için. Program kapalıysa açılır ve
 * paneli gösterir; açıksa (ikinci kopya) zaten paneli açtırır. Windows
 * açılışındaki başlatmada parametre yoktur, panel açılmaz. */
static BOOL PanelIstendiMi(void)
{
    const WCHAR *k = GetCommandLineW();
    if (*k == L'"') {                              /* tırnaklı exe yolunu atla */
        for (++k; *k && *k != L'"'; ++k) ;
        if (*k) ++k;
    } else {
        while (*k && *k != L' ' && *k != L'\t') ++k;
    }
    while (*k == L' ' || *k == L'\t') ++k;
    return lstrcmpiW(k, L"/panel") == 0 || lstrcmpiW(k, L"-panel") == 0;
}

static int AnaProgram(void)
{
    HINSTANCE   hi = GetModuleHandleW(NULL);
    HANDLE      mutex;
    WNDCLASSEXW wc;
    MSG         msg;

    /* Tek kopya: aynı adlı mutex zaten varsa başka bir kopya çalışıyordur.
     * O kopyaya kontrol panelini açmasını söyleyip çıkarız. */
    mutex = CreateMutexW(NULL, FALSE, MUTEX_ADI);
    if (!mutex) return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND eski = FindWindowW(PENCERE_SINIFI, NULL);
        if (eski) {
            /* Çalışan kopyanın paneli öne getirebilmesi için ona izin ver
             * (kullanıcı bizi başlattığı için ön plan hakkı bizde). */
            DWORD pid = 0;
            GetWindowThreadProcessId(eski, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(eski, WM_ZATEN_CALISIYOR, 0, 0);
        }
        CloseHandle(mutex);
        return 0;
    }

    /* Yüksek DPI / çoklu monitörde tepsi ikonu ve ekran görüntüsü net olsun. */
    DpiFarkindaligiAc();

    /* Run kaydına yazılacak değer: tırnak içinde exe'nin tam yolu. */
    {
        static WCHAR yol[MAX_PATH * 2];
        DWORD n = GetModuleFileNameW(NULL, yol, ARRAYSIZE(yol));
        if (n > 0 && n < ARRAYSIZE(yol)) {
            lstrcpyW(g_runDegeri, L"\"");
            lstrcatW(g_runDegeri, yol);
            lstrcatW(g_runDegeri, L"\"");
            g_yolGecerli = TRUE;
        }
    }

    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    memset(&wc, 0, sizeof(wc));
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = PencereIslevi;
    wc.hInstance     = hi;
    wc.lpszClassName = PENCERE_SINIFI;
    if (!RegisterClassExW(&wc)) { CloseHandle(mutex); return 1; }

    /* Ekran görüntüsü seçim penceresinin sınıfı: her zeminde görünen
     * siyah-beyaz artı (+) imleç (bkz. ArtiImlecOlustur). */
    wc.lpfnWndProc   = SecimIslevi;
    wc.lpszClassName = SECIM_SINIFI;
    wc.hCursor       = ArtiImlecOlustur(hi);
    if (!RegisterClassExW(&wc)) { CloseHandle(mutex); return 1; }

    /* Pencere değiştirici: klasik gri (3B yüz rengi) arka plan. */
    wc.lpfnWndProc   = DegistiriciIslevi;
    wc.lpszClassName = DEGISTIRICI_SINIFI;
    wc.hCursor       = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    if (!RegisterClassExW(&wc)) { CloseHandle(mutex); return 1; }

    /* Kontrol paneli: aynı klasik gri arka plan. */
    wc.lpfnWndProc   = PanelIslevi;
    wc.lpszClassName = PANEL_SINIFI;
    if (!RegisterClassExW(&wc)) { CloseHandle(mutex); return 1; }

    /* WS_POPUP + gösterilmiyor + WS_EX_TOOLWINDOW: ekranda ve görev
     * çubuğunda hiçbir şey görünmez. */
    g_pencere = CreateWindowExW(WS_EX_TOOLWINDOW, PENCERE_SINIFI, UYGULAMA_ADI, WS_POPUP,
                                0, 0, 0, 0, NULL, NULL, hi, NULL);
    if (!g_pencere) { CloseHandle(mutex); return 1; }

    g_ikon = IkonOlustur();
    g_ikonBizim = (g_ikon != NULL);
    if (!g_ikon) g_ikon = LoadIconW(NULL, IDI_APPLICATION);

    EskiBaslangicKaydiniTasi();
    AyarlariYukle();
    KisayollariKaydet();
    TepsiSimgesiEkle();
    BellekKirp();
    if (PanelIstendiMi()) PanelAc();

    /* Mesaj döngüsü: GetMessage mesaj gelene kadar iş parçacığını uyutur.
     * Sürekli çalışan zamanlayıcı ya da yoklama yok; boşta CPU kullanımı %0.
     * (Tek istisna: tutturulmuş pencere varken, pencere değişiminden sonra
     * 0,5 sn süren renk yenileme; bkz. bölüm 12.) */
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        /* Kontrol paneli açıksa Tab / Boşluk / Esc gibi iletişim kutusu
         * tuşlarını Windows'un yerleşik işleyicisi karşılasın. */
        if (g_panel.pencere && IsDialogMessageW(g_panel.pencere, &msg))
            continue;
        /* TranslateMessage: yalnızca KENDİ pencerelerimize (arama kutusu,
         * kontrol paneli) gelen tuşları karaktere çevirir. Diğer
         * programların tuşları bu kuyruğa hiç gelmez. */
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CloseHandle(mutex);
    return 0;
}

/* CRT olmadığı için giriş noktası doğrudan budur (/ENTRY:Giris).
 * main/WinMain yerine çalışır ve süreci ExitProcess ile bitirir. */
void WINAPI Giris(void)
{
    ExitProcess((UINT)AnaProgram());
}
