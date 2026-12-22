# H-Radio Mini

*by inz.hebel*

Małe radio internetowe na ESP32, bez głośników, z wyjściem audio, z ekranem LCD 1602 (I2C) i jedną gałką.
Zmodyfikowana i uproszczona wersja [ёRadio](https://github.com/e2002/yoradio) 0.9.720 autorstwa e2002.

## Co się różni od oryginału

- Tylko ekran LCD 1602 z konwerterem I2C. Kod pozostałych wyświetlaczy, dotyku i Nextion usunięty.
- Tylko jedna gałka. Przyciski, drugi enkoder i pilot IR usunięte.
- Telnet domyślnie wyłączony (`USE_TELNET` w `myoptions.h`).
- Bez karty SD, MQTT, integracji z Home Assistant i usypiania.
- Bez zegara, synchronizacji czasu, RTC, pogody i wygaszacza.
- Jedna strona WWW po polsku, wbudowana w firmware. Nie trzeba osobno wgrywać plików do SPIFFS.
- Polskie znaki na LCD (gdy jest ich na ekranie więcej niż 8 różnych, reszta jest bez ogonków).
- Długie teksty na LCD są dzielone na fragmenty (`LCD_PAGE_TIME`).
- Gdy stacja nie podaje tytułu, druga linia pokazuje format i jakość, np. `MP3 128 kb/s`.

Bez zmian zostały: dźwięk przez I2S lub VS1053, OTA i wtyczki.

## Obsługa

| Ruch | Działanie |
|---|---|
| Obrót | Wybór stacji. Wskazana stacja włącza się 2 s po ostatnim obrocie |
| Kliknięcie | Start/stop, a podczas wybierania: włączenie wskazanej stacji od razu |
| Wciśnięcie i obrót | Głośność |
| Przytrzymanie | Menu: adres IP, nazwa w sieci, Wi-Fi, krok głośności, tony niskie i wysokie, granie po starcie, restart |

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

**Gotowy plik z GitHuba:** po każdej zmianie w `main` GitHub sam kompiluje program z pinami z `H-Radio-Mini/myoptions.h`.
Plik `.bin` pobierzesz w zakładce Actions (ostatnia kompilacja → Artifacts → `firmware`), rozpakujesz i wgrasz na stronie radia
w Ustawienia → Firmware.

**Samodzielnie w Arduino IDE:**

1. Wpisz swoje piny w `H-Radio-Mini/myoptions.h` (wszystkie opcje: `examples/myoptions.h`). Plik z oryginalnego yoRadio też zadziała:
   zbędne ustawienia są pomijane, a gałka opisana jako `ENC2_*` zostanie rozpoznana.
2. Otwórz `H-Radio-Mini/H-Radio-Mini.ino` w Arduino IDE i wybierz płytkę „ESP32 Dev Module”.
   Potrzebny jest pakiet ESP32 w wersji 2.0.0 lub nowszej. Dodatkowe biblioteki nie są potrzebne.
3. Wgraj szkic. Jeśli jest za duży, wybierz Partition Scheme „Minimal SPIFFS”
   (zmiana podziału pamięci kasuje listę stacji i sieci, więc najpierw pobierz kopię).
4. Przy pierwszym uruchomieniu połącz radio z Wi-Fi (opis niżej).
5. Otwórz adres radia (np. http://hradio.local/, jest też w menu pod przytrzymaniem gałki) i dodaj stacje albo wczytaj `playlist.csv`.

### Przejście z oryginalnego yoRadio

Zapisz najpierw `http://<adres>/data/playlist.csv` i `http://<adres>/data/wifi.csv`. Przy tym samym podziale
pamięci lista stacji, sieci i ustawienia powinny zostać. Po wgraniu odśwież stronę przez Ctrl+F5:
oryginał każe przeglądarce pamiętać stare pliki przez rok.

## Wi-Fi

Radio bez połączenia pokazuje menu Wi-Fi. W działającym radiu to samo menu otwiera kliknięcie pozycji „Sieć WiFi”.

- **Użyj telefonu:** połącz telefon z siecią `hRadio` (hasło `12345987`). Strona radia powinna otworzyć się sama; jeśli nie,
  otwórz http://192.168.4.1/. Wybierz sieć z listy i wpisz hasło. Radio od razu sprawdza, czy jest dobre.
- **Wpisz ręcznie:** wybierz sieć i wpisz hasło gałką. Obrót szuka znaku, kliknięcie go wpisuje, przytrzymanie kasuje ostatni.
  Wszystkie znaki są na jednej liście, a „GOTOWE” i „usuń znak” są między grupami i w lewo od „a”.
- **Zapisane sieci:** połącz z wybraną albo ją usuń.

Kolejność na liście to pierwszeństwo: radio wybiera pierwszą zapisaną sieć o sygnale co najmniej -75 dBm, a gdy takiej nie ma,
najsilniejszą. Sieć wybrana gałką staje się pierwsza. Po minucie bez połączenia radio wybiera sieć od nowa, a gdy żadnej nie widzi,
sprawdza co 30 s, czy któraś wróciła.

## Opcje kompilacji

W `H-Radio-Mini/myoptions.h`, oprócz pinów, ustawisz: telnet, nazwę i hasło sieci początkowej, adres w sieci,
hasło do strony WWW oraz czasy (wybór stacji, zmiana tekstu, menu, ekran powitalny).

## Zmiana strony WWW i napisów

- Strona: edytuj `H-Radio-Mini/web/index.html`, potem uruchom `python3 H-Radio-Mini/web/build.py` i skompiluj szkic.
- Napisy na LCD: `H-Radio-Mini/src/core/texts.h`.
- Lista stacji to plik z tabulatorami: `nazwa⇥adres⇥korekta głośności`. Korekty nie ma na stronie,
  ale zapis ją zachowuje.

## Sterowanie przez adres

Np. `http://hradio.local/?play=3`, `?vol=120` (0–254), `?toggle=1`, `?next=1`, `?prev=1`.

## Licencja

GPL-3.0, tak jak oryginał. Autor yoRadio: [e2002](https://github.com/e2002). Szczegóły w pliku [LICENSE](LICENSE).
