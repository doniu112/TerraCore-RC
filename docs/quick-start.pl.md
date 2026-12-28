# TerraCore RC

Steruj jazdą i skrętem z pada Bluetooth. W telefonie ustawisz kanały i miksery dla czterech modeli oraz obsłużysz oświetlenie i klakson. Do sprawdzenia układu przycisków wystarczy demo offline.

[Projekt](../README.md) · [Aplikacja](../android/README.pl.md) · [Podłączenie odbiornika](../firmware/README.pl.md)

![Widok aplikacji i pilota](images/terracore-control.png)

## TerraCore Control 0.4.0 + TerraCore RX20 0.2

Wersja 0.4.0 wprowadza nazwę TerraCore Control. Jeśli używasz już Receiver 0.2, ponowne wgrywanie programu do ESP32 jest zbędne.

Smart Kingpad był odniesieniem funkcjonalnym. Program wykorzystuje własny protokół Wi-Fi RC20 i indywidualne wyjścia RC. Brak transmisji KINGBUS i obsługi ETHOS. Do LED potrzebne są moduły przełączające sterowane sygnałem RC, z właściwym zasilaniem i ograniczeniem prądu. Klakson wymaga modułu dźwiękowego lub odpowiedniego przełącznika. Nie podłączaj odbiorników mocy do wyjść PWM.

## Pierwsze uruchomienie

1. Wykonaj kopię JSON profili v0.1. Zainstaluj aplikację. W demo offline otwórz Pilot. Możesz zamienić dwa kafelki w trybie Zmień układ. Układ jest zapisywany w telefonie. W demo wszystkie funkcje są dostępne, niezależnie od konfiguracji wyjść.
2. Przygotuj firmware z firmware według [instrukcji odbiornika](../firmware/README.pl.md). Interfejs pilota wymaga tej wersji. Przed aktualizacją i konfiguracją odłącz fizycznie zasilanie napędu, pompy oraz ruchomych elementów. Pozostaw odłączone przy testach sygnału i pierwszym uzbrojeniu. Sprawdź również zachowanie sprzętu przy braku PWM.
3. Połącz się z RC20-CONFIG i odczytaj urządzenie. W Status wybierz profil. W zakładce Pilot naciśnij Przypisz wolne CH10–20. Automatyka pomija nazwane, używane i mieszane kanały. Sprawdź rzeczywiste podłączenia wszystkich wyjść. Można też ręcznie wybrać tryb Pilot w Kanałach tylko dla wybranych funkcji. Dla usunięcia przypisania wybierz Wyłączony. Zastosuj i zapisz po weryfikacji.
4. W trybie Pilot sygnał nieaktywny to pole Failsafe (domyślnie 1500 µs przy automatycznym przypisaniu), aktywny to Maksimum (2000 µs). Dobierz oba do modułu. Safe 0 to brak impulsów. Pozostałe parametry kanału nie sterują pilotem. Miksery z tym kanałem są blokowane. Nie podłączaj do tych wyjść napędu, hydrauliki ani mechanizmów. Jeśli model ma już osobne wyjścia świateł przypisane do pada, zaplanuj przełożenie złączy. Nie łącz ze sobą dwóch wyjść sygnałowych.
5. Pilot działa tylko po zapisaniu profilu, z aktywnym padem i uzbrojonym RC20. Użyj neutralnych drążków, przytrzymaj LB+RB+Y przez sekundę i zwolnij. Rozbrojenie LB+RB+B. Przy DualSense odpowiednio L1+R1+trójkąt i L1+R1+kółko. Telefon nie uzbraja ani nie steruje jazdą. Sprawdź działanie przy odłączonym napędzie. Uzbrojenie umożliwia również działanie pozostałych kanałów modelu.
6. Przy zaniku Wi-Fi przełączniki zachowują stan. Klakson działa impulsowo przez ok. 400 ms. Wyłącz cały pilot wyłącza tylko te akcesoria. Rozbrojenie, błąd I²C lub utrata raportów pada kasują stan pilota. Stan w aplikacji odzwierciedla komendy odbiornika, bez czujnika potwierdzającego świecenie. Przy braku potwierdzenia połączenia sprawdź stan po ponownym odczycie. Korzystaj wyłącznie z własnej sieci RC20. Identyfikator sesji i licznik zmian zabezpieczają przed nieaktualnymi poleceniami, nie uwierzytelniają użytkownika.

| Funkcja | Kanał | PCA9685 / wyjście od 0 |
|---|---|---|
| Lewy | 10 | 0x40 / 9 |
| Prawy | 11 | 0x40 / 10 |
| Awaryjne | 10 + 11 | oba razem |
| Pozycyjne | 12 | 0x40 / 11 |
| Mijania | 13 | 0x40 / 12 |
| Drogowe | 14 | 0x40 / 13 |
| Przeciwmgłowe | 15 | 0x40 / 14 |
| Robocze przód | 16 | 0x40 / 15 |
| Robocze tył | 17 | 0x41 / 0 |
| Kogut | 18 | 0x41 / 1 |
| Kabina | 19 | 0x41 / 2 |
| Klakson | 20 | 0x41 / 3 |

Kierunkowskazy i awaryjne migają w cyklu 700 ms. Kogut otrzymuje sygnał włączenia, efekt obrotu realizuje moduł. Profile RC20 z trybem 7 wymagają v0.2. Dotychczasowy schemat profili zachowano dla odczytu v0.1.

## Weryfikacja

APK podpisano kluczem testowym. Przetestowano interfejs w Chromium z atrapą API oraz kod C++ silnika i LightPanel na PC. Nie przeprowadzono kompilacji całego firmware (dostęp do szablonu Bluepad32 zablokowany przez błąd TLS) ani prób na telefonie i pojeździe. W archiwum jest kod, bez BIN. Plik tests/test_panel.cpp można uruchomić jak tests/test_core.cpp. Panel WWW wbudowany w ESP32 służy do konfiguracji. Przyciski działają w aplikacji Android.
