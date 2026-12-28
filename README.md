# TerraCore RC

**20-channel ESP32 receiver and Android control panel for scale trucks and construction equipment.**

[Polski](docs/quick-start.pl.md) · [Android](android/README.pl.md) · [Wiring and firmware](firmware/README.pl.md) · [Default profiles](firmware/configs/rx20-default.json)

Drive and steer with a Bluetooth gamepad. Use your phone to configure channel mixing, switch on work lights or sound the horn. The phone connects directly to the ESP32 over Wi-Fi. You can try the interface in Polish, English or German offline before wiring a model.

![TerraCore Control in offline demo mode showing the connection screen and accessory panel](docs/images/terracore-control.png)

## What runs where

| Component | Role |
| --- | --- |
| [TerraCore RX20](firmware/) · 0.2 | Reads gamepad input through Bluepad32 and generates 20 RC signals at 50 Hz using two PCA9685 boards. |
| [TerraCore Control](android/) · 0.5.0 | Edits four vehicle profiles with up to eight mixers each. Imports and exports JSON and controls accessories on CH10–20. |
| Onboard web interface | Configures the receiver from a browser at `http://192.168.4.1` on its local network. |

The accessory panel has 12 buttons on 11 channels. Hazard lights use both indicators. The phone cannot arm the receiver or drive the vehicle. Live accessories require an armed receiver and a connected gamepad. A Wi-Fi disconnect can leave lights on.

## Try it without hardware

[![Launch Demo](https://img.shields.io/badge/▶_Launch_Interactive_Demo-FFB800?style=for-the-badge&logoColor=black)](https://doniu112.github.io/TerraCore-RC/android/app/src/main/assets/index.html)

Choose **Polski**, **English** or **Deutsch** on the welcome screen. The panel starts in your device language, falling back to English. It remembers your selection when local storage is available. Profile and channel names stay as entered. The receiver’s built-in configuration page is still in Polish.

| Language | Start demo | Open accessories | Swap two buttons |
| --- | --- | --- | --- |
| Polski | Otwórz demo offline | Pilot | Zmień układ |
| English | Open offline demo | Remote | Rearrange |
| Deutsch | Offline-Demo öffnen | Bedienfeld | Anordnen |

**English** — To try the demo locally, download the repository and open `android/app/src/main/assets/index.html` in a browser. Use the Android app for a real receiver. Disconnect drive and pump power before configuration.

**Deutsch** — Lade das Repository herunter und öffne `android/app/src/main/assets/index.html` im Browser. Für einen echten Empfänger benötigst du die Android-App. Trenne Antrieb und Pumpe vor der Konfiguration vom Strom.

**Polski** — Pobierz repozytorium i otwórz `android/app/src/main/assets/index.html` w przeglądarce. Do połączenia z odbiornikiem użyj aplikacji na Androida. Przed konfiguracją odłącz zasilanie napędu i pompy.

## Build and bench test

**Prototype.** Disconnect power to motors, pumps and actuators before configuration or arming tests. Check output pulses and loss-of-signal behavior with a logic analyzer first. Use a physical power cutoff. The software timeout alone cannot guarantee a safe stop.

- **Android** — Open `android/` with Android Studio, JDK 17, Android SDK 35 and Gradle 8.9. Run `gradle :app:assembleDebug` there. No Gradle wrapper is bundled.
- **Receiver** — The target is a FireBeetle 2 ESP32-UE (DFR1140). From the repository root, run `python firmware/prepare_platformio.py`. This requires Git and internet access. Open the generated `rx20-platformio/` folder in PlatformIO and build the `esp32dev` environment. The script copies sources once. Use a new destination after editing them.
- **Outputs** — Connect SDA to GPIO21, SCL to GPIO22 and shared OE to GPIO26 with a verified pull-up to 3.3 V. Board 0x40 serves CH1–16 and 0x41 serves CH17–20. Use separate power for loads and a common signal ground. RC outputs require compatible controllers or switches.
- **Network** — Read the generated password from the serial monitor at 115200 baud. Join `RC20-CONFIG` and choose **Połącz z odbiornikiem**. Keep the network private. Local HTTP has no separate user authentication.

## Verification and compatibility

Desktop tests cover the receiver core, light logic and browser interface with a simulated receiver. Full firmware builds, physical Android devices and the assembled electronics still require verification. The test APK is signed with a development key.

Existing RC20 users can keep receiver 0.2. The Android package ID `pl.rc20.panel`, Wi-Fi network and RC20 schema 1 are unchanged. Back up profiles before upgrading.

## Dependencies

The firmware setup downloads the [Bluepad32 ESP-IDF and Arduino template](https://github.com/ricardoquesada/esp-idf-arduino-bluepad32-template). Review the licenses of the template and its dependencies before redistributing binaries.
