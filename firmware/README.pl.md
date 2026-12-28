# TerraCore RX20 v0.2 – uniwersalny odbiornik do modeli RC

Sprzęt docelowy – FireBeetle 2 ESP32-UE DFR1140 + dwa PCA9685.
Obsługa Bluetooth przez Bluepad32, 20 kanałów impulsów RC 50 Hz, 4 profile, 8
mikserów na profil, konfiguracja Wi-Fi w przeglądarce, NVS, JSON, failsafe 100 ms.

**Status wersji:** prototyp kodu źródłowego do kompilacji i testów stanowiskowych.
Nie jest gotowym produktem ani zamiennikiem certyfikowanej aparatury RC.
Nie wgrywaj pliku BIN 4x3D. Ten program ma własny format konfiguracji.

## 1. Przygotowanie PlatformIO

Bluepad32 wymaga własnego stosu Bluetooth i właściwego środowiska kompilacji;
nie wystarczy dodać go jako zwykłą bibliotekę do standardowego Arduino/ESP32.

1. Zainstaluj Git, Python 3, VS Code i rozszerzenie PlatformIO.
2. Rozpakuj ZIP. Otwórz terminal w katalogu firmware.
3. Uruchom `python prepare_platformio.py` (Windows: `py prepare_platformio.py`, jeśli tak działa Python).
   Skrypt klonuje oficjalny szablon ESP-IDF + Arduino + Bluepad32, kopiuje
   nasze źródła i dopisuje komponent json. Nie nadpisuje istniejącego projektu.
   Wymaga Internetu. Zapisuje identyfikator rewizji pobranego szablonu.
4. Otwórz nowy katalog rx20-platformio w VS Code. Wybierz środowisko `esp32dev`.
5. Uruchom Build, a następnie (tylko po pomyślnej kompilacji i odłączeniu
   zasilania napędów) Upload and Monitor, prędkość 115200.

**Alternatywnie ręcznie:** `git clone --recursive https://github.com/ricardoquesada/esp-idf-arduino-bluepad32-template.git rx20-platformio`.
Skopiuj wszystkie pliki katalogu main z tego ZIP do main szablonu (zastąp
sketch.cpp, zachowaj pozostałe pliki upstream). W main/CMakeLists.txt dopisz
`"json"` do listy REQUIRES w idf_component_register. Użyj środowiska esp32dev.
Szablon zmienia się w czasie; jeśli kompilacja wykaże niezgodność, nie wyłączaj
TLS ani nie omijaj błędów. Sprawdź log kompilacji.
Profil esp32dev jest przyjętym punktem startowym dla klasycznego ESP32.
Nie zmieniałem mapy flash ani PSRAM bez testów na fizycznej płytce.
W razie zbyt małej partycji aplikacji trzeba dostosować partycje do rzeczywistej
pamięci 16 MB i wersji ESP-IDF/Arduino; nie zmieniać na ślepo.

## 2. Połączenia elektryczne

| FireBeetle 2 ESP32-UE | PCA9685 #1 (0x40) | PCA9685 #2 (0x41) |
|---|---|---|
| 3V3 | VCC (logika) | VCC (logika) |
| GND | GND | GND |
| GPIO21 / SDA | SDA | SDA |
| GPIO22 / SCL | SCL | SCL |
| GPIO26 | OE | OE |
| — | A0=0, pozostałe A=0 | A0=1, pozostałe A=0 |
| Zasilanie mocy osobno | V+ wg osprzętu | V+ wg osprzętu |

- Na wspólnej linii OE obowiązkowo podciąganie do 3,3 V (np. 10 kΩ, o ile
  moduły nie mają konkurencyjnego pull-down). Zmierz, czy OE jest HIGH w czasie
  resetu i przed uruchomieniem programu; jeżeli nie, popraw sprzęt. OE HIGH
  odcina impulsy. Niektóre moduły mogą wymagać modyfikacji pull-down na OE.
- Dwa adresy muszą być różne. Sprawdź zworki adresowe i skan I2C.
- CH1–16 = PCA #1 wyjścia 0–15; CH17–20 = PCA #2 wyjścia 0–3.
  Nieużywane wyjścia drugiego układu są FULL_OFF.
