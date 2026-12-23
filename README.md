# H-Radio Mini

*by inz.hebel*

[![Kompilacja](https://github.com/inzhebel/hRadio/actions/workflows/build.yml/badge.svg)](https://github.com/inzhebel/hRadio/actions/workflows/build.yml)
![ESP32](https://img.shields.io/badge/ESP32-Arduino-blue)
[![Licencja GPL-3.0](https://img.shields.io/badge/licencja-GPL--3.0-green)](LICENSE)

**Proste radio internetowe na ESP32: ekran LCD 1602, jedna gałka i strona WWW po polsku.**
Włączasz i gra. Bez aplikacji, konta i chmury.

*Simple ESP32 internet radio with a 16x2 LCD, a single rotary encoder and a Polish web interface. Based on yoRadio.*

![H-Radio Mini w czarnej obudowie, z niebieskim ekranem i jedną gałką](docs/radio.jpg)

## Co potrafi

- odtwarza stacje MP3, AAC i FLAC przez przetwornik I2S albo VS1053
- gra od razu po włączeniu i samo wznawia przerwany strumień
- całą obsługę, razem z hasłem do WiFi, załatwisz jedną gałką
- pokazuje polskie litery na zwykłym LCD 1602
- pamięta do 5 sieci WiFi i wybiera je według Twojej kolejności
- listę stacji zapisuje do pliku i wczytuje z pliku
- aktualizuje się przez stronę WWW, bez kabla

![Strona WWW radia](docs/www.png)

**Spis treści:** [Obsługa](#obsługa) · [Zbuduj własne](#zbuduj-własne-radio) · [Pierwsze uruchomienie](#pierwsze-uruchomienie) ·
[Dostosuj do siebie](#dostosuj-do-siebie) · [Rozwiązywanie problemów](#rozwiązywanie-problemów) · [Licencja](#licencja-i-autorzy)

## Obsługa

| Ruch gałki | Podczas grania | W menu |
|---|---|---|
| Obrót | wybór stacji; włącza się po 2 s | następna pozycja albo wartość |
| Krótkie naciśnięcie | menu; przy wybieraniu stacji: włącz od razu | wybór |
| Długie naciśnięcie | głośność; znika po 3 s bez ruchu | wyjście |

W nawiasach `< >` stoi zawsze to, co zmienia gałka.

![Ekrany radia](docs/lcd.png)

```
Menu
├── Korektor      tony wysokie, tony niskie
├── Sieć WiFi     telefonem, pokrętłem, znane sieci
├── Informacje    adres IP, nazwa w sieci, sieć i zasięg, wersja
├── Ustawienia    krok głośności, restart radia
└── Wyjście
```

Zatrzymać radio można tylko na stronie WWW.

## Zbuduj własne radio

### 1. Części

- płytka ESP32 z 4 MB pamięci (pamięć PSRAM nie jest potrzebna)
- wyświetlacz LCD 1602 z konwerterem I2C (PCF8574)
- enkoder obrotowy z przyciskiem
- przetwornik I2S, np. PCM5102, UDA1334A albo MAX98357 (ten ma wbudowany wzmacniacz)
- zasilacz 5 V
- płytka połączeniowa do rozdzielenia zasilania, np. „I2C Bus Expansion Board” (nieobowiązkowa, ale zmniejsza ryzyko zwarcia
  luźnych przewodów)
- włącznik (nieobowiązkowy)

> [!NOTE]
> Program działa na zwykłym ESP32. Kod dopuszcza też ESP32-S3 i C3, ale nikt ich z tym programem nie sprawdził.

### 2. Połączenia

![Wnętrze radia z góry, przód na dole](docs/wnetrze.jpg)

*Radio autora, widok z góry: 1 – ESP32, 2 – ekran LCD z konwerterem I2C (niebieski potencjometr to kontrast), 3 – gałka,
4 – przetwornik I2S HW-936 (UDA1334A), 5 – płytka rozdzielająca zasilanie, 6 – włącznik.*

Piny są dowolne, wpiszesz je w następnym kroku. Oto domyślne i te z radia autora:

| Moduł | Sygnał | Opcja | Domyślnie | Radio autora |
|---|---|---|---|---|
| LCD | SDA | `I2C_SDA` | 21 | 19 |
| | SCL | `I2C_SCL` | 22 | 21 |
| Przetwornik I2S | DIN | `I2S_DOUT` | 27 | 26 |
| | BCK / BCLK | `I2S_BCLK` | 26 | 25 |
| | LCK / LRC / WSEL | `I2S_LRC` | 25 | 27 |
| Gałka | CLK / S1 | `ENC_BTNL` | brak | 33 |
| | DT / S2 | `ENC_BTNR` | brak | 32 |
| | SW / KEY | `ENC_BTNB` | brak | 35 |

> [!WARNING]
> LCD 1602 zwykle wymaga 5 V, a jego konwerter podciąga wtedy SDA i SCL do 5 V. Piny ESP32 są przeznaczone na 3,3 V.
> Użyj konwertera poziomów albo usuń z modułu rezystory podciągające i podciągnij linie do 3,3 V.

> [!CAUTION]
> Podłączaj przewody przy odłączonym zasilaniu. Przed pierwszym włączeniem sprawdź miernikiem, czy plus nie ma zwarcia z masą
> i czy biegunowość jest właściwa. Jedno zwarcie przy podłączaniu wystarczy, żeby spalić stabilizator w module.

Piny 34–39 nie mają wewnętrznego podciągania. Jeśli podłączasz do nich gałkę, potrzebujesz zewnętrznych rezystorów
(moduły często je mają) i ustawienia `ENC_INTERNALPULLUP false`.

### 3. Wpisz swoje piny

Pobierz projekt (**Code → Download ZIP**) i rozpakuj. Plik `H-Radio-Mini/myoptions.h` zawiera piny radia autora.
Zastąp go plikiem `examples/myoptions.h` i zmień w nim to, co u Ciebie jest inne. Najmniejsza działająca konfiguracja to:

```cpp
#ifndef myoptions_h
#define myoptions_h

#define ENC_BTNL  32
#define ENC_BTNR  33
#define ENC_BTNB  14

#endif
```

`myoptions.h` z oryginalnego yoRadio też zadziała, jeśli opisuje gałkę i wyjście dźwięku.

### 4. Wgraj program

**Pierwszy raz użyj Arduino IDE i kabla USB:**

1. W *File → Preferences* dodaj adres menedżera płytek:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. W *Boards Manager* zainstaluj pakiet **esp32** firmy Espressif. Projekt jest kompilowany z wersją 3.3.12.
3. Otwórz `H-Radio-Mini/H-Radio-Mini.ino`.
4. Wybierz płytkę **ESP32 Dev Module** i *Partition Scheme* → **Minimal SPIFFS (1.9MB APP with OTA)**.
   W domyślnym podziale pamięci program się nie mieści.
5. Kliknij **Upload**. Dodatkowe biblioteki nie są potrzebne.

**Potem możesz aktualizować przez WWW:** strona radia → Ustawienia → Zaawansowane → **Wgraj plik .bin**.

Plik `.bin` skompiluje za Ciebie GitHub. Zrób fork, włącz w nim Actions i wpisz swoje piny w `H-Radio-Mini/myoptions.h`.
Po każdej zmianie w gałęzi `main` gotowy plik znajdziesz w *Actions → ostatnia kompilacja → Artifacts → firmware*.

> [!IMPORTANT]
> Nie wgrywaj cudzego pliku `.bin`, jeśli Twoje połączenia są inne. Piny są zapisane w programie.

## Pierwsze uruchomienie

Nowe radio nie zna żadnej sieci, więc pokazuje menu „Połącz z WiFi”. Masz dwie drogi:

- **Telefonem:** połącz telefon z siecią `hRadio` (hasło `12345987`). Strona radia powinna otworzyć się sama.
  Jeśli nie, otwórz http://192.168.4.1/. Wybierz swoją sieć i wpisz hasło.
- **Pokrętłem:** wybierz sieć i wpisz hasło. Znaki oraz „Wróć”, „Połącz” i „Usuń” leżą w jednym rzędzie.
  Długie naciśnięcie przeskakuje do „Połącz”.

Radio uruchomi się ponownie i zagra pierwszą stację. Stronę WWW znajdziesz pod adresem **http://hradio.local/**.
Adres IP pokazuje też menu *Informacje*.

<details>
<summary><b>Jak radio wybiera sieć</b></summary>

Kolejność na liście to pierwszeństwo. Po włączeniu radio próbuje połączyć się bez szukania z pierwszą siecią,
na zapamiętanym kanale. Gdy jej nie ma albo sygnał jest słaby, szuka wszystkich sieci i wybiera pierwszą zapisaną
o sygnale co najmniej -75 dBm, a gdy takiej nie ma, najsilniejszą.

Po minucie bez połączenia wybiera sieć od nowa. Gdy nie widzi żadnej, sprawdza co 30 s, czy któraś wróciła.

</details>

<details>
<summary><b>Przejście z oryginalnego yoRadio</b></summary>

Zapisz najpierw `http://<adres>/data/playlist.csv` i `http://<adres>/data/wifi.csv`. Przy tym samym podziale pamięci
lista stacji, sieci i ustawienia powinny zostać. Zmiana podziału pamięci je kasuje, wtedy wczytaj zapisane pliki na stronie.
Po wgraniu odśwież stronę przez Ctrl+F5.

</details>

## Dostosuj do siebie

| Co chcesz zmienić | Gdzie |
|---|---|
| Piny, sieć początkową i jej hasło, adres `.local`, czasy | `H-Radio-Mini/myoptions.h` |
| Stacje, które dostaje nowe radio | `H-Radio-Mini/stacje.csv` |
| Stronę WWW | `H-Radio-Mini/web/index.html` |
| Napisy na ekranie | `H-Radio-Mini/src/core/texts.h`, `menu.cpp`, `wifimenu.cpp` |
| Nazwę radia i podpis | `APP_NAME` i `APP_AUTHOR` w `H-Radio-Mini/src/core/options.h`, na stronie `web/index.html` |
| Menu na ekranie | `H-Radio-Mini/src/core/menu.cpp` |

Po zmianie strony albo `stacje.csv` uruchom `python3 H-Radio-Mini/web/build.py` i skompiluj program. GitHub robi to sam.

### Lista stacji

Zwykły plik tekstowy, jedna stacja w wierszu, pola oddzielone tabulatorem: nazwa, adres strumienia, korekta głośności.

```
Moje radio	https://przyklad.pl/radio.mp3	0
```

Taki sam plik zapisuje i wczytuje strona radia (zakładka *Stacje*).

### Sterowanie z innych urządzeń

Radio przyjmuje polecenia w adresie, więc możesz je podpiąć do automatyki domowej, skrótu w telefonie albo skryptu:

| Adres | Działanie |
|---|---|
| `http://hradio.local/?play=3` | włącz stację nr 3 |
| `http://hradio.local/?vol=120` | głośność 0–254 |
| `http://hradio.local/?toggle=1` | graj / zatrzymaj |
| `http://hradio.local/?next=1`, `?prev=1` | następna, poprzednia stacja |

### Własny kod

Wtyczka to klasa, która reaguje na zdarzenia: start, połączenie z siecią, włączenie stacji, zmianę tytułu. Skopiuj folder
z `examples/plugins/` do `H-Radio-Mini/src/plugins/` i zmień go po swojemu.
Listę zdarzeń znajdziesz w [opisie wtyczek](H-Radio-Mini/src/pluginsManager/README.md).

### Bezpieczeństwo

Radio jest przeznaczone do sieci domowej. **Nie wystawiaj go do internetu.** Domyślnie każdy w Twojej sieci może nim sterować
i pobrać plik z hasłami WiFi. Hasło do strony włączysz opcjami `HTTP_USER` i `HTTP_PASS`, a hasło sieci początkowej
zmienisz w `AP_PASSWORD`. Nie zostawiaj prawdziwych haseł w `myoptions.h`, jeśli Twoje repozytorium jest publiczne.

## Rozwiązywanie problemów

| Objaw | Co zrobić |
|---|---|
| Ekran świeci, ale jest pusty | Ustaw kontrast potencjometrem na konwerterze. Potem spróbuj `SCREEN_ADDRESS 0x3F`. |
| Gałka działa odwrotnie | Zamień `ENC_BTNL` z `ENC_BTNR`. |
| Jeden ząbek daje 0 albo 2 kroki | Zmień `ENC_HALFQUARD` (`true`, `false` albo `255`). |
| Kompilacja: „Sketch too big” | Wybierz podział pamięci *Minimal SPIFFS*. |
| Kompilacja: „USTAW PINY GALKI” | Wpisz piny gałki w `myoptions.h`. |
| Nie działa `hradio.local` | Użyj adresu IP z menu *Informacje*. |
| Nie ma dźwięku | Sprawdź piny I2S i głośność. Nowe radio startuje z głośnością 25%. |
| Stacja nie odpowiada | Otwórz jej adres w przeglądarce. Stacje czasem go zmieniają. |
| Chcesz zacząć od nowa | Strona radia → Ustawienia → Zaawansowane → *Ustawienia fabryczne*. |

Więcej pokaże port szeregowy (115200 baud).

## Licencja i autorzy

H-Radio Mini to zmodyfikowana i uproszczona wersja [ёRadio](https://github.com/e2002/yoradio) 0.9.720, którego autorem jest
[e2002](https://github.com/e2002). Dźwięk zapewniają biblioteki
[ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) i
[ESP32-vs1053_ext](https://github.com/schreibfaul1/ESP32-vs1053_ext) (schreibfaul1).

<details>
<summary><b>Co się różni od oryginału</b></summary>

- tylko LCD 1602 I2C; kod innych wyświetlaczy, dotyku i Nextion usunięty
- tylko jedna gałka; bez dodatkowych przycisków, drugiego enkodera i pilota
- bez karty SD, MQTT, integracji z Home Assistant, zegara, pogody i usypiania
- nowe: menu na ekranie, konfiguracja WiFi gałką, polskie litery, strona WWW wbudowana w program, lista startowa
- telnet domyślnie wyłączony

</details>

Licencja: **GPL-3.0** ([LICENSE](LICENSE)). Możesz używać, zmieniać i rozpowszechniać ten program. Jeśli przekazujesz go dalej,
także w gotowym urządzeniu, zachowaj tę samą licencję, udostępnij kod źródłowy ze swoimi zmianami i zostaw informację o autorach.
