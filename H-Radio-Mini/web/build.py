#!/usr/bin/env python3
"""Przygotowuje dane wbudowane w program:
  web/index.html -> src/core/webpage.h   (strona WWW)
  stacje.csv     -> src/core/stations.h  (lista startowa)
Uruchom po każdej zmianie tych plików:  python3 web/build.py
GitHub robi to sam przed kompilacją."""
import gzip, json, pathlib, sys

here = pathlib.Path(__file__).resolve().parent
core = here.parent / "src/core"
note = "/* Plik wygenerowany przez web/build.py z {}. Nie edytuj. */\n"

data = gzip.compress((here / "index.html").read_bytes(), 9, mtime=0)
rows = [",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32)]
(core / "webpage.h").write_text(
    note.format("web/index.html") + "#ifndef webpage_h\n#define webpage_h\n#include <Arduino.h>\n"
    f"const size_t webpage_gz_len = {len(data)};\n"
    "const uint8_t webpage_gz[] PROGMEM = {\n" + ",\n".join(rows) + "\n};\n#endif\n", encoding="utf-8")

stations = []
for number, line in enumerate((here.parent / "stacje.csv").read_text(encoding="utf-8-sig").splitlines(), 1):
    if not line.strip():
        continue
    parts = [p.strip() for p in line.split("\t")]
    if len(parts) != 3 or not parts[0] or not parts[1].startswith(("http://", "https://")) or not parts[2].lstrip("-").isdigit():
        sys.exit(f"stacje.csv, wiersz {number}: powinno być: nazwa<TAB>adres http(s)<TAB>korekta głośności, np. 0")
    if len(parts[0].encode()) > 160 or len(parts[1]) > 160:
        sys.exit(f"stacje.csv, wiersz {number}: nazwa albo adres dłuższy niż 160 znaków")
    stations.append("\t".join(parts) + "\n")
if not stations:
    sys.exit("stacje.csv: brak stacji")
(core / "stations.h").write_text(
    note.format("stacje.csv") + "#ifndef stations_h\n#define stations_h\n#include <Arduino.h>\n"
    "const char starter_stations[] PROGMEM =\n" + "\n".join("  " + json.dumps(s, ensure_ascii=False) for s in stations) + ";\n#endif\n", encoding="utf-8")
print(f"strona: {len(data)} B po kompresji, stacje startowe: {len(stations)}")