- VCC to logika PCA (3,3 V). V+ to osobny przewód zasilania serw, nie wejście
  logiki. Nie wolno podłączać akumulatora 3S do pinów logiki ESP32/PCA9685.
- Serwa z osobnego właściwie dobranego BEC; ESC i zawory według ich dokumentacji.
  Wspólna masa sygnałowa. Nie łącz równolegle wyjść dwóch niezależnych BEC.
- Zasilanie silników, pompy i osprzętu nie przepływa przez FireBeetle ani PCA.
  Wyjście PCA to sygnał RC, nie sterownik silnika/MOSFET/zaworu.
- Zastosuj fizyczny wyłącznik zasilania napędu i pompy, dostępny z zewnątrz.
  Przy nieobecnym sterowniku PWM (OE HIGH) reakcja ESC zależy od samego ESC.
  Nie jest to gwarantowane zatrzymanie bez fizycznego zabezpieczenia.
- Płytki PCA9685 mają lokalne oscylatory; domyślne 25 MHz to przybliżenie.
  Zmierz impuls neutralny i częstotliwość oscyloskopem lub analizatorem,
  w razie potrzeby ustaw OSC0_HZ i OSC1_HZ w Pca9685.h. Typowy neutralny
  impuls RC to ok. 1500 mikrosekund, a nie nanosekund.

## 3. Konfiguracja i uruchomienie

Pierwszy start: brak zapisanej konfiguracji = OE HIGH i brak impulsów.
Połączenie Wi-Fi: **RC20-CONFIG**, hasło losowane przy starcie i drukowane
w monitorze szeregowym 115200. Adres zwykle **http://192.168.4.1/**.
W Galaxy S23 zaakceptuj połączenie z siecią bez Internetu.
Panel działa na ESP32 bez chmury ani aplikacji Android.

1. Odłącz zasilanie napędów, pompy i siłowników; testuj sam sygnał PWM.
2. Sparuj kontroler: DualSense – PS+Create, Xbox – przycisk parowania.
   Program wymaga jednego aktywnego kontrolera. Sprawdź zgodność przycisków
   w sekcji Wejścia kontrolera. Obsługa zależy od wersji kontrolera, firmware
   i Bluepad32; nie każdy stary pad Xbox ma Bluetooth.
3. Wybierz profil. Profil Volvo/Unimog to tylko przykład do testów; dostosuj
   min, center, max, safe oraz sposób sterowania dla KAŻDEGO podłączonego ESC
   i serwa. Dla regulatora jednokierunkowego neutral nie musi wynosić 1500 µs.
   Pompa jest domyślnie OFF.
4. Kliknij Zastosuj. Zmiany rozbrajają i wyłączają OE aż do zapisu.
5. Zapisz w pamięci, tylko przy odłączonym napędzie. Odbiornik wyśle wartości
   safe i pozostanie rozbrojony. 0 oznacza bez impulsów, OFF zawsze brak PWM.
6. Przy neutralnych drążkach i spustach przytrzymaj LB+RB+Y przez 1 sekundę,
   następnie zwolnij wszystkie trzy. Dla DualSense: L1+R1+trójkąt.
   Rozbrojenie: LB+RB+B (DualSense L1+R1+kółko). Kombinacje są zarezerwowane.
7. Dopiero po testach z analizatorem podłącz serwo bez mechanicznego obciążenia,
   potem ESC z kołami uniesionymi i zabezpieczony model. Test łączności wykonaj
   z napędem odłączonym: wyłącz pad; nie wolno automatycznie wznowić ruchu.
   Sprawdź zachowanie ESC również po zaniku impulsu i resecie ESP32.

**Failsafe:** sterownik przechodzi na wartości safe po 100 ms od ostatniego
raportu Bluetooth, albo wcześniej przy wykryciu rozłączenia. Czas na
fizycznym wyjściu jest powiększony o cykl sterowania (10 ms + I2C).
Rampa, timery, miksery i zatrzaski są resetowane. Re-arm jest ręczny.
Przy błędzie I2C program natychmiast ustawia OE HIGH i blokuje sterowanie do
restartu. Zawieszony ESP32 lub uszkodzenie sprzętu może zatrzymać program
bez zmiany impulsów w PCA; zewnętrzny watchdog sprzętowy i wyłącznik mocy
są konieczne, jeśli taka awaria mogłaby spowodować szkodę.
Nie wydłużaj timeoutu bez pomiarów ciągłości raportów; niektóre pady mogą
w połączeniu Wi-Fi powodować fałszywe rozbrojenia.

