# H-Radio Mini

*by inz.hebel*

Małe radio internetowe na ESP32, bez głośników, z wyjściem audio, z ekranem LCD 1602 (I2C) i jedną gałką.
Zmodyfikowana i uproszczona wersja [ёRadio](https://github.com/e2002/yoradio) 0.9.720 autorstwa e2002.

## Co się różni od oryginału

- Tylko ekran LCD 1602 z konwerterem I2C. Kod pozostałych wyświetlaczy, dotyku i Nextion usunięty.
- Tylko jedna gałka. Przyciski, drugi enkoder i pilot IR usunięte.
- Bez zegara, synchronizacji czasu, RTC, pogody i wygaszacza.
- Jedna strona WWW po polsku, wbudowana w firmware. Nie trzeba osobno wgrywać plików do SPIFFS.
- Polskie znaki na LCD są zamieniane na litery bez ogonków, a długie teksty dzielone na fragmenty (`LCD_PAGE_TIME`).
- Gdy stacja nie podaje tytułu, druga linia pokazuje format i jakość, np. `MP3 128 kb/s`.

Bez zmian zostały: dźwięk przez I2S lub VS1053, karta SD, MQTT, Home Assistant, telnet, OTA i wtyczki.

## Obsługa

| Ruch | Działanie |
|---|---|
| Obrót | Wybór stacji. Wskazana stacja włącza się 2 s po ostatnim obrocie |
| Kliknięcie | Start/stop, a podczas wybierania: włączenie wskazanej stacji od razu |
| Wciśnięcie i obrót | Głośność |
| Przytrzymanie | Menu: adres IP, nazwa w sieci, Wi-Fi, krok głośności, tony niskie i wysokie, granie po starcie, restart |
| Dwuklik | Radio/karta SD (tylko z ustawionym `SDC_CS`) |

W menu obrót zmienia pozycję, a kliknięcie ją wybiera. Wartość w nawiasach `< 2 >` zmieniasz obrotem
i zatwierdzasz kliknięciem. Przytrzymanie albo 20 s bezczynności zamyka menu.

`#define STATION_SELECT_DELAY 0` wyłącza automatyczny wybór: stację zatwierdza wtedy tylko kliknięcie.

## Podłączenie

Domyślne piny; wszystkie można zmienić w `myoptions.h`.

| Moduł | Sygnał → pin ESP32 |
|---|---|
| LCD 1602 I2C | SDA → 21, SCL → 22 |
| DAC I2S | DIN → 27, BCK → 26, LCK → 25 |
| Gałka | brak domyślnych; w przykładzie CLK → 32, DT → 33, SW → 14 |

LCD 1602 zwykle potrzebuje 5 V. Jego konwerter podciąga wtedy SDA i SCL do 5 V, a piny ESP32 są
przeznaczone na 3,3 V, więc użyj konwertera poziomów albo usuń rezystory podciągające z modułu
i podciągnij linie do 3,3 V.

## Kompilacja

1. Skopiuj `examples/myoptions.h` do `H-Radio-Mini/` i wpisz swoje piny. Plik z oryginalnego yoRadio też zadziała:
   zbędne ustawienia są pomijane, a gałka opisana jako `ENC2_*` zostanie rozpoznana.
2. Otwórz `H-Radio-Mini/H-Radio-Mini.ino` w Arduino IDE i wybierz płytkę „ESP32 Dev Module”.
   Potrzebny jest pakiet ESP32 w wersji 2.0.0 lub nowszej. Dodatkowe biblioteki nie są potrzebne.
3. Wgraj szkic. Jeśli jest za duży, wybierz Partition Scheme „Minimal SPIFFS”
   (zmiana podziału pamięci kasuje listę stacji i sieci, więc najpierw pobierz kopię).
4. Przy pierwszym uruchomieniu połącz się z siecią `H-Radio Mini` (hasło `12345987`), otwórz
   http://192.168.4.1/ i podaj swoje Wi-Fi.
5. Otwórz adres radia (np. http://h-radio-mini.local/, jest też w menu pod przytrzymaniem gałki) i dodaj stacje albo wczytaj `playlist.csv`.

### Przejście z oryginalnego yoRadio

Zapisz najpierw `http://<adres>/data/playlist.csv` i `http://<adres>/data/wifi.csv`. Przy tym samym podziale
pamięci lista stacji, sieci i ustawienia powinny zostać. Po wgraniu odśwież stronę przez Ctrl+F5:
oryginał każe przeglądarce pamiętać stare pliki przez rok.

## Zmiana strony WWW i napisów

- Strona: edytuj `H-Radio-Mini/web/index.html`, potem uruchom `python3 H-Radio-Mini/web/build.py` i skompiluj szkic.
- Napisy na LCD: `H-Radio-Mini/src/core/texts.h`.
- Lista stacji to plik z tabulatorami: `nazwa⇥adres⇥korekta głośności`. Korekty nie ma na stronie,
  ale zapis ją zachowuje.

## MQTT i Home Assistant

Skopiuj `examples/mqttoptions.h` do `H-Radio-Mini/` i uzupełnij. Integracja jest w katalogu `HA/`
(do `custom_components/yoradio`), przykład konfiguracji w `HA/example_configuration.yaml`.

Polecenia na `<temat>/command`: `prev`, `next`, `toggle`, `stop`, `start`, `volm`, `volp`, `vol 120`, `play 3`,
`turnon`, `turnoff`, `reboot`. Większość działa też w adresie, np. `http://<adres>/?play=3`.

## Licencja

GPL-3.0, tak jak oryginał. Autor yoRadio: [e2002](https://github.com/e2002). Szczegóły w pliku [LICENSE](LICENSE).
