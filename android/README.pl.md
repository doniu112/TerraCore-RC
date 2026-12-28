# TerraCore Control 0.4.0

Aplikacja Android dla odbiornika TerraCore RX20 v0.2. Java i lokalny interfejs HTML/CSS/JS osadzony w WebView. Aplikacja ma dodatkowy pilot akcesoriów opisany w [instrukcja pilota](../docs/quick-start.pl.md). Nie steruje jazdą ani nie uzbraja modelu. Do sterowania nadal służy pad.

## Uruchomienie

Zainstaluj testowy APK na Androidzie 8 lub nowszym, z aktualnym Android System WebView. Wybierz „Otwórz demo offline”. Domyślne profile pochodzą z TerraCore RX20 v0.2. W demo widzisz wartości failsafe, bez symulacji ruchu. Zmiany pozostają w pamięci sesji. Eksportuj JSON przed zamknięciem. Połączenie z prawdziwym odbiornikiem wczytuje jego konfigurację. Plik demo można później zaimportować przez zakładkę Zapis.

## Praca na odbiorniku

1. Rozbrój model i fizycznie odłącz zasilanie napędu, pompy oraz obciążonych siłowników. Sprawdź najpierw sygnały PWM na stanowisku.
2. Połącz się z zaufaną siecią RC20-CONFIG. Hasło wypisuje ESP32 po każdym uruchomieniu w monitorze szeregowym 115200. Pozostań w sieci bez internetu. Aplikacja używa adresu 192.168.4.1 przez lokalne HTTP. Firmware nie uwierzytelnia osobno klienta. Nie udostępniaj sieci innym osobom. Nie konfiguruj równocześnie przez przeglądarkę.
3. Naciśnij „Połącz z odbiornikiem”. Status pokazuje stan I²C, uzbrojenie i odczyty wejść. Zrób kopię w sekcji Zapis. Zmień profil, kanały lub miksery. Widoczne impulsy pochodzą z aktualnego profilu odbiornika. Rozwiń kanał, aby edytować. Nazwy mają limit 24 bajtów UTF-8.
4. W zakładce Zapis zastosuj konfigurację w ESP32. Potwierdzenie wymaga odczytu zwrotnego. Wyjścia pozostają zablokowane do zapisu w pamięci urządzenia. Jeśli ustawienia czekają już w RAM, wystarczy drugi przycisk. Zapis włącza wyjściowe impulsy failsafe, które zależnie od osprzętu mogą wywołać ruch. Po błędzie odczytaj konfigurację ponownie przed powtórzeniem operacji.
5. Pliki mają format RC20 schema 1. Importowana jest pełna konfiguracja czterech profili. Format 4x3D nie jest obsługiwany. Odczyt stanu co ok. 850 ms służy do diagnostyki. Failsafe realizuje ESP32.

## Projekt

Android Studio, Gradle 8.9, JDK 17 i Android SDK 35. Zainstaluj Gradle lub utwórz wrapper przez gradle wrapper --gradle-version 8.9 w katalogu projektu. Następnie gradle :app:assembleDebug. Gradle nadaje identyfikator pl.rc20.panel i wersję pakietu. Dostarczony APK zbudowano bezpośrednio przez ECJ, aapt2, D8, zipalign i apksigner z tymi samymi ustawieniami w manifeście. Ścieżki Gradle osobno nie uruchamiano. APK ma podpis testowy. Klucz nie jest dołączony, więc instalacja kompilacji podpisanej własnym kluczem może wymagać odinstalowania wcześniejszej wersji. Wyeksportuj zmiany przed odinstalowaniem.

Test panelu z katalogu projektu po instalacji Python, playwright i Chromium przez python -m playwright install chromium uruchom poleceniem python test_panel.py. Sprawdzono lokalnie w Chromium widok mobilny, profile, kanały, miksery oraz symulację API z blokadą zapisu. Nie przetestowano na urządzeniu Android, nie sprawdzono fizycznego ESP32, systemowego wyboru plików ani mostu Java–WebView w telefonie. Firmware RX20 v0.2 również wymaga weryfikacji sprzętowej i kompilacji.