## 4. Funkcje kanałów / profile

- Pilot CH10–20 (patrz [instrukcja pilota](../docs/quick-start.pl.md)), OFF, proporcjonalny (osie −1…1; spusty 0…1), przeciwstawne dwa wejścia,
  chwilowy ON, ON/OFF zatrzask, F/R zatrzask, przyrostowy.
- Shift: kanał aktywny tylko przy naciśniętym wejściu pomocniczym.
- Skala, expo, martwa strefa, odwrócenie, rampa (czas pełnego przejścia
  od -100% do +100%), zakres 900–2100 µs, indywidualny safe.
- Timer działa w trybach dwa wejścia, chwilowy ON i F/R: zbocze przycisku
  uruchamia ograniczony czas wyjścia. Nie zastępuje sprzętowych krańcówek
  ani limitu prądu. Tryb z dwoma spustami analogowymi timer używa progu 50%.
- Miganie dodatniego sygnału: okres 200–10000 ms, wypełnienie 50%. Wymaga
  zewnętrznego przełącznika/sterownika reagującego na PWM, nie LED wprost.
- 8 mikserów na profil: sygnał źródłowy razy waga, dodany do kanału
  docelowego, ograniczony przed mapowaniem PWM. Miksery nie są rekurencyjne.
- 4 profile, aktywny wybierany z przeglądarki (zmiana rozbraja).
  Eksport i import pełnego zestawu w JSON, schemat RC20 v1, nie 4x3D.
- Ustawienia w NVS. Zmiana i zapis są oddzielne; niezapisany profil nie może
  uzbroić napędu. Wi-Fi działa także podczas jazdy; ciężkie przetwarzanie
  HTTP/JSON działa w oddzielnym zadaniu, nie w pętli sterowania.

## 5. Struktura kodu

- main/sketch.cpp: Bluetooth, stan uzbrojenia i failsafe, pętla, Wi-Fi,
  HTTP, zapis NVS, koordynacja z zadaniem sieciowym.
- ReceiverCore.h: modele danych i logika kanałów niezależne od ESP32.
- Pca9685.h: własny prosty sterownik rejestrów I2C dwóch modułów; bez
  Adafruit_PWMServoDriver; wspólny sprzętowy OE.
- ConfigJson.h: walidacja i serializacja JSON (cJSON z ESP-IDF).
- WebUi.h: lokalna strona konfiguracji w pamięci programu.
- tests/test_core.cpp: testy rdzenia na PC.
- tests/test_json.cpp: testy round-trip i odrzucania niepoprawnego JSON (wymaga cJSON).
- configs/rx20-default.json: przykładowa pełna konfiguracja do importu.

## 6. Testy i ograniczenia

Testy C++ (komputer, bez bibliotek Arduino):
`g++ -std=c++17 -Wall -Wextra -Werror tests/test_core.cpp -o test_core && ./test_core`
Sprawdzono program rdzenia, round-trip i walidację JSON przy użyciu biblioteki cJSON na PC oraz składnię JavaScript panelu. Pełnej kompilacji
ESP32 nie potwierdzono — środowisko robocze nie ma PlatformIO/ESP-IDF,
a próba pobrania szablonu nie przeszła weryfikacji certyfikatu TLS.
Nie testowano połączeń sprzętowych, współdziałania Wi-Fi/Bluetooth, zapasu pamięci przy eksporcie wszystkich profili ani czasu wyłączenia na rzeczywistym pojeździe.
Nie dodano pomiaru baterii, dźwięku I2S, SBUS, OTA, przełączania profili z pada
ani automatycznych świateł hamowania/cofania. Te elementy można dołożyć po
uruchomieniu wersji bazowej. Nie ma gwarancji zgodności z każdym osprzętem.

Źródła techniczne:
- https://github.com/ricardoquesada/esp-idf-arduino-bluepad32-template
- https://github.com/ricardoquesada/esp-idf-arduino-bluepad32-template/blob/main/main/sketch.cpp
- https://wiki.dfrobot.com/dfr1140/
- https://wiki.dfrobot.com/dfr1140/docs/23461
